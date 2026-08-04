/*
 * Copyright (c) 2024 - 2026 ThorVG project. All rights reserved.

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

#include "tvgWgCompositor.h"
#include "tvgWgShaderTypes.h"
#include "../dawn/tvgDawnDevice.h"
#include "../gpu/tvgGpuDevice.h"
#include <iostream>

using namespace tvg;

void WgCompositor::updateViewMat(GpuDevice* device, uint32_t width, uint32_t height)
{
    if (bindGroupViewMat && viewMatWidth == width && viewMatHeight == height) return;

    WgShaderTypeMat4x4f viewMat(width, height);
    bool bufferChanged = !bufferViewMat;

    if (bufferChanged) {
        GpuBufferDesc desc{ .size = sizeof(viewMat), .usage = GpuBufferUsage::Uniform, .initialData = &viewMat };
        bufferViewMat = device->createBuffer(desc);
    } else {
        device->writeBuffer(bufferViewMat, 0, &viewMat, sizeof(viewMat));
    }

    if (bufferChanged || !bindGroupViewMat) {
        if (bindGroupViewMat) device->destroyBindGroup(bindGroupViewMat);
        GpuBindGroupEntry entry{ .binding = 0, .type = GpuBindingType::UniformBuffer, .buffer = bufferViewMat, .bufferOffset = 0, .bufferSize = sizeof(viewMat) };
        GpuBindGroupDesc bgDesc{ .entryCount = 1, .entries = &entry };
        bindGroupViewMat = device->createBindGroup(bgDesc);
    }

    viewMatWidth = width;
    viewMatHeight = height;
}


void WgCompositor::initialize(GpuDevice* device, uint32_t width, uint32_t height)
{
    // pipelines (external handle, do not release)
    pipelines.initialize(device);
    stageBufferGeometry.initialize(device);
    // initialize opacity pool
    initPools(device);
    // allocate global view matrix handles
    updateViewMat(device, width, height);
    // create render targets handles
    resize(device, width, height);
    // composition and blend geometries
    meshDataBlit.blitBox();
    // force stage buffers initialization
    flush(device);
}


void WgCompositor::initPools(GpuDevice* device)
{
    for (uint32_t i = 0; i < 256; i++) {
        float opacity = i / 255.0f;
        GpuBufferDesc desc{ .size = sizeof(float), .usage = GpuBufferUsage::Uniform, .initialData = &opacity };
        bufferOpacities[i] = device->createBuffer(desc);
        GpuBindGroupEntry entry{ .binding = 0, .type = GpuBindingType::UniformBuffer, .buffer = bufferOpacities[i], .bufferOffset = 0, .bufferSize = sizeof(float) };
        GpuBindGroupDesc bgDesc{ .entryCount = 1, .entries = &entry };
        bindGroupOpacities[i] = device->createBindGroup(bgDesc);
    }
}


void WgCompositor::release(GpuDevice* device)
{
    // release render targets handles
    resize(device, 0, 0);
    // release opacity pool
    releasePools(device);
    // release global view matrix handles
    if (bindGroupViewMat) device->destroyBindGroup(bindGroupViewMat);
    if (bufferViewMat) device->destroyBuffer(bufferViewMat);
    viewMatWidth = 0;
    viewMatHeight = 0;
    // release stage buffer
    stageBufferSolidColor.release(device);
    stageBufferPaint.release(device);
    stageBufferViewMat.release(device);
    stageBufferGeometry.release(device);
    // release pipelines
    pipelines.release(device);
}


void WgCompositor::releasePools(GpuDevice* device)
{
    // release opacity pool
    for (uint32_t i = 0; i < 256; i++) {
        if (bindGroupOpacities[i]) device->destroyBindGroup(bindGroupOpacities[i]);
        if (bufferOpacities[i]) device->destroyBuffer(bufferOpacities[i]);
    }
}


void WgCompositor::resize(GpuDevice* device, uint32_t width, uint32_t height) {
    // release existing handles
    if ((this->width != width) || (this->height != height)) {
        if (bindGroupStorageTemp) {
            device->destroyBindGroup(bindGroupStorageTemp);
            bindGroupStorageTemp = nullptr;
        }
        // release intermediate render target
        targetTemp1.release(device);
        targetTemp0.release(device);
        // release global stencil buffer handles (texture and view are the same GpuTexture*)
        if (texDepthStencilMS) { device->destroyTexture(texDepthStencilMS); texDepthStencilMS = nullptr; texViewDepthStencilMS = nullptr; }
        if (texDepthStencil) { device->destroyTexture(texDepthStencil); texDepthStencil = nullptr; texViewDepthStencil = nullptr; }
        // store render target dimensions
        this->height = height;
        this->width = width;
    }

    // create render targets handles
    if ((width != 0) && (height != 0)) {
        // store render target dimensions
        this->width = width;
        this->height = height;
        // update global view matrix handles
        updateViewMat(device, width, height);
        // allocate global stencil buffer handles (DawnTexture wraps both texture and view)
        GpuTextureDesc dsDesc{ .width = width, .height = height, .format = GpuTextureFormat::Depth24Stencil8, .usage = GpuTextureUsage::RenderAttachment, .sampleCount = 1 };
        texDepthStencil = device->createTexture2D(dsDesc);
        texViewDepthStencil = texDepthStencil;
        dsDesc.sampleCount = 4;
        texDepthStencilMS = device->createTexture2D(dsDesc);
        texViewDepthStencilMS = texDepthStencilMS;
        // initialize intermediate render targets
        targetTemp0.initialize(device, width, height);
        targetTemp1.initialize(device, width, height);
        GpuBindGroupEntry entries[2] = {
            { .binding = 0, .type = GpuBindingType::SampledTexture, .texture = targetTemp0.texView },
            { .binding = 1, .type = GpuBindingType::SampledTexture, .texture = targetTemp1.texView }
        };
        GpuBindGroupDesc bgDesc{ .entryCount = 2, .entries = entries };
        bindGroupStorageTemp = device->createBindGroup(bgDesc);
    }
}


RenderRegion WgCompositor::shrinkRenderRegion(const RenderRegion& rect)
{
    return {
        {std::max(0, std::min((int32_t)width, rect.min.x)), std::max(0, std::min((int32_t)height, rect.min.y))},
        {std::max(0, std::min((int32_t)width, rect.max.x)), std::max(0, std::min((int32_t)height, rect.max.y))}
    };
}


void WgCompositor::copyTexture(GpuDevice* device, const WgRenderTarget* dst, const WgRenderTarget* src)
{
    const RenderRegion region = {{0, 0}, {(int32_t)src->width, (int32_t)src->height}};
    copyTexture(device, dst, src, region);
}


void WgCompositor::copyTexture(GpuDevice* device, const WgRenderTarget* dst, const WgRenderTarget* src, const RenderRegion& region)
{
    assert(dst);
    assert(src);
    assert(device);
    auto* dawnDev = static_cast<DawnDevice*>(device);
    auto* dstTex = static_cast<DawnTexture*>(dst->texture);
    auto* srcTex = static_cast<DawnTexture*>(src->texture);
    const WGPUTexelCopyTextureInfo texSrc { .texture = srcTex->wgpuTexture, .origin = { .x = (uint32_t)region.min.x, .y = (uint32_t)region.min.y } };
    const WGPUTexelCopyTextureInfo texDst { .texture = dstTex->wgpuTexture, .origin = { .x = (uint32_t)region.min.x, .y = (uint32_t)region.min.y } };
    const WGPUExtent3D copySize { .width = region.w(), .height = region.h(), .depthOrArrayLayers = 1 };
    wgpuCommandEncoderCopyTextureToTexture(dawnDev->wgpuCommandEncoder(), &texSrc, &texDst, &copySize);
}


void WgCompositor::beginRenderPassMS(GpuDevice* device, WgRenderTarget* target, bool clear, const float clearColor[4])
{
    assert(target);
    assert(device);
    // do not start same render pass
    if (target == currentTarget) return;
    // we must to end render pass first
    endRenderPass(device);
    this->currentTarget = target;
    // start new render pass
    float defaultClear[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    if (!clearColor) clearColor = defaultClear;
    GpuRenderPassDepthStencilAttachment depthStencilAttachment{
        .texture = texViewDepthStencilMS,
        .clearDepth = 1.0f,
        .clearStencil = 0,
        .load = false,
        .store = false
    };
    GpuRenderPassColorAttachment colorAttachment{
        .texture = target->texViewMS,
        .resolveTexture = target->texView,
        .load = !clear,
        .store = true
    };
    colorAttachment.clearColor[0] = clearColor[0];
    colorAttachment.clearColor[1] = clearColor[1];
    colorAttachment.clearColor[2] = clearColor[2];
    colorAttachment.clearColor[3] = clearColor[3];
    GpuRenderPassDesc renderPassDesc{ .colorAttachmentCount = 1, .colorAttachments = &colorAttachment, .depthStencilAttachment = &depthStencilAttachment };
    renderPassEncoder = device->beginRenderPass(renderPassDesc);
    assert(renderPassEncoder);
}


void WgCompositor::beginRenderPass(GpuDevice* device, WgRenderTarget* target)
{
    assert(!renderPassEncoder);
    assert(device);
    currentTarget = target;
    GpuRenderPassDepthStencilAttachment depthStencilAttachment{
        .texture = texViewDepthStencil,
        .load = true,
        .store = false
    };
    GpuRenderPassColorAttachment colorAttachment {
        .texture = target->texView,
        .load = true,
        .store = true,
    };
    GpuRenderPassDesc renderPassDesc{ .colorAttachmentCount = 1, .colorAttachments = &colorAttachment, .depthStencilAttachment = &depthStencilAttachment };
    renderPassEncoder = device->beginRenderPass(renderPassDesc);
}


void WgCompositor::endRenderPass(GpuDevice* device)
{
    if (currentTarget) {
        assert(renderPassEncoder);
        device->endRenderPass(renderPassEncoder);
        renderPassEncoder = nullptr;
        currentTarget = nullptr;
    }
}

void WgCompositor::reset(GpuDevice* device)
{
    stageBufferGeometry.clear();
    stageBufferSolidColor.clear();
    stageBufferPaint.clear();
    stageBufferViewMat.clear();
}


void WgCompositor::flush(GpuDevice* device)
{
    stageBufferGeometry.append(&meshDataBlit);
    stageBufferGeometry.flush(device);
    stageBufferSolidColor.flush(device);
    stageBufferPaint.flush(device);
    stageBufferViewMat.flush(device);
    device->submit();
}


void WgCompositor::requestShape(WgRenderDataShape* renderData)
{
    stageBufferGeometry.append(renderData);

    auto& shapeSettings = renderData->renderSettingsShape;
    if (shapeSettings.fillType == WgRenderSettingsType::Solid) shapeSettings.solidColorInd = stageBufferSolidColor.append(shapeSettings.settings.color);
    else shapeSettings.bindGroupInd = stageBufferPaint.append(shapeSettings.settings);

    if (renderData->meshStrokes.vbuffer.count > 0) {
        Matrix viewMatrix{2.0f / width, 0.0f, -1.0f, 0.0f, -2.0f / height, 1.0f, 0.0f, 0.0f, 1.0f};
        WgShaderTypeMat4x4fBlock strokeViewMat{{viewMatrix * renderData->transform}, {}};
        renderData->strokeViewMatInd = stageBufferViewMat.append(strokeViewMat);
    }

    if (!renderData->renderSettingsStroke.skip && renderData->meshStrokes.vbuffer.count > 0) {
        auto& strokeSettings = renderData->renderSettingsStroke;
        if (strokeSettings.fillType == WgRenderSettingsType::Solid) strokeSettings.solidColorInd = stageBufferSolidColor.append(strokeSettings.settings.color);
        else strokeSettings.bindGroupInd = stageBufferPaint.append(strokeSettings.settings);
    }
    ARRAY_FOREACH(p, renderData->clips)
        requestShape((WgRenderDataShape*)(*p));
}


void WgCompositor::requestImage(WgRenderDataPicture* renderData)
{
    stageBufferGeometry.append(renderData);
    renderData->renderSettings.bindGroupInd = stageBufferPaint.append(renderData->renderSettings.settings);
    ARRAY_FOREACH(p, renderData->clips)
        requestShape((WgRenderDataShape*)(*p));
}


void WgCompositor::renderShape(GpuDevice* device, WgRenderDataShape* renderData, BlendMethod blendMethod)
{
    assert(renderData);
    assert(renderPassEncoder);
    // apply clip path if necessary
    if (!renderData->clips.empty()) {
        renderClipPath(device, renderData);
        if (renderData->strokeFirst) {
            clipStrokes(device, renderData);
            clipShape(device, renderData);
        } else {
            clipShape(device, renderData);
            clipStrokes(device, renderData);
        }
        clearClipPath(device, renderData);
    // use custom blending
    } else if (blendMethod != BlendMethod::Normal) {
        if (renderData->strokeFirst) {
            blendStrokes(device, renderData, blendMethod);
            blendShape(device, renderData, blendMethod);
        } else {
            blendShape(device, renderData, blendMethod);
            blendStrokes(device, renderData, blendMethod);
        }
    // use direct hardware blending
    } else {
        if (renderData->strokeFirst) {
            drawStrokes(device, renderData);
            drawShape(device, renderData);
        } else {
            drawShape(device, renderData);
            drawStrokes(device, renderData);
        }
    }
}


void WgCompositor::renderImage(GpuDevice* device, WgRenderDataPicture* renderData, BlendMethod blendMethod)
{
    assert(renderData);
    assert(renderPassEncoder);
    // apply clip path if necessary
    if (renderData->clips.count != 0) {
        renderClipPath(device, renderData);
        clipImage(device, renderData);
        clearClipPath(device, renderData);
    // use custom blending
    } else if (blendMethod != BlendMethod::Normal)
        blendImage(device, renderData, blendMethod);
    // use direct hardware blending
    else drawImage(device, renderData);
}


void WgCompositor::renderScene(GpuDevice* device, WgRenderTarget* scene, WgCompose* compose)
{
    assert(scene);
    assert(compose);
    assert(renderPassEncoder);
    // use custom blending
    if (compose->blend != BlendMethod::Normal)
        blendScene(device, scene, compose);
    // use direct hardware blending
    else drawScene(device, scene, compose);
}


void WgCompositor::composeScene(GpuDevice* device, WgRenderTarget* src, WgRenderTarget* mask, WgCompose* cmp)
{
    assert(cmp);
    assert(src);
    assert(mask);
    assert(renderPassEncoder);
    RenderRegion rect = shrinkRenderRegion(cmp->aabb);
    renderPassEncoder->setScissor(rect.x(), rect.y(), rect.w(), rect.h());
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, src->bindGroupTexture);
    renderPassEncoder->setBindGroup(1, mask->bindGroupTexture);
    renderPassEncoder->setRenderPipeline(pipelines.scene_compose[(uint32_t)cmp->method]);
    drawMeshImage(device, &meshDataBlit);
}

void WgCompositor::blit(GpuDevice* device, WgRenderTarget* src, GpuTexture* dstView, bool premultiplied)
{
    assert(!renderPassEncoder);
    GpuRenderPassDepthStencilAttachment depthStencilAttachment{
        .texture = texViewDepthStencil,
        .load = true,
        .store = false
    };
    GpuRenderPassColorAttachment colorAttachment { 
        .texture = dstView,
        .load = true,
        .store = true,
    };
    GpuRenderPassDesc renderPassDesc{ .colorAttachmentCount = 1, .colorAttachments = &colorAttachment, .depthStencilAttachment = &depthStencilAttachment };
    renderPassEncoder = device->beginRenderPass(renderPassDesc);
    renderPassEncoder->setBindGroup(0, src->bindGroupTexture);
    renderPassEncoder->setRenderPipeline(premultiplied ? pipelines.blit : pipelines.blit_unpremultiplied);
    drawMeshImage(device, &meshDataBlit);
    device->endRenderPass(renderPassEncoder);
    renderPassEncoder = nullptr;
}


void WgCompositor::drawMesh(GpuDevice* device, WgMeshData* meshData)
{
    assert(meshData);
    assert(renderPassEncoder);
    uint64_t icount = meshData->ibuffer.count;
    uint64_t vsize = meshData->vbuffer.count * sizeof(Point);
    uint64_t isize = icount * sizeof(uint32_t);
    renderPassEncoder->setVertexBuffer(0, stageBufferGeometry.vbuffer_gpu, meshData->voffset);
    renderPassEncoder->setIndexBuffer(stageBufferGeometry.ibuffer_gpu, GpuIndexFormat::Uint32, meshData->ioffset);
    renderPassEncoder->drawIndexed(icount, 1, 0, 0, 0);
};


void WgCompositor::drawMeshSolid(GpuDevice* device, WgMeshData* meshData, uint32_t solidColorInd)
{
    const uint64_t icount = meshData->ibuffer.count;
    const uint64_t vsize = meshData->vbuffer.count * sizeof(Point);
    const uint64_t isize = icount * sizeof(uint32_t);
    const uint64_t csize = sizeof(WgShaderTypeVec4f);
    // One instance (instanceCount = 1): select this draw's single vec4 solid color by offset.
    const uint64_t coffset = solidColorInd * csize;
    renderPassEncoder->setVertexBuffer(0, stageBufferGeometry.vbuffer_gpu, meshData->voffset);
    renderPassEncoder->setVertexBuffer(1, stageBufferSolidColor.vbuffer_gpu, coffset);
    renderPassEncoder->setIndexBuffer(stageBufferGeometry.ibuffer_gpu, GpuIndexFormat::Uint32, meshData->ioffset);
    renderPassEncoder->drawIndexed(icount, 1, 0, 0, 0);
}


void WgCompositor::drawMeshImage(GpuDevice* device, WgMeshData* meshData)
{
    assert(meshData);
    assert(renderPassEncoder);
    uint64_t icount = meshData->ibuffer.count;
    uint64_t vsize = meshData->vbuffer.count * sizeof(Point);
    uint64_t isize = icount * sizeof(uint32_t);
    renderPassEncoder->setVertexBuffer(0, stageBufferGeometry.vbuffer_gpu, meshData->voffset);
    renderPassEncoder->setVertexBuffer(1, stageBufferGeometry.vbuffer_gpu, meshData->toffset);
    renderPassEncoder->setIndexBuffer(stageBufferGeometry.ibuffer_gpu, GpuIndexFormat::Uint32, meshData->ioffset);
    renderPassEncoder->drawIndexed(icount, 1, 0, 0, 0);
};


void WgCompositor::drawShape(GpuDevice* device, WgRenderDataShape* renderData)
{
    assert(renderData);
    assert(renderPassEncoder);
    if (renderData->renderSettingsShape.skip || renderData->meshShape.vbuffer.count == 0 || renderData->viewport.invalid()) return;
    WgRenderSettings& settings = renderData->renderSettingsShape;
    const bool convex = renderData->convex;
    WgMeshData* mesh = renderData->convex ? &renderData->meshShape : &renderData->meshBBox;

    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());

    // setup stencil rules
    if (!convex) {
        GpuRenderPipeline* stencilPipeline = (renderData->fillRule == FillRule::NonZero) ? pipelines.nonzero : pipelines.evenodd;
        renderPassEncoder->setStencilReference(0);
        renderPassEncoder->setBindGroup(0, bindGroupViewMat);
        renderPassEncoder->setRenderPipeline(stencilPipeline);
        // draw to stencil (first pass)
        drawMesh(device, &renderData->meshShape);
    }

    // setup fill rules
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);

    if (settings.fillType == WgRenderSettingsType::Solid) {
        renderPassEncoder->setRenderPipeline(convex ? pipelines.solid_conv : pipelines.solid);
        drawMeshSolid(device, mesh, settings.solidColorInd);
    } else if (settings.fillType == WgRenderSettingsType::Linear) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setRenderPipeline(convex ? pipelines.linear_conv : pipelines.linear);
        drawMesh(device, mesh);
    } else if (settings.fillType == WgRenderSettingsType::Radial) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setRenderPipeline(convex ? pipelines.radial_conv : pipelines.radial);
        drawMesh(device, mesh);
    }
}


void WgCompositor::blendShape(GpuDevice* device, WgRenderDataShape* renderData, BlendMethod blendMethod)
{
    assert(renderData);
    assert(renderPassEncoder);
    if (renderData->renderSettingsShape.skip || renderData->meshShape.vbuffer.count == 0 || renderData->viewport.invalid()) return;
    WgRenderSettings& settings = renderData->renderSettingsShape;
    // copy current render target data to dst target
    WgRenderTarget *target = currentTarget;
    endRenderPass(device);
    copyTexture(device, &targetTemp0, target);
    beginRenderPassMS(device, target, false);
    // render shape with blend settings
    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());
    // setup stencil rules
    GpuRenderPipeline* stencilPipeline = (renderData->fillRule == FillRule::NonZero) ? pipelines.nonzero : pipelines.evenodd;
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setRenderPipeline(stencilPipeline);
    // draw to stencil (first pass)
    drawMesh(device, &renderData->meshShape);
    // setup fill rules
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    uint32_t blendMethodInd = (uint32_t)blendMethod;
    if (settings.fillType == WgRenderSettingsType::Solid) {
        renderPassEncoder->setBindGroup(1, targetTemp0.bindGroupTexture);
        renderPassEncoder->setRenderPipeline(pipelines.solid_blend[blendMethodInd]);
        drawMeshSolid(device, &renderData->meshBBox, settings.solidColorInd);
    } else if (settings.fillType == WgRenderSettingsType::Linear) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setBindGroup(3, targetTemp0.bindGroupTexture);
        renderPassEncoder->setRenderPipeline(pipelines.linear_blend[blendMethodInd]);
        drawMesh(device, &renderData->meshBBox);
    } else if (settings.fillType == WgRenderSettingsType::Radial) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setBindGroup(3, targetTemp0.bindGroupTexture);
        renderPassEncoder->setRenderPipeline(pipelines.radial_blend[blendMethodInd]);
        drawMesh(device, &renderData->meshBBox);
    }
}


void WgCompositor::clipShape(GpuDevice* device, WgRenderDataShape* renderData)
{
    assert(renderData);
    assert(renderPassEncoder);
    if (renderData->renderSettingsShape.skip || renderData->meshShape.vbuffer.count == 0 || renderData->viewport.invalid()) return;
    WgRenderSettings& settings = renderData->renderSettingsShape;
    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());
    // setup stencil rules
    GpuRenderPipeline* stencilPipeline = (renderData->fillRule == FillRule::NonZero) ? pipelines.nonzero : pipelines.evenodd;
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setRenderPipeline(stencilPipeline);
    // draw to stencil (first pass)
    drawMesh(device, &renderData->meshShape);
    // merge depth and stencil buffer
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(1, bindGroupOpacities[128]);
    renderPassEncoder->setRenderPipeline(pipelines.merge_depth_stencil);
    drawMesh(device, &renderData->meshBBox);
    // setup fill rules
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    if (settings.fillType == WgRenderSettingsType::Solid) {
        renderPassEncoder->setRenderPipeline(pipelines.solid);
        drawMeshSolid(device, &renderData->meshBBox, settings.solidColorInd);
    } else if (settings.fillType == WgRenderSettingsType::Linear) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setRenderPipeline(pipelines.linear);
        drawMesh(device, &renderData->meshBBox);
    } else if (settings.fillType == WgRenderSettingsType::Radial) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setRenderPipeline(pipelines.radial);
        drawMesh(device, &renderData->meshBBox);
    }
}


void WgCompositor::drawStrokes(GpuDevice* device, WgRenderDataShape* renderData)
{
    assert(renderData);
    assert(renderPassEncoder);
    if (renderData->renderSettingsStroke.skip || renderData->meshStrokes.vbuffer.count == 0 || renderData->viewport.invalid()) return;
    WgRenderSettings& settings = renderData->renderSettingsStroke;
    auto strokeView = stageBufferViewMat[renderData->strokeViewMatInd];
    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());
    // draw strokes to stencil (first pass)
    // setup stencil rules
    renderPassEncoder->setStencilReference(255);
    renderPassEncoder->setBindGroup(0, strokeView);
    renderPassEncoder->setRenderPipeline(pipelines.direct);
    // draw to stencil (first pass)
    drawMesh(device, &renderData->meshStrokes);
    // setup fill rules
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, strokeView);
    if (settings.fillType == WgRenderSettingsType::Solid) {
        renderPassEncoder->setRenderPipeline(pipelines.solid);
        drawMeshSolid(device, &renderData->meshStrokesBBox, settings.solidColorInd);
    } else if (settings.fillType == WgRenderSettingsType::Linear) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setRenderPipeline(pipelines.linear);
        drawMesh(device, &renderData->meshStrokesBBox);
    } else if (settings.fillType == WgRenderSettingsType::Radial) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setRenderPipeline(pipelines.radial);
        drawMesh(device, &renderData->meshStrokesBBox);
    }
}


void WgCompositor::blendStrokes(GpuDevice* device, WgRenderDataShape* renderData, BlendMethod blendMethod)
{
    assert(renderData);
    assert(renderPassEncoder);
    if (renderData->renderSettingsStroke.skip || renderData->meshStrokes.vbuffer.count == 0 || renderData->viewport.invalid()) return;
    WgRenderSettings& settings = renderData->renderSettingsStroke;
    auto strokeView = stageBufferViewMat[renderData->strokeViewMatInd];
    // copy current render target data to dst target
    WgRenderTarget *target = currentTarget;
    endRenderPass(device);
    copyTexture(device, &targetTemp0, target);
    beginRenderPassMS(device, target, false);
    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());
    // draw strokes to stencil (first pass)
    // setup stencil rules
    renderPassEncoder->setStencilReference(255);
    renderPassEncoder->setBindGroup(0, strokeView);
    renderPassEncoder->setRenderPipeline(pipelines.direct);
    // draw to stencil (first pass)
    drawMesh(device, &renderData->meshStrokes);
    // setup fill rules
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, strokeView);
    uint32_t blendMethodInd = (uint32_t)blendMethod;
    if (settings.fillType == WgRenderSettingsType::Solid) {
        renderPassEncoder->setBindGroup(1, targetTemp0.bindGroupTexture);
        renderPassEncoder->setRenderPipeline(pipelines.solid_blend[blendMethodInd]);
        drawMeshSolid(device, &renderData->meshStrokesBBox, settings.solidColorInd);
    } else if (settings.fillType == WgRenderSettingsType::Linear) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setBindGroup(3, targetTemp0.bindGroupTexture);
        renderPassEncoder->setRenderPipeline(pipelines.linear_blend[blendMethodInd]);
        drawMesh(device, &renderData->meshStrokesBBox);
    } else if (settings.fillType == WgRenderSettingsType::Radial) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setBindGroup(3, targetTemp0.bindGroupTexture);
        renderPassEncoder->setRenderPipeline(pipelines.radial_blend[blendMethodInd]);
        drawMesh(device, &renderData->meshStrokesBBox);
    }
};


void WgCompositor::clipStrokes(GpuDevice* device, WgRenderDataShape* renderData)
{
    assert(renderData);
    assert(renderPassEncoder);
    if (renderData->renderSettingsStroke.skip || renderData->meshStrokes.vbuffer.count == 0 || renderData->viewport.invalid()) return;
    WgRenderSettings& settings = renderData->renderSettingsStroke;
    auto strokeView = stageBufferViewMat[renderData->strokeViewMatInd];
    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());
    // draw strokes to stencil (first pass)
    // setup stencil rules
    renderPassEncoder->setStencilReference(255);
    renderPassEncoder->setBindGroup(0, strokeView);
    renderPassEncoder->setRenderPipeline(pipelines.direct);
    // draw to stencil (first pass)
    drawMesh(device, &renderData->meshStrokes);
    // merge depth and stencil buffer
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setBindGroup(1, bindGroupOpacities[128]);
    renderPassEncoder->setRenderPipeline(pipelines.merge_depth_stencil);
    drawMesh(device, &renderData->meshBBox);
    // setup fill rules
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, strokeView);
    if (settings.fillType == WgRenderSettingsType::Solid) {
        renderPassEncoder->setRenderPipeline(pipelines.solid);
        drawMeshSolid(device, &renderData->meshStrokesBBox, settings.solidColorInd);
    } else if (settings.fillType == WgRenderSettingsType::Linear) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setRenderPipeline(pipelines.linear);
        drawMesh(device, &renderData->meshStrokesBBox);
    } else if (settings.fillType == WgRenderSettingsType::Radial) {
        renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
        renderPassEncoder->setBindGroup(2, settings.gradientData.bindGroup);
        renderPassEncoder->setRenderPipeline(pipelines.radial);
        drawMesh(device, &renderData->meshStrokesBBox);
    }
}


void WgCompositor::drawImage(GpuDevice* device, WgRenderDataPicture* renderData)
{
    assert(renderData);
    assert(renderPassEncoder);
    if (renderData->viewport.invalid() || !renderData->imageBindGroup) return;
    WgRenderSettings& settings = renderData->renderSettings;
    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());
    // draw stencil
    renderPassEncoder->setStencilReference(255);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setRenderPipeline(pipelines.direct);
    drawMeshImage(device, &renderData->meshData);
    // draw image
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
    renderPassEncoder->setBindGroup(2, renderData->imageBindGroup);
    renderPassEncoder->setRenderPipeline(pipelines.image);
    drawMeshImage(device, &renderData->meshData);
}


void WgCompositor::blendImage(GpuDevice* device, WgRenderDataPicture* renderData, BlendMethod blendMethod)
{
    assert(renderData);
    assert(renderPassEncoder);
    if (renderData->viewport.invalid() || !renderData->imageBindGroup) return;
    WgRenderSettings& settings = renderData->renderSettings;
    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());
    // copy current render target data to dst target
    WgRenderTarget *target = currentTarget;
    endRenderPass(device);
    copyTexture(device, &targetTemp0, target);
    beginRenderPassMS(device, target, false);
    // setup stencil rules
    renderPassEncoder->setStencilReference(255);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setRenderPipeline(pipelines.direct);
    drawMeshImage(device, &renderData->meshData);
    // blend image
    uint32_t blendMethodInd = (uint32_t)blendMethod;
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
    renderPassEncoder->setBindGroup(2, renderData->imageBindGroup);
    renderPassEncoder->setBindGroup(3, targetTemp0.bindGroupTexture);
    renderPassEncoder->setRenderPipeline(pipelines.image_blend[blendMethodInd]);
    drawMeshImage(device, &renderData->meshData);
};


void WgCompositor::clipImage(GpuDevice* device, WgRenderDataPicture* renderData)
{
    assert(renderData);
    assert(renderPassEncoder);
    if (renderData->viewport.invalid() || !renderData->imageBindGroup) return;
    WgRenderSettings& settings = renderData->renderSettings;
    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());
    // setup stencil rules
    renderPassEncoder->setStencilReference(255);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setRenderPipeline(pipelines.direct);
    drawMeshImage(device, &renderData->meshData);
    // merge depth and stencil buffer
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(1, bindGroupOpacities[128]);
    renderPassEncoder->setRenderPipeline(pipelines.merge_depth_stencil);
    drawMeshImage(device, &renderData->meshData);
    // draw image
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setBindGroup(1, stageBufferPaint[settings.bindGroupInd]);
    renderPassEncoder->setBindGroup(2, renderData->imageBindGroup);
    renderPassEncoder->setRenderPipeline(pipelines.image);
    drawMeshImage(device, &renderData->meshData);
}


void WgCompositor::drawScene(GpuDevice* device, WgRenderTarget* scene, WgCompose* compose)
{
    assert(scene);
    assert(compose);
    assert(currentTarget);
    // draw scene
    RenderRegion rect = shrinkRenderRegion(compose->aabb);
    renderPassEncoder->setScissor(rect.x(), rect.y(), rect.w(), rect.h());
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, scene->bindGroupTexture);
    renderPassEncoder->setBindGroup(1, bindGroupOpacities[compose->opacity]);
    renderPassEncoder->setRenderPipeline(pipelines.scene);
    drawMeshImage(device, &meshDataBlit);
}


void WgCompositor::blendScene(GpuDevice* device, WgRenderTarget* scene, WgCompose* compose)
{
    assert(scene);
    assert(compose);
    assert(currentTarget);
    // copy current render target data to dst target
    WgRenderTarget *target = currentTarget;
    endRenderPass(device);
    copyTexture(device, &targetTemp0, target);
    beginRenderPassMS(device, target, false);
    // blend scene
    uint32_t blendMethodInd = (uint32_t)compose->blend;
    RenderRegion rect = shrinkRenderRegion(compose->aabb);
    renderPassEncoder->setScissor(rect.x(), rect.y(), rect.w(), rect.h());
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, scene->bindGroupTexture);
    renderPassEncoder->setBindGroup(1, targetTemp0.bindGroupTexture);
    renderPassEncoder->setBindGroup(2, bindGroupOpacities[compose->opacity]);
    renderPassEncoder->setRenderPipeline(pipelines.scene_blend[blendMethodInd]);
    drawMeshImage(device, &meshDataBlit);
}


void WgCompositor::markupClipPath(GpuDevice* device, WgRenderDataShape* renderData)
{
    renderPassEncoder->setScissor(renderData->viewport.x(), renderData->viewport.y(), renderData->viewport.w(), renderData->viewport.h());
    // markup stencil
    if (renderData->meshStrokes.vbuffer.count > 0) {
        renderPassEncoder->setBindGroup(0, stageBufferViewMat[renderData->strokeViewMatInd]);
        renderPassEncoder->setStencilReference(255);
        renderPassEncoder->setRenderPipeline(pipelines.direct);
        drawMesh(device, &renderData->meshStrokes);
    } else if (renderData->meshShape.vbuffer.count > 0) {
        renderPassEncoder->setBindGroup(0, bindGroupViewMat);
        GpuRenderPipeline* stencilPipeline = (renderData->fillRule == FillRule::NonZero) ? pipelines.nonzero : pipelines.evenodd;
        renderPassEncoder->setStencilReference(0);
        renderPassEncoder->setRenderPipeline(stencilPipeline);
        drawMesh(device, &renderData->meshShape);
    }
}


void WgCompositor::renderClipPath(GpuDevice* device, WgRenderDataPaint* paint)
{
    assert(paint);
    assert(renderPassEncoder);
    assert(paint->clips.count > 0);
    // reset scissor rect to full screen
    renderPassEncoder->setScissor(0, 0, width, height);
    // get render data
    WgRenderDataShape* renderData0 = (WgRenderDataShape*)paint->clips[0];
    // markup stencil
    markupClipPath(device, renderData0);
    // copy stencil to depth
    renderPassEncoder->setStencilReference(0);
    renderPassEncoder->setBindGroup(0, bindGroupViewMat);
    renderPassEncoder->setBindGroup(1, bindGroupOpacities[128]);
    renderPassEncoder->setRenderPipeline(pipelines.copy_stencil_to_depth);
    drawMesh(device, &renderData0->meshBBox);
    // merge clip paths with AND logic
    for (auto p = paint->clips.begin() + 1; p < paint->clips.end(); ++p) {
        // get render data
        WgRenderDataShape* renderData = (WgRenderDataShape*)(*p);
        // markup stencil
        markupClipPath(device, renderData);
        // copy stencil to depth (clear stencil)
        renderPassEncoder->setStencilReference(0);
        renderPassEncoder->setBindGroup(0, bindGroupViewMat);
        renderPassEncoder->setBindGroup(1, bindGroupOpacities[190]);
        renderPassEncoder->setRenderPipeline(pipelines.copy_stencil_to_depth_interm);
        drawMesh(device, &renderData->meshBBox);
        // copy depth to stencil
        renderPassEncoder->setStencilReference(1);
        renderPassEncoder->setBindGroup(1, bindGroupOpacities[190]);
        renderPassEncoder->setRenderPipeline(pipelines.copy_depth_to_stencil);
        drawMesh(device, &renderData->meshBBox);
        // clear depth current (keep stencil)
        renderPassEncoder->setStencilReference(0);
        renderPassEncoder->setBindGroup(1, bindGroupOpacities[255]);
        renderPassEncoder->setRenderPipeline(pipelines.clear_depth);
        drawMesh(device, &renderData->meshBBox);
        // clear depth original (keep stencil)
        renderPassEncoder->setStencilReference(0);
        renderPassEncoder->setBindGroup(1, bindGroupOpacities[255]);
        renderPassEncoder->setRenderPipeline(pipelines.clear_depth);
        drawMesh(device, &renderData0->meshBBox);
        // copy stencil to depth (clear stencil)
        renderPassEncoder->setStencilReference(0);
        renderPassEncoder->setBindGroup(1, bindGroupOpacities[128]);
        renderPassEncoder->setRenderPipeline(pipelines.copy_stencil_to_depth);
        drawMesh(device, &renderData->meshBBox);
    }
}


void WgCompositor::clearClipPath(GpuDevice* device, WgRenderDataPaint* paint)
{
    assert(paint);
    assert(renderPassEncoder);
    assert(paint->clips.count > 0);
    // reset scissor rect to full screen
    renderPassEncoder->setScissor(0, 0, width, height);
    // get render data
    ARRAY_FOREACH(p, paint->clips) {
        WgRenderDataShape* renderData = (WgRenderDataShape*)(*p);
        // set transformations
        renderPassEncoder->setStencilReference(0);
        renderPassEncoder->setBindGroup(0, bindGroupViewMat);
        renderPassEncoder->setBindGroup(1, bindGroupOpacities[255]);
        renderPassEncoder->setRenderPipeline(pipelines.clear_depth);
        drawMesh(device, &renderData->meshBBox);
    }
}


bool WgCompositor::gaussianBlur(GpuDevice* device, WgRenderTarget* dst, const RenderEffectGaussianBlur* params, const WgCompose* compose)
{
    assert(dst);
    assert(params);
    assert(params->rd);
    assert(!renderPassEncoder);

    auto renderDataParams = (WgRenderDataEffectParams*)params->rd;
    auto aabb = shrinkRenderRegion(compose->aabb);

    copyTexture(device, &targetTemp0, dst);
    if (params->direction == 0) { // both
        beginRenderPass(device, &targetTemp0); {
            renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
            renderPassEncoder->setBindGroup(0, dst->bindGroupTexture);
            renderPassEncoder->setBindGroup(1, renderDataParams->bindGroupParams);
            renderPassEncoder->setRenderPipeline(pipelines.gaussian_horz);
            drawMeshImage(device, &meshDataBlit);
        } endRenderPass(device);
        beginRenderPass(device, dst); {
            renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
            renderPassEncoder->setBindGroup(0, targetTemp0.bindGroupTexture);
            renderPassEncoder->setBindGroup(1, renderDataParams->bindGroupParams);
            renderPassEncoder->setRenderPipeline(pipelines.gaussian_vert);
            drawMeshImage(device, &meshDataBlit);
        } endRenderPass(device);
    } else if (params->direction == 1) { // horizontal
        beginRenderPass(device, dst); {
            renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
            renderPassEncoder->setBindGroup(0, targetTemp0.bindGroupTexture);
            renderPassEncoder->setBindGroup(1, renderDataParams->bindGroupParams);
            renderPassEncoder->setRenderPipeline(pipelines.gaussian_horz);
            drawMeshImage(device, &meshDataBlit);
        } endRenderPass(device);
    } else if (params->direction == 2) { // vertical
        beginRenderPass(device, dst); {
            renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
            renderPassEncoder->setBindGroup(0, targetTemp0.bindGroupTexture);
            renderPassEncoder->setBindGroup(1, renderDataParams->bindGroupParams);
            renderPassEncoder->setRenderPipeline(pipelines.gaussian_vert);
            drawMeshImage(device, &meshDataBlit);
        } endRenderPass(device);
    }

    return true;
}


bool WgCompositor::dropShadow(GpuDevice* device, WgRenderTarget* dst, const RenderEffectDropShadow* params, const WgCompose* compose)
{
    assert(dst);
    assert(params);
    assert(params->rd);
    assert(!renderPassEncoder);

    auto renderDataParams = (WgRenderDataEffectParams*)params->rd;
    auto aabb = shrinkRenderRegion(compose->aabb);

    copyTexture(device, &targetTemp0, dst);
    copyTexture(device, &targetTemp1, dst);
    if (!tvg::zero(params->sigma)) {
        // horizontal
        beginRenderPass(device, &targetTemp0); {
            renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
            renderPassEncoder->setBindGroup(0, dst->bindGroupTexture);
            renderPassEncoder->setBindGroup(1, renderDataParams->bindGroupParams);
            renderPassEncoder->setRenderPipeline(pipelines.gaussian_horz);
            drawMeshImage(device, &meshDataBlit);
        } endRenderPass(device);
        // vertical
        beginRenderPass(device, &targetTemp1); {
            renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
            renderPassEncoder->setBindGroup(0, targetTemp0.bindGroupTexture);
            renderPassEncoder->setBindGroup(1, renderDataParams->bindGroupParams);
            renderPassEncoder->setRenderPipeline(pipelines.gaussian_vert);
            drawMeshImage(device, &meshDataBlit);
        } endRenderPass(device);
    }
    // drop shadow
    copyTexture(device, &targetTemp0, dst, aabb);
    beginRenderPass(device, dst); {
        renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
        renderPassEncoder->setBindGroup(0, targetTemp0.bindGroupTexture);
        renderPassEncoder->setBindGroup(1, targetTemp1.bindGroupTexture);
        renderPassEncoder->setBindGroup(2, renderDataParams->bindGroupParams);
        renderPassEncoder->setRenderPipeline(pipelines.dropshadow);
        drawMeshImage(device, &meshDataBlit);
    } endRenderPass(device);
    return true;
}


bool WgCompositor::fillEffect(GpuDevice* device, WgRenderTarget* dst, const RenderEffectFill* params, const WgCompose* compose)
{
    assert(dst);
    assert(params);
    assert(params->rd);
    assert(!renderPassEncoder);

    auto renderDataParams = (WgRenderDataEffectParams*)params->rd;
    auto aabb = shrinkRenderRegion(compose->aabb);

    copyTexture(device, &targetTemp0, dst, aabb);
    beginRenderPass(device, dst); {
        renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
        renderPassEncoder->setBindGroup(0, targetTemp0.bindGroupTexture);
        renderPassEncoder->setBindGroup(1, renderDataParams->bindGroupParams);
        renderPassEncoder->setRenderPipeline(pipelines.fill_effect);
        drawMeshImage(device, &meshDataBlit);
    } endRenderPass(device);

    return true;
}


bool WgCompositor::tintEffect(GpuDevice* device, WgRenderTarget* dst, const RenderEffectTint* params, const WgCompose* compose)
{
    assert(dst);
    assert(params);
    assert(params->rd);
    assert(!renderPassEncoder);

    auto renderDataParams = (WgRenderDataEffectParams*)params->rd;
    auto aabb = shrinkRenderRegion(compose->aabb);

    copyTexture(device, &targetTemp0, dst, aabb);
    beginRenderPass(device, dst); {
        renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
        renderPassEncoder->setBindGroup(0, targetTemp0.bindGroupTexture);
        renderPassEncoder->setBindGroup(1, renderDataParams->bindGroupParams);
        renderPassEncoder->setRenderPipeline(pipelines.tint_effect);
        drawMeshImage(device, &meshDataBlit);
    } endRenderPass(device);

    return true;
}

bool WgCompositor::tritoneEffect(GpuDevice* device, WgRenderTarget* dst, const RenderEffectTritone* params, const WgCompose* compose)
{
    assert(dst);
    assert(params);
    assert(params->rd);
    assert(!renderPassEncoder);

    auto renderDataParams = (WgRenderDataEffectParams*)params->rd;
    auto aabb = shrinkRenderRegion(compose->aabb);

    copyTexture(device, &targetTemp0, dst, aabb);
    beginRenderPass(device, dst); {
        renderPassEncoder->setScissor(aabb.x(), aabb.y(), aabb.w(), aabb.h());
        renderPassEncoder->setBindGroup(0, targetTemp0.bindGroupTexture);
        renderPassEncoder->setBindGroup(1, renderDataParams->bindGroupParams);
        renderPassEncoder->setRenderPipeline(pipelines.tritone_effect);
        drawMeshImage(device, &meshDataBlit);
    } endRenderPass(device);

    return true;
}
