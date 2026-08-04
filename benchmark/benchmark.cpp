/*
 * ThorVG GPU Engine Performance Benchmark
 * VK vs GL vs SW rendering performance comparison
 *
 * Build: meson compile -C build_bench
 * Usage: benchmark.exe [--frames N] [--width W] [--height H] [--backend vk|gl|sw|all] [--output report.json] [--seed N]
 */

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <cstdint>

#include <SDL.h>
#include <SDL_syswm.h>

#ifdef THORVG_GL_ENGINE_SUPPORT
#include <SDL_opengl.h>
#endif

#include <thorvg.h>

// ============================================================================
// Timer utility
// ============================================================================
struct Timer {
    using Clock = std::chrono::high_resolution_clock;
    using TimePoint = Clock::time_point;
    using Duration = std::chrono::duration<double, std::micro>;

    TimePoint start;
    Timer() { reset(); }
    void reset() { start = Clock::now(); }
    double elapsedUs() const {
        return std::chrono::duration_cast<Duration>(Clock::now() - start).count();
    }
    double elapsedMs() const { return elapsedUs() / 1000.0; }
};

// ============================================================================
// Stats collector with percentiles
// ============================================================================
struct Stats {
    std::vector<double> samples;
    std::string backendName;

    void add(double ms) { samples.push_back(ms); }

    double mean() const {
        if (samples.empty()) return 0;
        return std::accumulate(samples.begin(), samples.end(), 0.0) / samples.size();
    }

    double median() const { return percentile(50.0); }

    double p95() const { return percentile(95.0); }
    double p99() const { return percentile(99.0); }

    double stddev() const {
        if (samples.size() < 2) return 0;
        double m = mean();
        double sum = 0;
        for (double x : samples) sum += (x - m) * (x - m);
        return std::sqrt(sum / (samples.size() - 1));
    }

    double min() const { return samples.empty() ? 0 : *std::min_element(samples.begin(), samples.end()); }
    double max() const { return samples.empty() ? 0 : *std::max_element(samples.begin(), samples.end()); }
    double fps() const { double m = mean(); return m > 0 ? 1000.0 / m : 0; }
    size_t count() const { return samples.size(); }

private:
    double percentile(double p) const {
        if (samples.empty()) return 0;
        auto sorted = samples;
        std::sort(sorted.begin(), sorted.end());
        double idx = (p / 100.0) * (sorted.size() - 1);
        size_t lo = (size_t)idx;
        size_t hi = std::min(lo + 1, sorted.size() - 1);
        double frac = idx - lo;
        return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
    }
};

// ============================================================================
// Scene builders
// ============================================================================

// Scene 1: Many simple shapes (test draw call overhead)
void buildScene_Shapes(tvg::Canvas* canvas, uint32_t w, uint32_t h) {
    auto bg = tvg::Shape::gen();
    bg->appendRect(0, 0, w, h);
    bg->fill(30, 30, 40);
    canvas->add(bg);

    for (int i = 0; i < 200; i++) {
        auto shape = tvg::Shape::gen();
        float x = (float)((i * 137 + 53) % w);
        float y = (float)((i * 251 + 97) % h);
        float sw = 30 + (i * 71 % 80);
        float sh = 30 + (i * 43 % 80);
        shape->appendRect(x, y, sw, sh, 0, 0);
        shape->fill((i * 73 + 50) % 256, (i * 137 + 100) % 256, (i * 211 + 150) % 256);
        canvas->add(shape);
    }

    for (int i = 0; i < 100; i++) {
        auto shape = tvg::Shape::gen();
        float cx = (float)((i * 173 + 89) % w);
        float cy = (float)((i * 311 + 163) % h);
        float r = 15 + (i * 47 % 40);
        shape->appendCircle(cx, cy, r, r);
        shape->fill((i * 193 + 80) % 256, (i * 97 + 40) % 256, (i * 251 + 120) % 256);
        canvas->add(shape);
    }
}

// Scene 2: Gradients (test shader complexity)
void buildScene_Gradients(tvg::Canvas* canvas, uint32_t w, uint32_t h) {
    auto bg = tvg::Shape::gen();
    bg->appendRect(0, 0, w, h);
    bg->fill(20, 20, 30);
    canvas->add(bg);

    int cols = 8, rows = 6;
    float cellW = (float)w / cols, cellH = (float)h / rows;

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < cols; col++) {
            auto shape = tvg::Shape::gen();
            float x = col * cellW + 10, y = row * cellH + 10;
            shape->appendRect(x, y, cellW - 20, cellH - 20, 10, 10);

            if ((row + col) % 2 == 0) {
                auto fill = tvg::LinearGradient::gen();
                fill->linear(x, y, x + cellW - 20, y + cellH - 20);
                tvg::Fill::ColorStop stops[3] = {
                    {0, (float)((col * 50) % 256) / 255.0f, (float)((row * 40) % 256) / 255.0f, 0.8f, 1.0f},
                    {0.5f, 0.2f, (float)((col * 30) % 256) / 255.0f, (float)((row * 60) % 256) / 255.0f, 1.0f},
                    {1.0f, (float)((row * 70) % 256) / 255.0f, 0.3f, 0.9f, 1.0f}
                };
                fill->colorStops(stops, 3);
                shape->fill(fill);
            } else {
                auto fill = tvg::RadialGradient::gen();
                float cx = x + (cellW - 20) / 2, cy = y + (cellH - 20) / 2, r = (cellW - 20) / 2;
                fill->radial(cx, cy, r, cx, cy, 0);
                tvg::Fill::ColorStop stops[3] = {
                    {0, 0.1f, 0.8f, (float)((col * 40) % 256) / 255.0f, 1.0f},
                    {0.5f, (float)((row * 50) % 256) / 255.0f, 0.3f, 0.9f, 1.0f},
                    {1.0f, (float)((col * 60) % 256) / 255.0f, 0.1f, 0.7f, 1.0f}
                };
                fill->colorStops(stops, 3);
                shape->fill(fill);
            }
            canvas->add(shape);
        }
    }
}

// Scene 3: Path-heavy (test tessellation)
void buildScene_Paths(tvg::Canvas* canvas, uint32_t w, uint32_t h) {
    auto bg = tvg::Shape::gen();
    bg->appendRect(0, 0, w, h);
    bg->fill(25, 25, 35);
    canvas->add(bg);

    for (int i = 0; i < 50; i++) {
        auto shape = tvg::Shape::gen();
        float cx = (float)((i * 211 + 47) % (w - 100)) + 50;
        float cy = (float)((i * 173 + 83) % (h - 100)) + 50;
        float r = 30 + (i * 37 % 40);

        int points = 5 + (i % 4);
        float angleStep = 2.0f * 3.14159f / (points * 2);
        for (int p = 0; p < points * 2; p++) {
            float a = angleStep * p - 3.14159f / 2;
            float rr = (p % 2 == 0) ? r : r * 0.4f;
            if (p == 0) shape->moveTo(cx + std::cos(a) * rr, cy + std::sin(a) * rr);
            else shape->lineTo(cx + std::cos(a) * rr, cy + std::sin(a) * rr);
        }
        shape->close();
        shape->fill((i * 127 + 100) % 256, (i * 83 + 50) % 256, (i * 197 + 80) % 256);
        canvas->add(shape);
    }

    for (int i = 0; i < 30; i++) {
        auto shape = tvg::Shape::gen();
        float cx = (float)((i * 157 + 113) % (w - 80)) + 40;
        float cy = (float)((i * 263 + 71) % (h - 80)) + 40;
        float r = 25 + (i * 29 % 30);

        shape->moveTo(cx, cy - r);
        shape->cubicTo(cx + r, cy - r, cx + r, cy + r, cx, cy + r);
        shape->cubicTo(cx - r, cy + r, cx - r, cy - r, cx, cy - r);
        shape->close();
        shape->fill((i * 91 + 70) % 256, (i * 179 + 30) % 256, (i * 113 + 160) % 256);
        canvas->add(shape);
    }
}

// ============================================================================
// SW Backend Benchmark
// ============================================================================
Stats benchmarkSW(const std::string& sceneName,
                  void (*buildScene)(tvg::Canvas*, uint32_t, uint32_t),
                  uint32_t w, uint32_t h, int numFrames, int warmupFrames) {
    Stats stats;
    stats.backendName = "SW";

    printf("  [SW] %s: warming up %d frames...\n", sceneName.c_str(), warmupFrames);
    for (int f = 0; f < warmupFrames; f++) {
        auto canvas = tvg::SwCanvas::gen();
        auto buffer = new uint32_t[w * h];
        canvas->target(buffer, w, w, h, tvg::ColorSpace::ARGB8888);
        buildScene(canvas, w, h);
        canvas->draw();
        canvas->sync();
        delete[] buffer;
        delete canvas;
    }

    printf("  [SW] %s: benchmarking %d frames...\n", sceneName.c_str(), numFrames);
    for (int f = 0; f < numFrames; f++) {
        auto canvas = tvg::SwCanvas::gen();
        auto buffer = new uint32_t[w * h];
        canvas->target(buffer, w, w, h, tvg::ColorSpace::ARGB8888);
        buildScene(canvas, w, h);

        Timer t;
        canvas->draw();
        canvas->sync();
        stats.add(t.elapsedMs());

        delete[] buffer;
        delete canvas;

        if ((f + 1) % 50 == 0) printf("    frame %d/%d: %.2f ms\n", f + 1, numFrames, stats.samples.back());
    }
    return stats;
}

// ============================================================================
// VK Backend Benchmark (reuses pre-created canvas to avoid instance recreation crash)
// ============================================================================
Stats benchmarkVK(const std::string& sceneName,
                  void (*buildScene)(tvg::Canvas*, uint32_t, uint32_t),
                  tvg::VkCanvas* canvas, uint32_t w, uint32_t h,
                  int numFrames, int warmupFrames) {
    Stats stats;
    stats.backendName = "VK";

    printf("  [VK] %s: warming up %d frames...\n", sceneName.c_str(), warmupFrames); fflush(stdout);
    for (int f = 0; f < warmupFrames; f++) {
        buildScene(canvas, w, h);
        canvas->draw();
        canvas->sync();
        canvas->remove();
    }

    printf("  [VK] %s: benchmarking %d frames...\n", sceneName.c_str(), numFrames);
    for (int f = 0; f < numFrames; f++) {
        buildScene(canvas, w, h);

        Timer t;
        canvas->draw();
        canvas->sync();
        stats.add(t.elapsedMs());

        canvas->remove();

        if ((f + 1) % 50 == 0) printf("    frame %d/%d: %.2f ms\n", f + 1, numFrames, stats.samples.back());
    }

    return stats;
}

// ============================================================================
// GL Backend Benchmark (SDL hidden window, pass WGL handles for proper GL context)
// ============================================================================
#ifdef THORVG_GL_ENGINE_SUPPORT
#include <windows.h>  // for HDC, HWND, GetDC

struct GlBenchContext {
    SDL_Window* window = nullptr;
    SDL_GLContext glContext = nullptr;
    HDC hdc = nullptr;       // native device context (Windows)
    HGLRC hglrc = nullptr;   // native GL rendering context (Windows)
    uint32_t width, height;

    bool init(uint32_t w, uint32_t h) {
        width = w; height = h;

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

        window = SDL_CreateWindow("GL Bench", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                  w, h, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
        if (!window) { printf("    SDL GL window failed: %s\n", SDL_GetError()); return false; }

        glContext = SDL_GL_CreateContext(window);
        if (!glContext) { printf("    SDL GL context failed: %s\n", SDL_GetError()); return false; }

        SDL_GL_MakeCurrent(window, glContext);

        // Extract native WGL handles for ThorVG GL backend
        SDL_SysWMinfo wmInfo;
        SDL_VERSION(&wmInfo.version);
        if (SDL_GetWindowWMInfo(window, &wmInfo)) {
            hwnd = wmInfo.info.win.window;
            hdc = GetDC(hwnd);
            hglrc = (HGLRC)glContext;  // SDL_GLContext is HGLRC on Windows
        }
        printf("    GL: HDC=%p, HGLRC=%p, HWND=%p\n", (void*)hdc, (void*)hglrc, (void*)hwnd);
        return true;
    }

    void cleanup() {
        if (hdc && hwnd) ReleaseDC(hwnd, hdc);
        if (glContext) SDL_GL_DeleteContext(glContext);
        if (window) SDL_DestroyWindow(window);
    }

    void target(tvg::GlCanvas* canvas) {
        // ThorVG GL backend on Windows uses WGL: mSurface=HDC, mContext=HGLRC
        // display is only used for EGL, can be nullptr on Windows
        canvas->target(nullptr, (void*)hdc, (void*)hglrc, 0, width, height, tvg::ColorSpace::ABGR8888S);
    }

private:
    HWND hwnd = nullptr;
};

Stats benchmarkGL(const std::string& sceneName,
                  void (*buildScene)(tvg::Canvas*, uint32_t, uint32_t),
                  uint32_t w, uint32_t h, int numFrames, int warmupFrames) {
    Stats stats;
    stats.backendName = "GL";

    printf("  [GL] %s: initializing OpenGL...\n", sceneName.c_str());
    GlBenchContext glCtx;
    if (!glCtx.init(w, h)) {
        printf("  [GL] %s: FAILED to init OpenGL\n", sceneName.c_str());
        return stats;
    }

    auto canvas = tvg::GlCanvas::gen();
    glCtx.target(canvas);

    printf("  [GL] %s: warming up %d frames...\n", sceneName.c_str(), warmupFrames);
    for (int f = 0; f < warmupFrames; f++) {
        buildScene(canvas, w, h);
        canvas->draw();
        canvas->sync();
        canvas->remove();
    }

    printf("  [GL] %s: benchmarking %d frames...\n", sceneName.c_str(), numFrames);
    for (int f = 0; f < numFrames; f++) {
        buildScene(canvas, w, h);

        glFinish();  // ensure all prior GL commands complete before timing
        Timer t;
        canvas->draw();
        canvas->sync();
        glFinish();  // ensure draw commands complete before stopping timer
        stats.add(t.elapsedMs());

        canvas->remove();

        if ((f + 1) % 50 == 0) printf("    frame %d/%d: %.2f ms\n", f + 1, numFrames, stats.samples.back());
    }

    delete canvas;

    glCtx.cleanup();
    return stats;
}
#endif // THORVG_GL_ENGINE_SUPPORT

// ============================================================================
// Report generation
// ============================================================================
void printReport(const std::string& sceneName, const std::vector<Stats>& allStats) {
    printf("\n");
    printf("================================================================================\n");
    printf("  Scene: %s\n", sceneName.c_str());
    printf("================================================================================\n");

    // Header
    printf("  %-20s", "Metric");
    for (auto& s : allStats) printf(" | %12s", s.backendName.c_str());
    printf("\n");
    printf("  ----------------------");
    for (size_t i = 0; i < allStats.size(); i++) printf("+--------------");
    printf("\n");

    auto printRow = [&](const char* label, auto getter) {
        printf("  %-20s", label);
        for (auto& s : allStats) printf(" | %10.2f %s", getter(s), (std::string(label) == "FPS") ? "fps" : "ms");
        printf("\n");
    };

    printRow("Mean Frame Time", [](const Stats& s) { return s.mean(); });
    printRow("Median Frame Time", [](const Stats& s) { return s.median(); });
    printRow("P95 Frame Time", [](const Stats& s) { return s.p95(); });
    printRow("P99 Frame Time", [](const Stats& s) { return s.p99(); });
    printRow("Min Frame Time", [](const Stats& s) { return s.min(); });
    printRow("Max Frame Time", [](const Stats& s) { return s.max(); });
    printRow("Std Dev", [](const Stats& s) { return s.stddev(); });
    printRow("FPS", [](const Stats& s) { return s.fps(); });

    printf("  %-20s", "Sample Count");
    for (auto& s : allStats) printf(" | %10zu     ", s.count());
    printf("\n");

    // Speedup relative to first backend
    if (allStats.size() >= 2) {
        printf("  ----------------------");
        for (size_t i = 0; i < allStats.size(); i++) printf("+--------------");
        printf("\n");
        printf("  %-20s", "vs %s Speedup", allStats[0].backendName.c_str());
        for (size_t i = 0; i < allStats.size(); i++) {
            if (i == 0) printf(" | %10s  ", "1.00x (base)");
            else {
                double speedup = allStats[i].mean() > 0 ? allStats[0].mean() / allStats[i].mean() : 0;
                printf(" | %8.2fx  ", speedup);
            }
        }
        printf("\n");
    }
    printf("================================================================================\n");
}

// JSON output
void writeJson(const std::string& path,
               const std::vector<std::string>& sceneNames,
               const std::vector<std::vector<Stats>>& allResults,
               uint32_t width, uint32_t height, int numFrames) {
    FILE* f = fopen(path.c_str(), "w");
    if (!f) { printf("ERROR: Cannot write %s\n", path.c_str()); return; }

    fprintf(f, "{\n");
    fprintf(f, "  \"metadata\": {\n");
    fprintf(f, "    \"resolution\": \"%ux%u\",\n", width, height);
    fprintf(f, "    \"frames\": %d,\n", numFrames);
    fprintf(f, "    \"scenes\": [");
    for (size_t i = 0; i < sceneNames.size(); i++) {
        if (i > 0) fprintf(f, ", ");
        fprintf(f, "\"%s\"", sceneNames[i].c_str());
    }
    fprintf(f, "]\n");
    fprintf(f, "  },\n");
    fprintf(f, "  \"results\": [\n");

    for (size_t si = 0; si < sceneNames.size(); si++) {
        fprintf(f, "    {\n");
        fprintf(f, "      \"scene\": \"%s\",\n", sceneNames[si].c_str());
        fprintf(f, "      \"backends\": [\n");
        for (size_t bi = 0; bi < allResults[si].size(); bi++) {
            auto& s = allResults[si][bi];
            fprintf(f, "        {\n");
            fprintf(f, "          \"name\": \"%s\",\n", s.backendName.c_str());
            fprintf(f, "          \"mean_ms\": %.4f,\n", s.mean());
            fprintf(f, "          \"median_ms\": %.4f,\n", s.median());
            fprintf(f, "          \"p95_ms\": %.4f,\n", s.p95());
            fprintf(f, "          \"p99_ms\": %.4f,\n", s.p99());
            fprintf(f, "          \"min_ms\": %.4f,\n", s.min());
            fprintf(f, "          \"max_ms\": %.4f,\n", s.max());
            fprintf(f, "          \"stddev_ms\": %.4f,\n", s.stddev());
            fprintf(f, "          \"fps\": %.2f,\n", s.fps());
            fprintf(f, "          \"sample_count\": %zu\n", s.count());
            fprintf(f, "        }%s\n", (bi < allResults[si].size() - 1) ? "," : "");
        }
        fprintf(f, "      ]\n");
        fprintf(f, "    }%s\n", (si < sceneNames.size() - 1) ? "," : "");
    }
    fprintf(f, "  ]\n");
    fprintf(f, "}\n");
    fclose(f);
    printf("\nJSON report saved to: %s\n", path.c_str());
}

// ============================================================================
// Main
// ============================================================================
int main(int argc, char* argv[]) {
    int numFrames = 200;
    int warmupFrames = 10;
    uint32_t width = 800;
    uint32_t height = 600;
    std::string backendFilter = "all";
    std::string outputPath;
    unsigned int seed = 42;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) numFrames = atoi(argv[++i]);
        else if (strcmp(argv[i], "--warmup") == 0 && i + 1 < argc) warmupFrames = atoi(argv[++i]);
        else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) width = atoi(argv[++i]);
        else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) height = atoi(argv[++i]);
        else if (strcmp(argv[i], "--backend") == 0 && i + 1 < argc) backendFilter = argv[++i];
        else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) outputPath = argv[++i];
        else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) seed = (unsigned int)atoi(argv[++i]);
    }

    srand(seed);

    printf("==========================================================\n");
    printf("  ThorVG GPU Engine Performance Benchmark\n");
    printf("  Resolution: %ux%u, Frames: %d, Warmup: %d, Seed: %u\n",
           width, height, numFrames, warmupFrames, seed);
    printf("==========================================================\n");

    tvg::Initializer::init(0);
    SDL_Init(SDL_INIT_VIDEO);

    struct BenchmarkCase {
        std::string name;
        void (*builder)(tvg::Canvas*, uint32_t, uint32_t);
    };

    BenchmarkCase cases[] = {
        {"Shapes", buildScene_Shapes},
        {"Gradients", buildScene_Gradients},
        {"Paths", buildScene_Paths},
    };

    bool runSW = (backendFilter == "all" || backendFilter == "sw");
    bool runVK = (backendFilter == "all" || backendFilter == "vk");
    bool runGL = (backendFilter == "all" || backendFilter == "gl");
#ifdef THORVG_GL_ENGINE_SUPPORT
    // GL supported
#else
    if (runGL) { printf("WARNING: GL backend not compiled in. Skipping GL tests.\n"); runGL = false; }
#endif

    std::vector<std::string> sceneNames;
    std::vector<std::vector<Stats>> allResults;

    // Pre-create Vulkan canvas (reuse across all scenes to avoid instance recreation crash)
    tvg::VkCanvas* sharedVkCanvas = nullptr;
    if (runVK) {
        printf("\n--- Creating shared Vulkan canvas ---\n");
        sharedVkCanvas = tvg::VkCanvas::gen();
        if (sharedVkCanvas) {
            sharedVkCanvas->target(width, height, tvg::ColorSpace::ABGR8888);
            printf("Vulkan canvas created successfully\n");
        } else {
            printf("FAILED to create Vulkan canvas, skipping VK tests\n");
            runVK = false;
        }
    }

    for (auto& c : cases) {
        printf("\n--- Benchmarking: %s ---\n", c.name.c_str());
        sceneNames.push_back(c.name);
        std::vector<Stats> sceneStats;

        if (runSW) {
            auto st = benchmarkSW(c.name, c.builder, width, height, numFrames, warmupFrames);
            sceneStats.push_back(st);
        }
        if (runVK) {
            auto st = benchmarkVK(c.name, c.builder, sharedVkCanvas, width, height, numFrames, warmupFrames);
            sceneStats.push_back(st);
        }
#ifdef THORVG_GL_ENGINE_SUPPORT
        if (runGL) {
            auto st = benchmarkGL(c.name, c.builder, width, height, numFrames, warmupFrames);
            sceneStats.push_back(st);
        }
#endif
        allResults.push_back(sceneStats);
    }

    if (sharedVkCanvas) delete sharedVkCanvas;

    // Print detailed reports
    printf("\n\n");
    printf("############################################################\n");
    printf("#  DETAILED PER-SCENE REPORTS\n");
    printf("############################################################\n");

    for (size_t i = 0; i < allResults.size(); i++) {
        printReport(sceneNames[i], allResults[i]);
    }

    // Summary
    printf("\n\n");
    printf("############################################################\n");
    printf("#  SUMMARY\n");
    printf("############################################################\n");
    printf("  %-40s", "Scene");
    for (auto& s : allResults[0]) printf(" | %10s", s.backendName.c_str());
    printf("\n");
    printf("  -----------------------------------------");
    for (size_t i = 0; i < allResults[0].size(); i++) printf("+------------");
    printf("\n");

    for (size_t i = 0; i < allResults.size(); i++) {
        printf("  %-40s", sceneNames[i].c_str());
        for (auto& s : allResults[i]) printf(" | %8.1f fps", s.fps());
        printf("\n");
    }

    printf("  -----------------------------------------");
    for (size_t i = 0; i < allResults[0].size(); i++) printf("+------------");
    printf("\n");

    // Geometric mean FPS
    printf("  %-40s", "GEOMETRIC MEAN");
    for (size_t bi = 0; bi < allResults[0].size(); bi++) {
        double sum = 0;
        for (size_t si = 0; si < allResults.size(); si++) sum += allResults[si][bi].fps();
        printf(" | %8.1f fps", sum / allResults.size());
    }
    printf("\n");

    // Speedup summary
    if (allResults[0].size() >= 2) {
        printf("\n  Speedup vs %s:\n", allResults[0][0].backendName.c_str());
        for (size_t i = 0; i < allResults.size(); i++) {
            printf("  %-40s", sceneNames[i].c_str());
            for (size_t bi = 1; bi < allResults[i].size(); bi++) {
                double speedup = allResults[i][bi].mean() > 0 ? allResults[i][0].mean() / allResults[i][bi].mean() : 0;
                printf(" | %8.2fx  ", speedup);
            }
            printf("\n");
        }
    }

    printf("############################################################\n");

    // JSON output
    if (!outputPath.empty()) {
        writeJson(outputPath, sceneNames, allResults, width, height, numFrames);
    }

    SDL_Quit();
    tvg::Initializer::term();

    return 0;
}