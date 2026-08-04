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

#ifndef _TVG_VK_RENDERER_H_
#define _TVG_VK_RENDERER_H_

#include "tvgRender.h"
#include "tvgVkDevice.h"

// Per-image RenderData for VK (texture rendering)
 struct VkRenderDataImage {
     GpuTexture*     texture{};
     GpuBindGroup*   bindGroup{};
     GpuBuffer*      vertexBuffer{};
 };

// Vulkan RenderMethod 骨架实现
// 最小功能集：渲染一个带渐变填充的形状
struct VkRenderer : RenderMethod
{
private:
    VulkanDevice*   mDevice{};
    RenderSurface   mTargetSurface;
    BlendMethod     mBlendMethod{};

    // 预构建的 Pipeline
    GpuRenderPipeline*  mPipelineSolid{};
    GpuRenderPipeline*  mPipelineLinear{};
    GpuRenderPipeline*  mPipelineRadial{};
    GpuRenderPipeline*  mPipelineTexture{};  // texture sampling pipeline for images

    // 共享资源
    GpuBuffer*      mQuadVertexBuffer{};
    GpuBuffer*      mQuadIndexBuffer{};
    GpuSampler*     mSamplerLinear{};

    // 渲染尺寸
    uint32_t        mRenderTargetW{256};
    uint32_t        mRenderTargetH{256};

    // 外部 swapchain image (用于 display)
    GpuTexture*     mExternalTexture{};
    GpuTexture*     mOwnedTexture{};  // texture created by target(void*) - needs deletion
    VkImageLayout   mExternalLayout = VK_IMAGE_LAYOUT_UNDEFINED; // track swapchain image layout
    GpuRenderPass*  mActiveRenderPass{};  // single render pass per frame
    GpuRenderPipeline* mLastPipeline = nullptr;  // track last pipeline to skip redundant binds
    GpuBuffer*         mLastVertexBuffer = nullptr;  // track last bound VB
    GpuBuffer*         mLastIndexBuffer  = nullptr;  // track last bound IB
    void*              mLastBindGroup    = nullptr;  // track last bound bindGroup
    bool               mFrameSubmitted = false;  // double-buffered: previous frame pending

    // Vertex buffer cache: hash(worldVerts + triIndices) → {vertexBuffer, indexBuffer}
    std::unordered_map<uint64_t, std::pair<GpuBuffer*, GpuBuffer*>> mVertexCache;

    // RenderData cache: hash(path+transform+fill) → cached VkRenderDataShape*
    std::unordered_map<uint64_t, void*> mRenderDataCache;

    // BindGroup cache: hash(uniformData) → shared BindGroup (dedup across shapes)
    std::unordered_map<uint64_t, void*> mBindGroupCache;

    void initPipelines();
    void releasePipelines();
    void createQuadGeometry();

public:
    VkRenderer(uint32_t threads, EngineOption op);
    ~VkRenderer();

    // -- target 设置 --
    Result target(const VkCanvas::Context& ctx, uint32_t w, uint32_t h, ColorSpace cs);
    Result target(GpuTexture* texture, uint32_t w, uint32_t h, ColorSpace cs);

    // -- 暴露 VulkanDevice 原生句柄给外部 swapchain --
    VulkanDevice* getVulkanDevice() { return mDevice; }

    // -- RenderMethod 核心方法 --
    bool preUpdate() override;
    RenderData prepare(const RenderShape& rshape, RenderData data, const Matrix& transform,
                       const Array<RenderData>& clips, uint8_t opacity,
                       RenderUpdateFlag flags, bool clipper) override;
    RenderData prepare(RenderSurface* surface, RenderData data, const Matrix& transform,
                       const Array<RenderData>& clips, uint8_t opacity,
                       FilterMethod filter, RenderUpdateFlag flags) override;
    bool postUpdate() override;
    bool preRender() override;
    bool renderShape(RenderData data) override;
    bool renderImage(RenderData data) override;
    bool postRender() override;
    void dispose(RenderData data) override;
    RenderRegion region(RenderData data) override;
    bool bounds(RenderData data, Point* pt4, const Matrix& m) override;
    bool blend(BlendMethod method) override;
    ColorSpace colorSpace() override;
    const RenderSurface* mainSurface() override;
    bool clear() override;
    bool sync() override;

    // -- 延后实现的方法 (返回默认值) --
    bool intersectsShape(RenderData data, const RenderRegion& region) override { return false; }
    bool intersectsImage(RenderData data, const RenderRegion& region) override { return false; }
    RenderCompositor* target(const RenderRegion& region, ColorSpace cs, CompositionFlag flags) override { return nullptr; }
    bool beginComposite(RenderCompositor* cmp, MaskMethod method, uint8_t opacity) override { return false; }
    bool endComposite(RenderCompositor* cmp) override { return false; }
    void prepare(RenderEffect* effect, const Matrix& transform) override {}
    bool region(RenderEffect* effect) override { return false; }
    bool render(RenderCompositor* cmp, const RenderEffect* effect, bool direct) override { return false; }
    void dispose(RenderEffect* effect) override {}
    void damage(RenderData rd, const RenderRegion& region) override {}
    bool partial(bool disable) override { return false; }
};

#endif // _TVG_VK_RENDERER_H_
