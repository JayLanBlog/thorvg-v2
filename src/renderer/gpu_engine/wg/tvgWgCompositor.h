/*
 * Copyright (c) 2024 the ThorVG project. All rights reserved.

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef _TVG_WG_COMPOSITOR_H_
#define _TVG_WG_COMPOSITOR_H_

#include "tvgWgRenderTarget.h"
#include "tvgWgRenderData.h"

namespace tvg {
struct GpuDevice; struct GpuTexture; struct GpuBuffer; struct GpuBindGroup;
struct GpuRenderPass; struct GpuRenderPipeline; struct GpuComputePipeline;
}

struct WgCompose: RenderCompositor
{
    BlendMethod blend{};
    RenderRegion aabb{};
    CompositionFlag flags{};
    bool masked{}; // indicate if composition allocates more than one render target
};

class WgCompositor
{
private:
    // pipelines
    WgPipelines pipelines{};
    // stage buffers
    WgStageBufferGeometry stageBufferGeometry{};
    WgStageBufferSolidColor stageBufferSolidColor{};
    WgStageBufferUniform<WgShaderTypePaintSettings> stageBufferPaint;
    WgStageBufferUniform<WgShaderTypeMat4x4fBlock> stageBufferViewMat;
    // global stencil/depth buffer handles
    tvg::GpuTexture* texDepthStencil{};
    tvg::GpuTexture* texViewDepthStencil{};
    tvg::GpuTexture* texDepthStencilMS{};
    tvg::GpuTexture* texViewDepthStencilMS{};
    // global view matrix handles
    tvg::GpuBuffer* bufferViewMat{};
    tvg::GpuBindGroup* bindGroupViewMat{};
    uint32_t viewMatWidth{};
    uint32_t viewMatHeight{};
    // opacity value pool
    tvg::GpuBuffer* bufferOpacities[256]{};
    tvg::GpuBindGroup* bindGroupOpacities[256]{};
    // current render pass handles
    tvg::GpuRenderPass* renderPassEncoder{};
    WgRenderTarget* currentTarget{};
    // intermediate render targets
    WgRenderTarget targetTemp0;
    WgRenderTarget targetTemp1;
    tvg::GpuBindGroup* bindGroupStorageTemp{};
    // composition and blend geometries
    WgMeshData meshDataBlit;
    // render target dimensions
    uint32_t width{};
    uint32_t height{};
    
    // viewport utilities
    RenderRegion shrinkRenderRegion(const RenderRegion& rect);
    void copyTexture(tvg::GpuDevice* device, const WgRenderTarget* dst, const WgRenderTarget* src);
    void copyTexture(tvg::GpuDevice* device, const WgRenderTarget* dst, const WgRenderTarget* src, const RenderRegion& region);

    // base meshes draw
    void drawMesh(tvg::GpuDevice* device, WgMeshData* meshData);
    void drawMeshSolid(tvg::GpuDevice* device, WgMeshData* meshData, uint32_t solidColorInd);
    void drawMeshImage(tvg::GpuDevice* device, WgMeshData* meshData);

    // shapes
    void drawShape(tvg::GpuDevice* device, WgRenderDataShape* renderData);
    void blendShape(tvg::GpuDevice* device, WgRenderDataShape* renderData, BlendMethod blendMethod);
    void clipShape(tvg::GpuDevice* device, WgRenderDataShape* renderData);

    // strokes
    void drawStrokes(tvg::GpuDevice* device, WgRenderDataShape* renderData);
    void blendStrokes(tvg::GpuDevice* device, WgRenderDataShape* renderData, BlendMethod blendMethod);
    void clipStrokes(tvg::GpuDevice* device, WgRenderDataShape* renderData);

    // images
    void drawImage(tvg::GpuDevice* device, WgRenderDataPicture* renderData);
    void blendImage(tvg::GpuDevice* device, WgRenderDataPicture* renderData, BlendMethod blendMethod);
    void clipImage(tvg::GpuDevice* device, WgRenderDataPicture* renderData);

    // scenes
    void drawScene(tvg::GpuDevice* device, WgRenderTarget* scene, WgCompose* compose);
    void blendScene(tvg::GpuDevice* device, WgRenderTarget* src, WgCompose* compose);

    // the renderer prioritizes clipping with the stroke over the shape's fill
    void markupClipPath(tvg::GpuDevice* device, WgRenderDataShape* renderData);
    void renderClipPath(tvg::GpuDevice* device, WgRenderDataPaint* paint);
    void clearClipPath(tvg::GpuDevice* device, WgRenderDataPaint* paint);
    void updateViewMat(tvg::GpuDevice* device, uint32_t width, uint32_t height);
public:
    void initialize(tvg::GpuDevice* device, uint32_t width, uint32_t height);
    void initPools(tvg::GpuDevice* device);
    void release(tvg::GpuDevice* device);
    void releasePools(tvg::GpuDevice* device);
    void resize(tvg::GpuDevice* device, uint32_t width, uint32_t height);

    // render passes workflow
    void beginRenderPassMS(tvg::GpuDevice* device, WgRenderTarget* target, bool clear, const float clearColor[4] = nullptr);
    void beginRenderPass(tvg::GpuDevice* device, WgRenderTarget* target);
    void endRenderPass(tvg::GpuDevice* device);

    // stage buffers operations
    void reset(tvg::GpuDevice* device);
    void flush(tvg::GpuDevice* device);

    // request shapes for drawing (staging)
    void requestShape(WgRenderDataShape* renderData);
    void requestImage(WgRenderDataPicture* renderData);

    // render shapes, images and scenes
    void renderShape(tvg::GpuDevice* device, WgRenderDataShape* renderData, BlendMethod blendMethod);
    void renderImage(tvg::GpuDevice* device, WgRenderDataPicture* renderData, BlendMethod blendMethod);
    void renderScene(tvg::GpuDevice* device, WgRenderTarget* scene, WgCompose* compose);
    void composeScene(tvg::GpuDevice* device, WgRenderTarget* src, WgRenderTarget* mask, WgCompose* compose);

    // blit render target to texture view (f.e. screen buffer)
    void blit(tvg::GpuDevice* device, WgRenderTarget* src, tvg::GpuTexture* dstView, bool premultiplied);

    // effects
    bool gaussianBlur(tvg::GpuDevice* device, WgRenderTarget* dst, const RenderEffectGaussianBlur* params, const WgCompose* compose);
    bool dropShadow(tvg::GpuDevice* device, WgRenderTarget* dst, const RenderEffectDropShadow* params, const WgCompose* compose);
    bool fillEffect(tvg::GpuDevice* device, WgRenderTarget* dst, const RenderEffectFill* params, const WgCompose* compose);
    bool tintEffect(tvg::GpuDevice* device, WgRenderTarget* dst, const RenderEffectTint* params, const WgCompose* compose);
    bool tritoneEffect(tvg::GpuDevice* device, WgRenderTarget* dst, const RenderEffectTritone* params, const WgCompose* compose);
};

#endif // _TVG_WG_COMPOSITOR_H_
