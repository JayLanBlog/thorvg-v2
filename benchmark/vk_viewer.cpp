/*
 * ThorVG Live Viewer — SW canvas renders to SDL window
 * Uses SDL_Renderer + SDL_Texture for reliable display.
 * Build: meson compile -C build_bench2
 * Usage: build_bench2/vk_viewer.exe [--scene shapes|gradients|paths]
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <chrono>
#include <vector>

#include <SDL.h>
#include <thorvg.h>

static void buildScene_Shapes(tvg::Canvas* canvas, uint32_t w, uint32_t h) {
    auto bg = tvg::Shape::gen();
    bg->appendRect(0, 0, w, h);
    bg->fill(30, 30, 40);
    canvas->add(bg);

    int numRects = 200, numCircles = 100;
    for (int i = 0; i < numRects; i++) {
        auto shape = tvg::Shape::gen();
        float x = (float)((i * 137 + 53) % w); float y = (float)((i * 251 + 97) % h);
        float sw = 30 + (i * 71 % 80); float sh = 30 + (i * 43 % 80);
        shape->appendRect(x, y, sw, sh);
        shape->fill((i * 73 + 50) % 256, (i * 137 + 100) % 256, (i * 211 + 150) % 256);
        canvas->add(shape);
    }
    for (int i = 0; i < numCircles; i++) {
        auto shape = tvg::Shape::gen();
        float cx = (float)((i * 173 + 89) % w); float cy = (float)((i * 311 + 163) % h);
        float r = 15 + (i * 47 % 40);
        shape->appendCircle(cx, cy, r, r);
        shape->fill((i * 193 + 80) % 256, (i * 97 + 40) % 256, (i * 251 + 120) % 256);
        canvas->add(shape);
    }
}

static void buildScene_Gradients(tvg::Canvas* canvas, uint32_t w, uint32_t h) {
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
                    {0, (uint8_t)((col * 50) % 256), (uint8_t)((row * 40) % 256), 204, 255},
                    {0.5f, 51, (uint8_t)((col * 30) % 256), (uint8_t)((row * 60) % 256), 255},
                    {1.0f, (uint8_t)((row * 70) % 256), 77, 230, 255}
                };
                fill->colorStops(stops, 3); shape->fill(fill);
            } else {
                auto fill = tvg::RadialGradient::gen();
                float cx2 = x + (cellW - 20) / 2, cy2 = y + (cellH - 20) / 2, r2 = (cellW - 20) / 2;
                fill->radial(cx2, cy2, r2, cx2, cy2, 0);
                tvg::Fill::ColorStop stops[3] = {
                    {0, 26, 204, (uint8_t)((col * 40) % 256), 255},
                    {0.5f, (uint8_t)((row * 50) % 256), 77, 230, 255},
                    {1.0f, (uint8_t)((col * 60) % 256), 26, 179, 255}
                };
                fill->colorStops(stops, 3); shape->fill(fill);
            }
            canvas->add(shape);
        }
    }
}

static void buildScene_Paths(tvg::Canvas* canvas, uint32_t w, uint32_t h) {
    auto bg = tvg::Shape::gen();
    bg->appendRect(0, 0, w, h);
    bg->fill(25, 25, 35);
    canvas->add(bg);

    int numStars = 50, numCurves = 30;
    for (int i = 0; i < numStars; i++) {
        auto shape = tvg::Shape::gen();
        float cx = (float)((i * 197 + 60) % (w - 120)) + 60;
        float cy = (float)((i * 283 + 80) % (h - 120)) + 60;
        float r = 15 + (rand() % 30);
        for (int pt = 0; pt < 5; pt++) {
            float angle = (float)pt * 2.0f * 3.14159f / 5.0f - 3.14159f / 2.0f;
            if (pt == 0) shape->moveTo(cx + r * cosf(angle), cy + r * sinf(angle));
            else shape->lineTo(cx + r * cosf(angle), cy + r * sinf(angle));
            float innerAngle = angle + 3.14159f / 5.0f;
            shape->lineTo(cx + r * 0.4f * cosf(innerAngle), cy + r * 0.4f * sinf(innerAngle));
        }
        shape->close();
        shape->fill((i * 91 + 70) % 256, (i * 179 + 30) % 256, (i * 113 + 160) % 256);
        canvas->add(shape);
    }
    for (int i = 0; i < numCurves; i++) {
        auto shape = tvg::Shape::gen();
        float cx = (float)((i * 167 + 80) % (w - 120)) + 60;
        float cy = (float)((i * 257 + 70) % (h - 120)) + 60;
        float r = 20 + (rand() % 35);
        shape->moveTo(cx, cy - r);
        shape->cubicTo(cx + r, cy - r, cx + r, cy + r, cx, cy + r);
        shape->cubicTo(cx - r, cy + r, cx - r, cy - r, cx, cy - r);
        shape->close();
        shape->fill((i * 67 + 80) % 256, (i * 137 + 40) % 256, (i * 191 + 120) % 256);
        canvas->add(shape);
    }
}

// Save a raw pixel buffer as 32-bit BMP (BGRA byte order)
static void saveBMP(const char* path, const uint32_t* pixels, int w, int h) {
    FILE* f = fopen(path, "wb");
    if (!f) { printf("  [DIAG] cannot open %s\n", path); return; }
    int rowSize = ((w * 32 + 31) / 32) * 4;
    int dataSize = rowSize * h;
    // BMP file header (14 bytes)
    uint8_t fileHeader[14] = {'B','M', 0,0,0,0, 0,0,0,0, 54,0,0,0};
    *(uint32_t*)(fileHeader+2) = 54 + dataSize;
    fwrite(fileHeader, 1, 14, f);
    // DIB header (BITMAPINFOHEADER, 40 bytes)
    uint8_t dib[40] = {0};
    dib[0]=40; *(int32_t*)(dib+4)=w; *(int32_t*)(dib+8)=h;
    dib[12]=1; dib[14]=32;
    fwrite(dib, 1, 40, f);
    // Pixels: bottom-up, BGRA byte order
    // ThorVG ARGB8888: in memory [A][R][G][B] → uint32_t = 0xAARRGGBB (little-endian)
    // BMP expects BGRA: byte[0]=B, byte[1]=G, byte[2]=R, byte[3]=A
    // 0xAARRGGBB on little-endian: byte[0]=BB, byte[1]=GG, byte[2]=RR, byte[3]=AA
    // So 0xAARRGGBB IS already BMP-compatible BGRA in memory. Just write bottom-up.
    std::vector<uint8_t> row(rowSize, 0);
    for (int y = h - 1; y >= 0; y--) {
        memcpy(row.data(), pixels + y * w, w * 4);
        fwrite(row.data(), 1, rowSize, f);
    }
    fclose(f);
    printf("  [DIAG] saved %s (%dx%d)\n", path, w, h);
}

int main(int argc, char* argv[]) {
    setvbuf(stdout, nullptr, _IONBF, 0);  // disable stdout buffering for live FPS output

    std::string scene = "gradients";
    uint32_t width = 800, height = 600;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--scene") == 0 && i + 1 < argc) scene = argv[++i];
    }

    void (*buildScene)(tvg::Canvas*, uint32_t, uint32_t) = buildScene_Gradients;
    if (scene == "shapes") buildScene = buildScene_Shapes;
    else if (scene == "paths") buildScene = buildScene_Paths;

    printf("=== ThorVG Live Viewer ===\nScene: %s, %ux%u\nESC=exit, 1=Shapes, 2=Gradients, 3=Paths\n",
           scene.c_str(), width, height);

    tvg::Initializer::init(0);
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window* window = SDL_CreateWindow(
        ("ThorVG Demo - " + scene).c_str(),
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) { printf("FATAL: SDL_CreateWindow: %s\n", SDL_GetError()); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) { printf("FATAL: SDL_CreateRenderer: %s\n", SDL_GetError()); return 1; }

    SDL_Texture* texture = SDL_CreateTexture(renderer,
        SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!texture) { printf("FATAL: SDL_CreateTexture: %s\n", SDL_GetError()); return 1; }

    // Verify texture format
    uint32_t texFmt; int texAccess, texW, texH;
    SDL_QueryTexture(texture, &texFmt, &texAccess, &texW, &texH);
    printf("Texture: format=0x%08X, access=%d, %dx%d\n", texFmt, texAccess, texW, texH);

    std::vector<uint32_t> pixelBuffer(width * height);

    bool running = true;
    bool debugSaved = false;
    int fpsFrames = 0;
    auto lastFps = std::chrono::high_resolution_clock::now();

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT ||
                (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE)) running = false;
            if (ev.type == SDL_KEYDOWN) {
                switch (ev.key.keysym.sym) {
                    case SDLK_1: buildScene = buildScene_Shapes; scene = "Shapes";
                        SDL_SetWindowTitle(window, "ThorVG Demo - Shapes"); break;
                    case SDLK_2: buildScene = buildScene_Gradients; scene = "Gradients";
                        SDL_SetWindowTitle(window, "ThorVG Demo - Gradients"); break;
                    case SDLK_3: buildScene = buildScene_Paths; scene = "Paths";
                        SDL_SetWindowTitle(window, "ThorVG Demo - Paths"); break;
                }
            }
        }

        auto t0 = std::chrono::high_resolution_clock::now();

        // Clear buffer to prevent stale pixels from previous scene
        memset(pixelBuffer.data(), 0, pixelBuffer.size() * sizeof(uint32_t));

        // Render with ThorVG SW canvas
        auto canvas = tvg::SwCanvas::gen();
        auto result = canvas->target(pixelBuffer.data(), width, width, height, tvg::ColorSpace::ARGB8888);
        if (result != tvg::Result::Success) {
            printf("ERROR: canvas->target() failed: %d\n", (int)result);
        }
        buildScene(canvas, width, height);
        result = canvas->draw();
        if (result != tvg::Result::Success) {
            printf("ERROR: canvas->draw() failed: %d\n", (int)result);
        }
        result = canvas->sync();
        if (result != tvg::Result::Success) {
            printf("ERROR: canvas->sync() failed: %d\n", (int)result);
        }
        delete canvas;

        auto t1 = std::chrono::high_resolution_clock::now();

        // Debug: verify first frame is not blank
        if (!debugSaved) {
            debugSaved = true;
            int nonZero = 0, total = width * height;
            for (int i = 0; i < total; i++) if (pixelBuffer[i] != 0) nonZero++;
            printf("[DIAG] Non-zero pixels: %d / %d (%.1f%%) — render OK\n",
                   nonZero, total, 100.0 * nonZero / total);
        }

        // Display via SDL_Renderer
        SDL_UpdateTexture(texture, nullptr, pixelBuffer.data(), width * 4);
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);

        fpsFrames++;
        auto now = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double, std::milli>(now - lastFps).count();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        if (elapsed > 2000.0) {
            printf("[%s] %.0f fps (%.1f ms)\n", scene.c_str(), fpsFrames / (elapsed / 1000.0), ms);
            lastFps = now; fpsFrames = 0;
        }
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    tvg::Initializer::term();
    return 0;
}