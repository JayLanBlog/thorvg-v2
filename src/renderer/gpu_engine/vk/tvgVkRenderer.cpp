/*
 * Copyright (c) 2026 the ThorVG project. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "tvgVkRenderer.h"
#include "tvgVkShaderSrc.h"
#include "tvgMath.h"
#include <cstring>
#include <cfloat>
#include <vector>

// ============================================================================
// Performance trace — define TVG_VK_PERF_TRACE to enable
// ============================================================================
// #define TVG_VK_PERF_TRACE  // uncomment to enable perf trace

#ifdef TVG_VK_PERF_TRACE
#include <chrono>
#include <algorithm>
#include <numeric>

static struct VkPerfTrace {
    struct Stage {
        double total = 0, min = 1e9, max = 0;
        int count = 0;
        void record(double ms) { total += ms; min = std::min(min, ms); max = std::max(max, ms); count++; }
        double avg() const { return count ? total / count : 0; }
    };

    Stage preRender, renderShape, postRender, syncSubmit, syncWait, layoutTrans;
    int frameCount = 0;

    void nextFrame() {
        if (++frameCount >= 60) { dump(); frameCount = 0; }
    }

    void dump() {
        auto P = [](const char* name, const Stage& s) {
            if (s.count == 0) return;
            printf("[VK-TRACE] %-20s avg=%7.3f ms  min=%7.3f  max=%7.3f  count=%d\n",
                   name, s.avg(), s.min, s.max, s.count);
        };
        printf("[VK-TRACE] === Frame %d summary ===\n", frameCount);
        P("preRender", preRender);
        P("renderShape(total)", renderShape);
        P("postRender", postRender);
        P("sync:submit", syncSubmit);
        P("sync:wait", syncWait);
        P("layoutTrans", layoutTrans);
        double total = preRender.total + renderShape.total + postRender.total + syncSubmit.total + syncWait.total + layoutTrans.total;
        printf("[VK-TRACE] TOTAL per frame: %.2f ms\n\n", total / std::max(1, preRender.count));
        fflush(stdout);
    }

    void reset() {
        preRender = Stage{}; renderShape = Stage{}; postRender = Stage{};
        syncSubmit = Stage{}; syncWait = Stage{}; layoutTrans = Stage{};
        frameCount = 0;
    }
} gPerfTrace;

#define VK_PERF_BEGIN() auto _perf_t0 = std::chrono::high_resolution_clock::now()
#define VK_PERF_END(stage) do { \
    auto _perf_t1 = std::chrono::high_resolution_clock::now(); \
    gPerfTrace.stage.record(std::chrono::duration<double, std::milli>(_perf_t1 - _perf_t0).count()); \
} while(0)
#define VK_PERF_FRAME() gPerfTrace.nextFrame()
#else
#define VK_PERF_BEGIN() ((void)0)
#define VK_PERF_END(stage) ((void)0)
#define VK_PERF_FRAME() ((void)0)
#endif

// 骨架阶段：只处理含渐变填充的简单形状
// 数据结构——Vulkan 后端的 RenderData
struct VkRenderDataShape {
    // 路径三角剖分结果
    float*     vertices;         // [x,y,u,v] * vertexCount, 每个顶点 4 个 float
    uint32_t*  indices;
    uint32_t   vertexCount;
    uint32_t   indexCount;

    // GPU handles
    GpuBuffer*    vertexBuffer{};
    GpuBuffer*    indexBuffer{};
    GpuBuffer*    uniformBuffer{};
    GpuBindGroup* bindGroup{};

    // 是否拥有自己的几何缓冲区 (per-shape) vs 使用共享全屏四边形
    bool ownsGeometry = false;
    bool isCacheCopy = false;  // shallow copy from RenderDataCache

    // 填充类型和参数
    struct {
        float color[4];       // solid color: {r,g,b,a}
        float gradient[8];    // {start_r,start_g,start_b,start_a, end_r,end_g,end_b,end_a}
        bool  isGradient;
    } fill;

    // Uniform buffer data cache: skip writeBuffer if unchanged between frames
    float    cachedUniformData[8] = {};
    bool     hasCachedUniform = false;
};

// ============================================================================
//  VkRenderer — 构造/析构
// ============================================================================

VkRenderer::VkRenderer(uint32_t threads, EngineOption op)
{
    printf("[VkRenderer] Constructor: creating device...\n"); fflush(stdout);
    mDevice = VulkanDevice::create(false);
    printf("[VkRenderer] Device created: %p\n", (void*)mDevice); fflush(stdout);
    if (mDevice) {
        GpuSamplerDesc samplerDesc{};
        samplerDesc.minFilter = GpuFilterMode::Linear;
        samplerDesc.magFilter = GpuFilterMode::Linear;
        samplerDesc.mipmapFilter = GpuFilterMode::Nearest;
        samplerDesc.addressModeU = GpuAddressMode::ClampToEdge;
        samplerDesc.addressModeV = GpuAddressMode::ClampToEdge;
        printf("[VkRenderer] Creating sampler...\n"); fflush(stdout);
        mSamplerLinear = mDevice->createSampler(samplerDesc);
        printf("[VkRenderer] Sampler created, initPipelines...\n"); fflush(stdout);
        initPipelines();
        printf("[VkRenderer] Pipelines done, createQuadGeometry...\n"); fflush(stdout);
        createQuadGeometry();
        printf("[VkRenderer] Constructor complete\n"); fflush(stdout);
    }
}

VkRenderer::~VkRenderer()
{
    releasePipelines();
    if (mQuadVertexBuffer) mDevice->destroyBuffer(mQuadVertexBuffer);
    if (mQuadIndexBuffer)  mDevice->destroyBuffer(mQuadIndexBuffer);
    if (mSamplerLinear)    mDevice->destroySampler(mSamplerLinear);
    if (mOwnedTexture) { mDevice->destroyTexture(mOwnedTexture); mOwnedTexture = nullptr; }
    // Clean up cached vertex/index buffers
    for (auto& [hash, bufs] : mVertexCache) {
        if (bufs.first)  mDevice->destroyBuffer(bufs.first);
        if (bufs.second) mDevice->destroyBuffer(bufs.second);
    }
    mVertexCache.clear();
    // Clean up cached RenderData (their uniformBuffers but NOT bindGroups — now shared)
    for (auto& [hash, rd] : mRenderDataCache) {
        auto* vkd = static_cast<VkRenderDataShape*>(rd);
        if (vkd->uniformBuffer) mDevice->destroyBuffer(vkd->uniformBuffer);
        delete vkd;
    }
    mRenderDataCache.clear();
    // Clean up shared BindGroup cache
    for (auto& [hash, bg] : mBindGroupCache) {
        if (bg) mDevice->destroyBindGroup((GpuBindGroup*)bg);
    }
    mBindGroupCache.clear();
    delete mDevice;
}

// ============================================================================
//  target — 设置渲染目标尺寸
// ============================================================================

Result VkRenderer::target(const VkCanvas::Context& ctx, uint32_t w, uint32_t h, ColorSpace cs)
{
    printf("[VkRenderer] target(internal): w=%u, h=%u\n", w, h); fflush(stdout);
    if (w == 0 || h == 0) return Result::InvalidArguments;
    mRenderTargetW = w;
    mRenderTargetH = h;
    mTargetSurface.w = w;
    mTargetSurface.h = h;
    mTargetSurface.cs = cs;

    // Free old internal texture
    if (mOwnedTexture) {
        mDevice->destroyTexture(mOwnedTexture);
        mOwnedTexture = nullptr;
        mExternalTexture = nullptr;
    }

    // When no external Vulkan context is provided, create an internal texture
    if (ctx.instance == nullptr) {
        GpuTextureDesc texDesc{};
        texDesc.width = w;
        texDesc.height = h;
        texDesc.format = GpuTextureFormat::BGRA8Unorm;
        texDesc.usage = static_cast<GpuTextureUsage>(
            static_cast<uint32_t>(GpuTextureUsage::RenderAttachment) |
            static_cast<uint32_t>(GpuTextureUsage::CopySrc));
        texDesc.sampleCount = 1;
        auto* tex = mDevice->createTexture2D(texDesc);
        mExternalTexture = tex;
        mOwnedTexture = tex;
    } else {
        mExternalTexture = nullptr;
    }
    return Result::Success;
}

Result VkRenderer::target(GpuTexture* texture, uint32_t w, uint32_t h, ColorSpace cs)
{
    if (w == 0 || h == 0 || !texture) return Result::InvalidArguments;
    mRenderTargetW = w;
    mRenderTargetH = h;
    mTargetSurface.w = w;
    mTargetSurface.h = h;
    mTargetSurface.cs = cs;

    // Free previous owned texture, but protect swapchain-owned resources
    auto* newTex = static_cast<VkTexture*>(texture);
    if (mOwnedTexture) {
        auto* oldTex = static_cast<VkTexture*>(mOwnedTexture);
        // Check if this is the same swapchain image (normal frame) or a new one (resize)
        bool sameImage = (newTex->image != VK_NULL_HANDLE && oldTex->image == newTex->image);
        // If swapchain-owned (memory == VK_NULL_HANDLE), null out handles to prevent
        // accidental destruction — the swapchain owns the VkImage/VkImageView
        if (oldTex->memory == VK_NULL_HANDLE && oldTex->image != VK_NULL_HANDLE) {
            oldTex->image = VK_NULL_HANDLE;
            oldTex->imageView = VK_NULL_HANDLE;
        }
        mDevice->destroyTexture(mOwnedTexture);
        // BUGFIX: Track layout based on actual swapchain image state.
        // - Same image (normal frame): image was presented, now in PRESENT_SRC_KHR
        // - Different image (resize/new swapchain): image is in UNDEFINED
        mExternalLayout = sameImage ? VK_IMAGE_LAYOUT_PRESENT_SRC_KHR : VK_IMAGE_LAYOUT_UNDEFINED;
    }

    mExternalTexture = texture;
    mOwnedTexture = texture;
    // NOTE: mExternalLayout is intentionally NOT reset here.
    // - First frame: mOwnedTexture was nullptr, so mExternalLayout is UNDEFINED (correct)
    // - Subsequent frames: mOwnedTexture was set, so mExternalLayout is PRESENT_SRC_KHR (correct)
    // - After resize (new swapchain): caller should reset if needed (handled via VkWindow::resize)
    return Result::Success;
}

// ============================================================================
//  Pipeline 初始化
// ============================================================================

void VkRenderer::initPipelines()
{
    // 创建 ShaderModule: vertex common
    GpuShaderModuleDesc vsDesc{};
    vsDesc.source = vk_vertcommonSpv;
    vsDesc.sourceLength = vk_vertcommonSpvBytes;
    vsDesc.language = GpuShaderLanguage::SPIRV;
    vsDesc.stage = GpuShaderStage::Vertex;
    GpuShaderModule* vsCommon = mDevice->createShaderModule(vsDesc);

    // Solid color fragment shader
    GpuShaderModuleDesc fsSolidDesc{};
    fsSolidDesc.source = vk_fragsolidSpv;
    fsSolidDesc.sourceLength = vk_fragsolidSpvBytes;
    fsSolidDesc.language = GpuShaderLanguage::SPIRV;
    fsSolidDesc.stage = GpuShaderStage::Fragment;
    GpuShaderModule* fsSolid = mDevice->createShaderModule(fsSolidDesc);

    // Linear gradient fragment shader
    GpuShaderModuleDesc fsLinearDesc{};
    fsLinearDesc.source = vk_fraglinearSpv;
    fsLinearDesc.sourceLength = vk_fraglinearSpvBytes;
    fsLinearDesc.language = GpuShaderLanguage::SPIRV;
    fsLinearDesc.stage = GpuShaderStage::Fragment;
    GpuShaderModule* fsLinear = mDevice->createShaderModule(fsLinearDesc);

    // Vertex buffer layout: [pos:float2, uv:float2] = 16 bytes/vertex
    GpuVertexAttribute vAttrs[] = {
        { GpuVertexFormat::Float32x2, 0, 0 },
        { GpuVertexFormat::Float32x2, 2 * sizeof(float), 1 },
    };
    GpuVertexBufferLayout vLayout = { 4 * sizeof(float), GpuVertexStepMode::Vertex, 2, vAttrs };
    GpuTextureFormat colorFmt = GpuTextureFormat::BGRA8Unorm;  // match swapchain format

    // Bind group layout: 1 uniform buffer at binding 0
    GpuBindGroupLayoutEntry bgEntry = { 0, GpuBindingType::UniformBuffer, GpuShaderStage::Fragment };
    GpuBindGroupLayoutDesc bgLayout = { 1, &bgEntry };

    // Solid fill pipeline
    GpuRenderPipelineDesc solidDesc{};
    solidDesc.vertexShader = vsCommon;
    solidDesc.fragmentShader = fsSolid;
    solidDesc.vertexBufferLayoutCount = 1;
    solidDesc.vertexBufferLayouts = &vLayout;
    solidDesc.colorTargetCount = 1;
    solidDesc.colorTargetFormats = &colorFmt;
    solidDesc.bindGroupLayoutCount = 1;
    solidDesc.bindGroupLayouts = &bgLayout;
    mPipelineSolid = mDevice->createRenderPipeline(solidDesc);

    // Linear gradient pipeline
    GpuRenderPipelineDesc linearDesc{};
    linearDesc.vertexShader = vsCommon;
    linearDesc.fragmentShader = fsLinear;
    linearDesc.vertexBufferLayoutCount = 1;
    linearDesc.vertexBufferLayouts = &vLayout;
    linearDesc.colorTargetCount = 1;
    linearDesc.colorTargetFormats = &colorFmt;
    linearDesc.bindGroupLayoutCount = 1;
    linearDesc.bindGroupLayouts = &bgLayout;
    mPipelineLinear = mDevice->createRenderPipeline(linearDesc);

    // Radial — 骨架阶段复用 linear
    mPipelineRadial = mPipelineLinear;

    // Texture sampling pipeline (for Lottie images)
    GpuShaderModuleDesc fsTexDesc{};
    fsTexDesc.source = vk_fragtextureSpv;
    fsTexDesc.sourceLength = vk_fragtextureSpvBytes;
    fsTexDesc.language = GpuShaderLanguage::SPIRV;
    fsTexDesc.stage = GpuShaderStage::Fragment;
    GpuShaderModule* fsTexture = mDevice->createShaderModule(fsTexDesc);

    GpuBindGroupLayoutEntry texBGE = { 0, GpuBindingType::SampledTexture, GpuShaderStage::Fragment };
    GpuBindGroupLayoutDesc texBGL = { 1, &texBGE };

    GpuRenderPipelineDesc texDesc{};
    texDesc.vertexShader = vsCommon;
    texDesc.fragmentShader = fsTexture;
    texDesc.vertexBufferLayoutCount = 1;
    texDesc.vertexBufferLayouts = &vLayout;
    texDesc.colorTargetCount = 1;
    texDesc.colorTargetFormats = &colorFmt;
    texDesc.bindGroupLayoutCount = 1;
    texDesc.bindGroupLayouts = &texBGL;
    mPipelineTexture = mDevice->createRenderPipeline(texDesc);

    mDevice->destroyShaderModule(fsTexture);

    mDevice->destroyShaderModule(fsLinear);
    mDevice->destroyShaderModule(fsSolid);
    mDevice->destroyShaderModule(vsCommon);
}

void VkRenderer::releasePipelines()
{
    // mPipelineSolid and mPipelineLinear are separate pipelines
    // mPipelineRadial shares mPipelineLinear
    if (mPipelineSolid)  { mDevice->destroyPipeline(mPipelineSolid); mPipelineSolid = nullptr; }
    if (mPipelineLinear) { mDevice->destroyPipeline(mPipelineLinear); mPipelineLinear = nullptr; }
    if (mPipelineTexture) { mDevice->destroyPipeline(mPipelineTexture); mPipelineTexture = nullptr; }
    mPipelineRadial = nullptr;
}

void VkRenderer::createQuadGeometry()
{
    // 全屏四边形 (NDC: -1..1)
    float quadVertices[] = {
        // x,   y,     u,  v
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
    };
    uint32_t quadIndices[] = { 0, 1, 2, 0, 2, 3 };

    mQuadVertexBuffer = mDevice->createBuffer(GpuBufferDesc{
        sizeof(quadVertices),
        GpuBufferUsage::Vertex,
        quadVertices
    });
    mQuadIndexBuffer = mDevice->createBuffer(GpuBufferDesc{
        sizeof(quadIndices),
        GpuBufferUsage::Index,
        quadIndices
    });
}

// ============================================================================
//  RenderMethod 实现
// ============================================================================

bool VkRenderer::preUpdate()
{
    //printf("[VkRenderer] preUpdate\n");
    return true;
}

RenderData VkRenderer::prepare(const RenderShape& rshape, RenderData data,
                                const Matrix& transform, const Array<RenderData>& clips,
                                uint8_t opacity, RenderUpdateFlag flags, bool clipper)
{
    auto* vkData = static_cast<VkRenderDataShape*>(data);

    // Fast path: existing data with no path/transform/color/gradient changes
    static const auto ChangeMask = RenderUpdateFlag::Path | RenderUpdateFlag::Transform |
                                    RenderUpdateFlag::Color | RenderUpdateFlag::Gradient;
    if (vkData && !(flags & ChangeMask)) {
        // Return a cache-copy sharing GPU resources (safe for dispose)
        auto* copy = new VkRenderDataShape();
        *copy = *vkData;
        copy->isCacheCopy = true;
        return copy;
    }

    bool isNew = (vkData == nullptr);
    bool pathChanged = (flags & (RenderUpdateFlag::Path | RenderUpdateFlag::Transform)) != 0;

    // Compute identity hash from path data + transform + fill
    uint64_t shapeHash = 14695981039346656037ULL;
    {
        auto hashQword = [&](uint64_t w) {
            shapeHash ^= (w & 0xFF); shapeHash *= 1099511628211ULL;
            shapeHash ^= ((w >> 8) & 0xFF); shapeHash *= 1099511628211ULL;
            shapeHash ^= ((w >> 16) & 0xFF); shapeHash *= 1099511628211ULL;
            shapeHash ^= ((w >> 24) & 0xFF); shapeHash *= 1099511628211ULL;
            shapeHash ^= ((w >> 32) & 0xFF); shapeHash *= 1099511628211ULL;
            shapeHash ^= ((w >> 40) & 0xFF); shapeHash *= 1099511628211ULL;
            shapeHash ^= ((w >> 48) & 0xFF); shapeHash *= 1099511628211ULL;
            shapeHash ^= ((w >> 56) & 0xFF); shapeHash *= 1099511628211ULL;
        };
        // Hash path data in 8-byte chunks for speed (8x faster than byte-by-byte)
        auto hashBytes = [&](const void* d, size_t sz) {
            auto* p = (const uint64_t*)d;
            size_t n = sz / 8;
            for (size_t i = 0; i < n; i++) hashQword(p[i]);
            // Hash remaining bytes
            auto* tail = (const uint8_t*)(p + n);
            for (size_t i = n * 8; i < sz; i++) { shapeHash ^= tail[i - n * 8]; shapeHash *= 1099511628211ULL; }
        };
        if (rshape.path.pts.data && rshape.path.pts.count > 0)
            hashBytes(rshape.path.pts.data, rshape.path.pts.count * sizeof(Point));
        if (rshape.path.cmds.data && rshape.path.cmds.count > 0)
            hashBytes(rshape.path.cmds.data, rshape.path.cmds.count * sizeof(PathCommand));
        hashBytes(&transform, sizeof(Matrix));
        const Fill* fo = rshape.fill;
        if (fo) {
            const Fill::ColorStop* stops = nullptr;
            uint32_t cnt = fo->colorStops(&stops);
            if (stops) hashBytes(stops, cnt * sizeof(Fill::ColorStop));
        } else {
            hashBytes(&rshape.color, sizeof(rshape.color));
        }
    }

    // Check RenderData cache
    bool skipTriangulation = false;
    auto cacheIt = mRenderDataCache.find(shapeHash);
    if (cacheIt != mRenderDataCache.end()) {
        auto* cached = static_cast<VkRenderDataShape*>(cacheIt->second);
        // Return a shallow copy sharing ALL GPU buffers (including uniformBuffer + bindGroup)
        auto* copy = new VkRenderDataShape();
        *copy = *cached;
        copy->isCacheCopy = true;  // mark so dispose() won't destroy shared resources
        vkData = copy;
        skipTriangulation = true;
    }

    if (!vkData) {
        vkData = new VkRenderDataShape();
        vkData->vertexBuffer = mQuadVertexBuffer;
        vkData->indexBuffer  = mQuadIndexBuffer;
        vkData->vertexCount  = 4;
        vkData->indexCount   = 6;
    }

    // --- 路径三角剖分: 三角形扇 (triangle-fan) ---
    if (!skipTriangulation && (isNew || pathChanged)) {
        const auto& pts = rshape.path.pts;
        const auto& cmds = rshape.path.cmds;

        if (pts.count > 2 && cmds.count > 0) {
            // 第一遍: 收集世界空间顶点, 计算包围盒
            std::vector<float> worldVerts;  // [x, y] per vertex
            worldVerts.reserve(pts.count * 3);  // conservative: 2 floats × 1.5x curve expansion
            std::vector<uint32_t> triIndices;
            triIndices.reserve(pts.count * 4);  // triangle fan: ~2 triangles per point
            float minX = FLT_MAX, minY = FLT_MAX, maxX = -FLT_MAX, maxY = -FLT_MAX;

            auto xform = [&](float x, float y) {
                float tx = transform.e11 * x + transform.e12 * y + transform.e13;
                float ty = transform.e21 * x + transform.e22 * y + transform.e23;
                return Point{tx, ty};
            };

            auto pushWorldVertex = [&](const Point& p) -> uint32_t {
                worldVerts.push_back(p.x);
                worldVerts.push_back(p.y);
                if (p.x < minX) minX = p.x;
                if (p.y < minY) minY = p.y;
                if (p.x > maxX) maxX = p.x;
                if (p.y > maxY) maxY = p.y;
                return (uint32_t)(worldVerts.size() / 2) - 1;
            };

            uint32_t ptIdx = 0;
            uint32_t firstIdx = 0;
            uint32_t prevIdx = UINT32_MAX;  // 使用 UINT32_MAX 表示"尚未设置prevIdx"
            Point prevPt = {};
            bool contourHasEdges = false;

            for (uint32_t ci = 0; ci < cmds.count; ci++) {
                switch (cmds[ci]) {
                    case PathCommand::MoveTo: {
                        auto wp = xform(pts[ptIdx].x, pts[ptIdx].y);
                        firstIdx = pushWorldVertex(wp);
                        prevPt = pts[ptIdx];
                        prevIdx = UINT32_MAX;  // 重置，表示新contour
                        contourHasEdges = false;
                        ptIdx++;
                    } break;
                    case PathCommand::LineTo: {
                        auto wp = xform(pts[ptIdx].x, pts[ptIdx].y);
                        auto currIdx = pushWorldVertex(wp);
                        if (prevIdx == UINT32_MAX) {
                            prevIdx = currIdx;  // 第一条边, 只设置prev
                        } else {
                            triIndices.push_back(firstIdx);
                            triIndices.push_back(prevIdx);
                            triIndices.push_back(currIdx);
                            prevIdx = currIdx;
                        }
                        contourHasEdges = true;
                        prevPt = pts[ptIdx];
                        ptIdx++;
                    } break;
                    case PathCommand::CubicTo: {
                        Bezier curve{prevPt, pts[ptIdx], pts[ptIdx + 1], pts[ptIdx + 2]};
                        auto stepCount = curve.segments();
                        if (stepCount <= 1) stepCount = 2;
                        float step = 1.0f / (float)stepCount;
                        for (uint32_t s = 1; s <= stepCount; s++) {
                            auto pt = curve.at(step * (float)s);
                            auto wp = xform(pt.x, pt.y);
                            auto currIdx = pushWorldVertex(wp);
                            if (prevIdx == UINT32_MAX) {
                                prevIdx = currIdx;  // 贝塞尔第一段, 只设置prev
                            } else {
                                triIndices.push_back(firstIdx);
                                triIndices.push_back(prevIdx);
                                triIndices.push_back(currIdx);
                                prevIdx = currIdx;
                            }
                        }
                        contourHasEdges = true;
                        prevPt = pts[ptIdx + 2];
                        ptIdx += 3;
                    } break;
                    case PathCommand::Close: {
                        // 闭合轮廓: 连接最后一个顶点到第一个顶点
                        if (contourHasEdges && prevIdx != UINT32_MAX && prevIdx != firstIdx) {
                            // 三角形扇已覆盖, 但需要关闭最后一个三角形
                            // 实际上扇形已经包含了所有三角形, Close不需要额外操作
                        }
                        contourHasEdges = false;
                    } break;
                    default: break;
                }
            }

            // 第二遍: 转换为 NDC + UV
            uint32_t vertCount = (uint32_t)(worldVerts.size() / 2);
            if (vertCount >= 3 && triIndices.size() >= 3) {
                // Compute cache key: FNV-1a hash of world-space vertices + tri indices + target size
                uint64_t hash = 14695981039346656037ULL;
                auto hashBytes = [&](const void* data, size_t bytes) {
                    auto* p = (const uint8_t*)data;
                    for (size_t i = 0; i < bytes; i++) {
                        hash ^= p[i];
                        hash *= 1099511628211ULL;
                    }
                };
                hashBytes(worldVerts.data(), worldVerts.size() * sizeof(float));
                hashBytes(triIndices.data(), triIndices.size() * sizeof(uint32_t));
                hashBytes(&mRenderTargetW, sizeof(mRenderTargetW));
                hashBytes(&mRenderTargetH, sizeof(mRenderTargetH));

                // Check vertex buffer cache
                auto cacheIt = mVertexCache.find(hash);
                if (cacheIt != mVertexCache.end()) {
                    // Cache hit — reuse existing GPU buffers
                    vkData->vertexBuffer = cacheIt->second.first;
                    vkData->indexBuffer  = cacheIt->second.second;
                    vkData->vertexCount  = vertCount;
                    vkData->indexCount   = (uint32_t)triIndices.size();
                    vkData->ownsGeometry = false;  // cached, don't destroy individually
                } else {
                    // Cache miss — compute NDC + create GPU buffers
                    float bw = maxX - minX;
                    float bh = maxY - minY;
                    float invW = 1.0f / (float)mRenderTargetW;
                    float invH = 1.0f / (float)mRenderTargetH;

                    std::vector<float> ndcVerts;
                    ndcVerts.reserve(vertCount * 4);
                    for (uint32_t vi = 0; vi < vertCount; vi++) {
                        float wx = worldVerts[vi * 2];
                        float wy = worldVerts[vi * 2 + 1];
                        float ndcX = (wx * invW) * 2.0f - 1.0f;
                        float ndcY = 1.0f - (wy * invH) * 2.0f;
                        float u = bw > 0.0001f ? (wx - minX) / bw : 0.5f;
                        float v = bh > 0.0001f ? (wy - minY) / bh : 0.5f;
                        ndcVerts.push_back(ndcX);
                        ndcVerts.push_back(ndcY);
                        ndcVerts.push_back(u);
                        ndcVerts.push_back(v);
                    }

                    auto* vb = mDevice->createBuffer(GpuBufferDesc{
                        (uint32_t)(ndcVerts.size() * sizeof(float)),
                        GpuBufferUsage::Vertex, ndcVerts.data()
                    });
                    auto* ib = mDevice->createBuffer(GpuBufferDesc{
                        (uint32_t)(triIndices.size() * sizeof(uint32_t)),
                        GpuBufferUsage::Index, triIndices.data()
                    });
                    mVertexCache[hash] = {vb, ib};

                    vkData->vertexBuffer = vb;
                    vkData->indexBuffer  = ib;
                    vkData->vertexCount  = vertCount;
                    vkData->indexCount   = (uint32_t)triIndices.size();
                    vkData->ownsGeometry = false;  // cached in mVertexCache
                }
            }
        } else if (pts.count > 0) {
            // 回退: 点太少, 使用包围盒矩形
            float minX = FLT_MAX, minY = FLT_MAX, maxX = -FLT_MAX, maxY = -FLT_MAX;
            for (uint32_t i = 0; i < pts.count; i++) {
                const Point& pt = pts[i];
                float tx = transform.e11 * pt.x + transform.e12 * pt.y + transform.e13;
                float ty = transform.e21 * pt.x + transform.e22 * pt.y + transform.e23;
                if (tx < minX) minX = tx;
                if (ty < minY) minY = ty;
                if (tx > maxX) maxX = tx;
                if (ty > maxY) maxY = ty;
            }
            float ndcLeft   = (minX / (float)mRenderTargetW) * 2.0f - 1.0f;
            float ndcRight  = (maxX / (float)mRenderTargetW) * 2.0f - 1.0f;
            float ndcTop    = 1.0f - (minY / (float)mRenderTargetH) * 2.0f;
            float ndcBottom = 1.0f - (maxY / (float)mRenderTargetH) * 2.0f;
            float shapeVertices[] = {
                ndcLeft,  ndcBottom, 0.0f, 0.0f,
                ndcRight, ndcBottom, 1.0f, 0.0f,
                ndcRight, ndcTop,    1.0f, 1.0f,
                ndcLeft,  ndcTop,    0.0f, 1.0f,
            };
            if (vkData->ownsGeometry && vkData->vertexBuffer && vkData->vertexBuffer != mQuadVertexBuffer) {
                mDevice->destroyBuffer(vkData->vertexBuffer);
            }
            vkData->vertexBuffer = mDevice->createBuffer(GpuBufferDesc{
                sizeof(shapeVertices), GpuBufferUsage::Vertex, shapeVertices
            });
            vkData->indexBuffer  = mQuadIndexBuffer;
            vkData->vertexCount  = 4;
            vkData->indexCount   = 6;
            vkData->ownsGeometry = true;
        }
    }

    // 提取填充信息
    // ThorVG 的 fill(r,g,b,a) 设置 rs.color 并将 rs.fill 置为 nullptr
    // 渐变填充则通过 Fill::colorStops() 获取颜色
    const Fill* fillObj = rshape.fill;
    if (fillObj) {
        const Fill::ColorStop* stops = nullptr;
        uint32_t cnt = fillObj->colorStops(&stops);
        if (cnt > 1 && stops) {
                // 渐变填充: 取首尾 ColorStop
                float sc = 1.0f / 255.0f;
                vkData->fill.gradient[0] = stops[0].r * sc;
                vkData->fill.gradient[1] = stops[0].g * sc;
                vkData->fill.gradient[2] = stops[0].b * sc;
                vkData->fill.gradient[3] = stops[0].a * sc;
                vkData->fill.gradient[4] = stops[cnt - 1].r * sc;
                vkData->fill.gradient[5] = stops[cnt - 1].g * sc;
                vkData->fill.gradient[6] = stops[cnt - 1].b * sc;
                vkData->fill.gradient[7] = stops[cnt - 1].a * sc;
                vkData->fill.isGradient = true;
            } else if (cnt == 1 && stops) {
                // 纯色填充 (via gradient stop)
                float sc = 1.0f / 255.0f;
                vkData->fill.color[0] = stops[0].r * sc;
                vkData->fill.color[1] = stops[0].g * sc;
                vkData->fill.color[2] = stops[0].b * sc;
                vkData->fill.color[3] = stops[0].a * sc;
                vkData->fill.isGradient = false;
            } else {
                // Fill object exists but no color stops
                vkData->fill.color[0] = 1.0f;
                vkData->fill.color[1] = 1.0f;
                vkData->fill.color[2] = 1.0f;
                vkData->fill.color[3] = 1.0f;
                vkData->fill.isGradient = false;
            }
    } else {
        // 纯色填充: fill(r,g,b,a) 将 rs.fill 设为 nullptr，颜色存在 rs.color 中
        float sc = 1.0f / 255.0f;
        vkData->fill.color[0] = rshape.color.r * sc;
        vkData->fill.color[1] = rshape.color.g * sc;
        vkData->fill.color[2] = rshape.color.b * sc;
        vkData->fill.color[3] = rshape.color.a * sc;
        vkData->fill.isGradient = false;
    }

    // 创建/更新 uniform buffer (8 floats: color or gradient)
    float uniformData[8] = {};
    if (vkData->fill.isGradient) {
        memcpy(uniformData, vkData->fill.gradient, 8 * sizeof(float));
    } else {
        memcpy(uniformData, vkData->fill.color, 4 * sizeof(float));
    }
    if (!vkData->uniformBuffer) {
        vkData->uniformBuffer = mDevice->createBuffer(GpuBufferDesc{
            sizeof(uniformData),
            GpuBufferUsage::Uniform,
            uniformData
        });
        memcpy(vkData->cachedUniformData, uniformData, sizeof(uniformData));
        vkData->hasCachedUniform = true;
    } else if (!vkData->hasCachedUniform || memcmp(vkData->cachedUniformData, uniformData, sizeof(uniformData)) != 0) {
        mDevice->writeBuffer(vkData->uniformBuffer, 0, uniformData, sizeof(uniformData));
        memcpy(vkData->cachedUniformData, uniformData, sizeof(uniformData));
        vkData->hasCachedUniform = true;
    }

    // 创建/复用 BindGroup (same color/gradient → same BindGroup, shared across shapes)
    if (!vkData->bindGroup) {
        // Compute hash of uniform data to dedup BindGroups
        uint64_t uHash = 14695981039346656037ULL;
        for (int j = 0; j < 8; j++) {
            uint64_t bits; memcpy(&bits, &uniformData[j], sizeof(float));
            uHash ^= bits; uHash *= 1099511628211ULL;
        }
        auto bgIt = mBindGroupCache.find(uHash);
        if (bgIt != mBindGroupCache.end()) {
            vkData->bindGroup = (GpuBindGroup*)bgIt->second;
        } else {
            GpuBindGroupEntry entries[] = {
                { 0, GpuBindingType::UniformBuffer, {vkData->uniformBuffer}, 0, sizeof(uniformData) },
            };
            GpuBindGroupDesc bgDesc = { 1, entries };
            vkData->bindGroup = mDevice->createBindGroup(bgDesc);
            mBindGroupCache[uHash] = vkData->bindGroup;
        }
    }

    // Store in cache for subsequent frames (only on first creation)
    if (cacheIt == mRenderDataCache.end()) {
        mRenderDataCache[shapeHash] = vkData;
    }

    //printf("[VkRenderer] prepare EXIT: vkData=%p, isGradient=%d, color=[%.2f,%.2f,%.2f,%.2f]\n",
    //       (void*)vkData, vkData->fill.isGradient,
    //       vkData->fill.color[0], vkData->fill.color[1], vkData->fill.color[2], vkData->fill.color[3]);

    return vkData;
}

RenderData VkRenderer::prepare(RenderSurface* surface, RenderData data,
                                const Matrix& transform, const Array<RenderData>& clips,
                                uint8_t opacity, FilterMethod filter, RenderUpdateFlag flags)
{
    if (!surface || !surface->data || surface->w == 0 || surface->h == 0) return data;

    auto* imgData = static_cast<VkRenderDataImage*>(data);
    if (!imgData) {
        imgData = new VkRenderDataImage();
    }

    // Create/recreate texture if size changed
    bool needNewTexture = !imgData->texture;
    if (imgData->texture) {
        auto* tex = static_cast<VkTexture*>(imgData->texture);
        needNewTexture = (tex->width != surface->w || tex->height != surface->h);
    }
    if (needNewTexture) {
        if (imgData->texture) {
            if (imgData->bindGroup) mDevice->destroyBindGroup(imgData->bindGroup);
            mDevice->destroyTexture(imgData->texture);
        }
        GpuTextureDesc tdesc{};
        tdesc.width = surface->w;
        tdesc.height = surface->h;
        tdesc.format = GpuTextureFormat::BGRA8Unorm;
        tdesc.usage = GpuTextureUsage::TextureBinding | GpuTextureUsage::CopyDst;
        imgData->texture = mDevice->createTexture2D(tdesc);

        // Create bind group with texture + sampler
        GpuBindGroupEntry tEntry{};
        tEntry.binding = 0;
        tEntry.type = GpuBindingType::SampledTexture;
        tEntry.texture = imgData->texture;
        GpuBindGroupDesc bgDesc{ 1, &tEntry };
        imgData->bindGroup = mDevice->createBindGroup(bgDesc);
    }

    // Upload pixel data (BGRA to RGBA if needed)
    mDevice->writeTexture(imgData->texture, 0, 0, surface->w, surface->h,
                          surface->data, surface->stride);

    // Create fullscreen quad vertex buffer (reuse or create once)
    if (!imgData->vertexBuffer) {
        float quadVerts[] = {
            -1.0f,  1.0f, 0.0f, 0.0f,  // top-left
            -1.0f, -1.0f, 0.0f, 1.0f,  // bottom-left
             1.0f, -1.0f, 1.0f, 1.0f,  // bottom-right
            -1.0f,  1.0f, 0.0f, 0.0f,  // top-left (repeat)
             1.0f, -1.0f, 1.0f, 1.0f,  // bottom-right (repeat)
             1.0f,  1.0f, 1.0f, 0.0f,  // top-right
        };
        imgData->vertexBuffer = mDevice->createBuffer(
            GpuBufferDesc{ sizeof(quadVerts), GpuBufferUsage::Vertex, quadVerts });
    }

    return imgData;
}

bool VkRenderer::postUpdate()
{
    //printf("[VkRenderer] postUpdate\n");
    return true;
}

bool VkRenderer::preRender()
{
    VK_PERF_BEGIN();

    // Double-buffered: wait for previous frame's GPU work while CPU recorded this frame
    if (mFrameSubmitted) {
        mDevice->waitSubmit();  // resets CB, begins new CB
        mFrameSubmitted = false;
    }

    // 1. Transition image layout to COLOR_ATTACHMENT_OPTIMAL
    if (mExternalTexture) {
        auto* tex = static_cast<VkTexture*>(mExternalTexture);
        if (tex->image != VK_NULL_HANDLE) {
            auto* vkDev = static_cast<VulkanDevice*>(mDevice);
            vkDev->ensureCmdRecording();
            VkCommandBuffer cmd = vkDev->getCurrentCmdBuf();

            VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
            barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.image = tex->image;
            barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };

            if (tex->memory == VK_NULL_HANDLE) {
                // Swapchain path: handle UNDEFINED (first frame) and PRESENT_SRC_KHR (subsequent)
                if (mExternalLayout == VK_IMAGE_LAYOUT_UNDEFINED) {
                    barrier.srcAccessMask = 0;
                    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                    vkCmdPipelineBarrier(cmd,
                        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                        0, 0, nullptr, 0, nullptr, 1, &barrier);
                } else {
                    barrier.srcAccessMask = VK_ACCESS_MEMORY_READ_BIT;
                    barrier.oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
                    vkCmdPipelineBarrier(cmd,
                        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                        0, 0, nullptr, 0, nullptr, 1, &barrier);
                }
            } else {
                // Internal texture: transition only on first frame (stays COLOR_ATTACHMENT_OPTIMAL)
                if (mExternalLayout != VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
                    barrier.srcAccessMask = 0;
                    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                    vkCmdPipelineBarrier(cmd,
                        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                        0, 0, nullptr, 0, nullptr, 1, &barrier);
                }
            }
            mExternalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        }
    }

    // 2. Begin a single RenderPass for the entire frame
    GpuRenderPassColorAttachment colorAttach{};
    colorAttach.texture = mExternalTexture;
    colorAttach.load  = false;   // CLEAR once at the start
    colorAttach.store = true;
    colorAttach.clearColor[0] = 0.15f;  // dark gray background
    colorAttach.clearColor[1] = 0.15f;
    colorAttach.clearColor[2] = 0.20f;
    colorAttach.clearColor[3] = 1.0f;

    GpuRenderPassDesc rpDesc{};
    rpDesc.colorAttachmentCount = 1;
    rpDesc.colorAttachments = &colorAttach;

    mActiveRenderPass = mDevice->beginRenderPass(rpDesc);
    if (mActiveRenderPass) {
        mActiveRenderPass->setViewport(0, 0, (float)mRenderTargetW, (float)mRenderTargetH);
        mActiveRenderPass->setScissor(0, 0, mRenderTargetW, mRenderTargetH);
    }

    mLastPipeline = nullptr;  // force first shape to bind pipeline
    mLastVertexBuffer = nullptr;
    mLastIndexBuffer  = nullptr;
    mLastBindGroup    = nullptr;

    VK_PERF_END(preRender);
    return true;
}

bool VkRenderer::renderShape(RenderData data)
{
    VK_PERF_BEGIN();

    auto* vkData = static_cast<VkRenderDataShape*>(data);
    if (!vkData || !vkData->vertexBuffer || !mActiveRenderPass) {
        VK_PERF_END(renderShape);
        return false;
    }

    // Draw within the active render pass
    auto* targetPipeline = vkData->fill.isGradient ? mPipelineLinear : mPipelineSolid;
    if (mLastPipeline != targetPipeline) {
        mActiveRenderPass->setRenderPipeline(targetPipeline);
        mLastPipeline = targetPipeline;
    }
    if (vkData->bindGroup && mLastBindGroup != vkData->bindGroup) {
        mActiveRenderPass->setBindGroup(0, vkData->bindGroup);
        mLastBindGroup = vkData->bindGroup;
    }
    if (mLastVertexBuffer != vkData->vertexBuffer) {
        mActiveRenderPass->setVertexBuffer(0, vkData->vertexBuffer);
        mLastVertexBuffer = vkData->vertexBuffer;
    }
    if (mLastIndexBuffer != vkData->indexBuffer) {
        mActiveRenderPass->setIndexBuffer(vkData->indexBuffer, GpuIndexFormat::Uint32);
        mLastIndexBuffer = vkData->indexBuffer;
    }
    mActiveRenderPass->drawIndexed(vkData->indexCount, 1, 0, 0, 0);

    VK_PERF_END(renderShape);
    return true;
}

bool VkRenderer::renderImage(RenderData data)
{
    auto* imgData = static_cast<VkRenderDataImage*>(data);
    if (!imgData || !imgData->texture || !imgData->vertexBuffer || !imgData->bindGroup || !mActiveRenderPass) {
        return false;
    }

    // Bind texture pipeline and draw fullscreen quad
    if (mLastPipeline != mPipelineTexture) {
        mActiveRenderPass->setRenderPipeline(mPipelineTexture);
        mLastPipeline = mPipelineTexture;
    }
    if (mLastBindGroup != imgData->bindGroup) {
        mActiveRenderPass->setBindGroup(0, imgData->bindGroup);
        mLastBindGroup = imgData->bindGroup;
    }
    if (mLastVertexBuffer != imgData->vertexBuffer) {
        mActiveRenderPass->setVertexBuffer(0, imgData->vertexBuffer);
        mLastVertexBuffer = imgData->vertexBuffer;
        mLastIndexBuffer = nullptr;
    }
    mActiveRenderPass->draw(6, 1, 0, 0);

    return true;
}

bool VkRenderer::postRender()
{
    VK_PERF_BEGIN();

    // End the single render pass
    if (mActiveRenderPass) {
        mDevice->endRenderPass(mActiveRenderPass);
        mActiveRenderPass = nullptr;
    }

    // Transition swapchain image layout to PRESENT_SRC in the SAME command buffer
    // (was previously in sync() as a separate submit+waitIdle cycle)
    if (mExternalTexture) {
        auto* tex = static_cast<VkTexture*>(mExternalTexture);
        if (tex->image != VK_NULL_HANDLE && tex->memory == VK_NULL_HANDLE) {
            auto* vkDev = static_cast<VulkanDevice*>(mDevice);
            VkCommandBuffer cmd = vkDev->getCurrentCmdBuf();
            VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
            barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            barrier.dstAccessMask = 0;
            barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
            barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.image = tex->image;
            barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            vkCmdPipelineBarrier(cmd,
                VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                0, 0, nullptr, 0, nullptr, 1, &barrier);
            mExternalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        }
    }

    VK_PERF_END(postRender);
    return true;
}

// ... dispose, region, bounds, blend ... unchanged

bool VkRenderer::sync()
{
    VK_PERF_BEGIN();
#ifdef TVG_VK_PERF_TRACE
    auto t0 = std::chrono::high_resolution_clock::now();
#endif

    mDevice->submit();

#ifdef TVG_VK_PERF_TRACE
    auto t1 = std::chrono::high_resolution_clock::now();
    gPerfTrace.syncSubmit.record(std::chrono::duration<double, std::milli>(t1 - t0).count());
#endif

    // Defer waitSubmit to next frame's preRender for CPU-GPU overlap
    mFrameSubmitted = true;

#ifdef TVG_VK_PERF_TRACE
    gPerfTrace.syncWait.record(0.0);  // no wait in this call
#endif

    VK_PERF_FRAME();
    return true;
}

void VkRenderer::dispose(RenderData data)
{
    auto* vkData = static_cast<VkRenderDataShape*>(data);
    if (vkData) {
        // Cache copies share GPU buffers with cached originals — don't destroy
        if (vkData->isCacheCopy) {
            delete vkData;
            return;
        }

        // Check if this data is in the cache (don't destroy cached entries)
        bool isCached = false;
        for (auto& [h, ptr] : mRenderDataCache) {
            if (ptr == (void*)vkData) { isCached = true; break; }
        }

        if (!isCached) {
            if (vkData->uniformBuffer) mDevice->destroyBuffer(vkData->uniformBuffer);
            // bindGroup is now shared via mBindGroupCache — don't destroy here
            if (vkData->ownsGeometry && vkData->vertexBuffer && vkData->vertexBuffer != mQuadVertexBuffer) {
                mDevice->destroyBuffer(vkData->vertexBuffer);
            }
            if (vkData->ownsGeometry && vkData->indexBuffer && vkData->indexBuffer != mQuadIndexBuffer) {
                mDevice->destroyBuffer(vkData->indexBuffer);
            }
            delete vkData;
        }
    }
}

RenderRegion VkRenderer::region(RenderData data)
{
    return { 0, 0, (int32_t)mRenderTargetW, (int32_t)mRenderTargetH };
}

bool VkRenderer::bounds(RenderData data, Point* pt4, const Matrix& m)
{
    float w = (float)mRenderTargetW;
    float h = (float)mRenderTargetH;
    pt4[0] = { 0, 0 };
    pt4[1] = { w, 0 };
    pt4[2] = { w, h };
    pt4[3] = { 0, h };
    return true;
}

bool VkRenderer::blend(BlendMethod method)
{
    mBlendMethod = method;
    return true;
}

ColorSpace VkRenderer::colorSpace()
{
    return ColorSpace::Unknown;
}

const RenderSurface* VkRenderer::mainSurface()
{
    return &mTargetSurface;
}

bool VkRenderer::clear()
{
    mTargetSurface.w = mRenderTargetW;
    mTargetSurface.h = mRenderTargetH;
    return true;
}
