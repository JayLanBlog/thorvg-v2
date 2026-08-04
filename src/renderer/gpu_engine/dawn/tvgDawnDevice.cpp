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

#include "tvgDawnDevice.h"
#include <cstring>
#include <cassert>

using namespace tvg;

// ============================================================================
//  DawnRenderPass — GpuRenderPass 虚函数实现
// ============================================================================

void DawnRenderPass::setViewport(float x, float y, float width, float height)
{
    wgpuRenderPassEncoderSetViewport(wgpuPass, x, y, width, height, 0.0f, 1.0f);
}

void DawnRenderPass::setScissor(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
    wgpuRenderPassEncoderSetScissorRect(wgpuPass, x, y, width, height);
}

void DawnRenderPass::setRenderPipeline(GpuRenderPipeline* pipeline)
{
    auto* p = static_cast<DawnRenderPipeline*>(pipeline);
    wgpuRenderPassEncoderSetPipeline(wgpuPass, p->wgpuPipeline);
}

void DawnRenderPass::setBindGroup(uint32_t index, GpuBindGroup* bindGroup)
{
    auto* bg = static_cast<DawnBindGroup*>(bindGroup);
    wgpuRenderPassEncoderSetBindGroup(wgpuPass, index, bg->wgpuBindGroup, 0, nullptr);
}

void DawnRenderPass::setVertexBuffer(uint32_t slot, GpuBuffer* buffer, uint64_t offset)
{
    auto* b = static_cast<DawnBuffer*>(buffer);
    wgpuRenderPassEncoderSetVertexBuffer(wgpuPass, slot, b->wgpuBuffer, offset, b->size - offset);
}

void DawnRenderPass::setIndexBuffer(GpuBuffer* buffer, GpuIndexFormat format, uint64_t offset)
{
    auto* b = static_cast<DawnBuffer*>(buffer);
    WGPUIndexFormat wgpuFormat = (format == GpuIndexFormat::Uint32) ? WGPUIndexFormat_Uint32 : WGPUIndexFormat_Uint16;
    wgpuRenderPassEncoderSetIndexBuffer(wgpuPass, b->wgpuBuffer, wgpuFormat, offset, b->size - offset);
}

void DawnRenderPass::setStencilReference(uint32_t reference)
{
    wgpuRenderPassEncoderSetStencilReference(wgpuPass, reference);
}

void DawnRenderPass::draw(uint32_t vertexCount, uint32_t instanceCount,
                          uint32_t firstVertex, uint32_t firstInstance)
{
    wgpuRenderPassEncoderDraw(wgpuPass, vertexCount, instanceCount, firstVertex, firstInstance);
}

void DawnRenderPass::drawIndexed(uint32_t indexCount, uint32_t instanceCount,
                                 uint32_t firstIndex, int32_t baseVertex,
                                 uint32_t firstInstance)
{
    wgpuRenderPassEncoderDrawIndexed(wgpuPass, indexCount, instanceCount, firstIndex, baseVertex, firstInstance);
}


// ============================================================================
//  DawnComputePass — GpuComputePass 虚函数实现
// ============================================================================

void DawnComputePass::setComputePipeline(GpuComputePipeline* pipeline)
{
    auto* p = static_cast<DawnComputePipeline*>(pipeline);
    wgpuComputePassEncoderSetPipeline(wgpuPass, p->wgpuPipeline);
}

void DawnComputePass::setBindGroup(uint32_t index, GpuBindGroup* bindGroup)
{
    auto* bg = static_cast<DawnBindGroup*>(bindGroup);
    wgpuComputePassEncoderSetBindGroup(wgpuPass, index, bg->wgpuBindGroup, 0, nullptr);
}

void DawnComputePass::dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ)
{
    wgpuComputePassEncoderDispatchWorkgroups(wgpuPass, groupCountX, groupCountY, groupCountZ);
}


// ============================================================================
//  DawnDevice — 枚举映射 helpers
// ============================================================================

WGPUTextureFormat DawnDevice::toWgpuFormat(GpuTextureFormat fmt)
{
    switch (fmt) {
        case GpuTextureFormat::RGBA8Unorm:      return WGPUTextureFormat_RGBA8Unorm;
        case GpuTextureFormat::BGRA8Unorm:      return WGPUTextureFormat_BGRA8Unorm;
        case GpuTextureFormat::Depth32Float:    return WGPUTextureFormat_Depth32Float;
        case GpuTextureFormat::Depth24Stencil8: return WGPUTextureFormat_Depth24PlusStencil8;
        default:                                return WGPUTextureFormat_RGBA8Unorm;
    }
}

GpuTextureFormat DawnDevice::toGpuFormat(WGPUTextureFormat fmt)
{
    switch (fmt) {
        case WGPUTextureFormat_RGBA8Unorm:         return GpuTextureFormat::RGBA8Unorm;
        case WGPUTextureFormat_BGRA8Unorm:         return GpuTextureFormat::BGRA8Unorm;
        case WGPUTextureFormat_Depth32Float:       return GpuTextureFormat::Depth32Float;
        case WGPUTextureFormat_Depth24PlusStencil8: return GpuTextureFormat::Depth24Stencil8;
        default:                                    return GpuTextureFormat::RGBA8Unorm;
    }
}

WGPUTextureUsage DawnDevice::toWgpuTextureUsage(GpuTextureUsage u)
{
    WGPUTextureUsage wu = WGPUTextureUsage_None;
    if (static_cast<uint32_t>(u) & static_cast<uint32_t>(GpuTextureUsage::CopySrc))          wu = static_cast<WGPUTextureUsage>(wu | WGPUTextureUsage_CopySrc);
    if (static_cast<uint32_t>(u) & static_cast<uint32_t>(GpuTextureUsage::CopyDst))          wu = static_cast<WGPUTextureUsage>(wu | WGPUTextureUsage_CopyDst);
    if (static_cast<uint32_t>(u) & static_cast<uint32_t>(GpuTextureUsage::TextureBinding))   wu = static_cast<WGPUTextureUsage>(wu | WGPUTextureUsage_TextureBinding);
    if (static_cast<uint32_t>(u) & static_cast<uint32_t>(GpuTextureUsage::StorageBinding))   wu = static_cast<WGPUTextureUsage>(wu | WGPUTextureUsage_StorageBinding);
    if (static_cast<uint32_t>(u) & static_cast<uint32_t>(GpuTextureUsage::RenderAttachment)) wu = static_cast<WGPUTextureUsage>(wu | WGPUTextureUsage_RenderAttachment);
    return wu;
}

WGPUBufferUsage DawnDevice::toWgpuBufferUsage(GpuBufferUsage u)
{
    WGPUBufferUsage wu = WGPUBufferUsage_None;
    if (u & GpuBufferUsage::Vertex)   wu = static_cast<WGPUBufferUsage>(wu | WGPUBufferUsage_Vertex);
    if (u & GpuBufferUsage::Index)    wu = static_cast<WGPUBufferUsage>(wu | WGPUBufferUsage_Index);
    if (u & GpuBufferUsage::Uniform)  wu = static_cast<WGPUBufferUsage>(wu | WGPUBufferUsage_Uniform);
    if (u & GpuBufferUsage::Storage)  wu = static_cast<WGPUBufferUsage>(wu | WGPUBufferUsage_Storage);
    if (u & GpuBufferUsage::MapRead)  wu = static_cast<WGPUBufferUsage>(wu | WGPUBufferUsage_MapRead);
    if (u & GpuBufferUsage::MapWrite) wu = static_cast<WGPUBufferUsage>(wu | WGPUBufferUsage_MapWrite);
    if (u & GpuBufferUsage::CopySrc)  wu = static_cast<WGPUBufferUsage>(wu | WGPUBufferUsage_CopySrc);
    if (u & GpuBufferUsage::CopyDst)  wu = static_cast<WGPUBufferUsage>(wu | WGPUBufferUsage_CopyDst);
    return wu;
}

WGPUBlendFactor DawnDevice::toWgpuBlendFactor(GpuBlendFactor f)
{
    switch (f) {
        case GpuBlendFactor::Zero:             return WGPUBlendFactor_Zero;
        case GpuBlendFactor::One:              return WGPUBlendFactor_One;
        case GpuBlendFactor::Src:              return WGPUBlendFactor_Src;
        case GpuBlendFactor::OneMinusSrc:      return WGPUBlendFactor_OneMinusSrc;
        case GpuBlendFactor::SrcAlpha:         return WGPUBlendFactor_SrcAlpha;
        case GpuBlendFactor::OneMinusSrcAlpha: return WGPUBlendFactor_OneMinusSrcAlpha;
        case GpuBlendFactor::Dst:              return WGPUBlendFactor_Dst;
        case GpuBlendFactor::OneMinusDst:      return WGPUBlendFactor_OneMinusDst;
        case GpuBlendFactor::DstAlpha:         return WGPUBlendFactor_DstAlpha;
        case GpuBlendFactor::OneMinusDstAlpha: return WGPUBlendFactor_OneMinusDstAlpha;
        default:                               return WGPUBlendFactor_One;
    }
}

WGPUBlendOperation DawnDevice::toWgpuBlendOp(GpuBlendOp op)
{
    switch (op) {
        case GpuBlendOp::Add:            return WGPUBlendOperation_Add;
        case GpuBlendOp::Subtract:       return WGPUBlendOperation_Subtract;
        case GpuBlendOp::ReverseSubtract:return WGPUBlendOperation_ReverseSubtract;
        case GpuBlendOp::Min:            return WGPUBlendOperation_Min;
        case GpuBlendOp::Max:            return WGPUBlendOperation_Max;
        default:                         return WGPUBlendOperation_Add;
    }
}

WGPUCompareFunction DawnDevice::toWgpuCompareOp(GpuCompareOp op)
{
    switch (op) {
        case GpuCompareOp::Never:        return WGPUCompareFunction_Never;
        case GpuCompareOp::Less:         return WGPUCompareFunction_Less;
        case GpuCompareOp::Equal:        return WGPUCompareFunction_Equal;
        case GpuCompareOp::LessEqual:    return WGPUCompareFunction_LessEqual;
        case GpuCompareOp::Greater:      return WGPUCompareFunction_Greater;
        case GpuCompareOp::NotEqual:     return WGPUCompareFunction_NotEqual;
        case GpuCompareOp::GreaterEqual: return WGPUCompareFunction_GreaterEqual;
        case GpuCompareOp::Always:       return WGPUCompareFunction_Always;
        default:                         return WGPUCompareFunction_Always;
    }
}

WGPUStencilOperation DawnDevice::toWgpuStencilOp(GpuStencilOp op)
{
    switch (op) {
        case GpuStencilOp::Keep:           return WGPUStencilOperation_Keep;
        case GpuStencilOp::Zero:           return WGPUStencilOperation_Zero;
        case GpuStencilOp::Replace:        return WGPUStencilOperation_Replace;
        case GpuStencilOp::IncrementClamp: return WGPUStencilOperation_IncrementClamp;
        case GpuStencilOp::DecrementClamp: return WGPUStencilOperation_DecrementClamp;
        case GpuStencilOp::Invert:         return WGPUStencilOperation_Invert;
        case GpuStencilOp::IncrementWrap:  return WGPUStencilOperation_IncrementWrap;
        case GpuStencilOp::DecrementWrap:  return WGPUStencilOperation_DecrementWrap;
        default:                           return WGPUStencilOperation_Keep;
    }
}

WGPUPrimitiveTopology DawnDevice::toWgpuTopology(GpuPrimitiveTopology t)
{
    switch (t) {
        case GpuPrimitiveTopology::TriangleList:  return WGPUPrimitiveTopology_TriangleList;
        case GpuPrimitiveTopology::TriangleStrip: return WGPUPrimitiveTopology_TriangleStrip;
        case GpuPrimitiveTopology::PointList:     return WGPUPrimitiveTopology_PointList;
        case GpuPrimitiveTopology::LineList:      return WGPUPrimitiveTopology_LineList;
        default:                                  return WGPUPrimitiveTopology_TriangleList;
    }
}

WGPUIndexFormat DawnDevice::toWgpuIndexFormat(GpuIndexFormat f)
{
    switch (f) {
        case GpuIndexFormat::Uint16: return WGPUIndexFormat_Uint16;
        case GpuIndexFormat::Uint32: return WGPUIndexFormat_Uint32;
        default:                     return WGPUIndexFormat_Uint16;
    }
}

WGPUVertexFormat DawnDevice::toWgpuVertexFormat(GpuVertexFormat f)
{
    switch (f) {
        case GpuVertexFormat::Float32x2: return WGPUVertexFormat_Float32x2;
        case GpuVertexFormat::Float32x3: return WGPUVertexFormat_Float32x3;
        case GpuVertexFormat::Float32x4: return WGPUVertexFormat_Float32x4;
        case GpuVertexFormat::Uint32:    return WGPUVertexFormat_Uint32;
        case GpuVertexFormat::Uint32x2:  return WGPUVertexFormat_Uint32x2;
        case GpuVertexFormat::Uint32x4:  return WGPUVertexFormat_Uint32x4;
        default:                         return WGPUVertexFormat_Float32x2;
    }
}

WGPUVertexStepMode DawnDevice::toWgpuStepMode(GpuVertexStepMode t)
{
    switch (t) {
        case GpuVertexStepMode::Vertex:   return WGPUVertexStepMode_Vertex;
        case GpuVertexStepMode::Instance: return WGPUVertexStepMode_Instance;
        default:                          return WGPUVertexStepMode_Vertex;
    }
}

WGPUFilterMode DawnDevice::toWgpuFilter(GpuFilterMode f)
{
    switch (f) {
        case GpuFilterMode::Nearest: return WGPUFilterMode_Nearest;
        case GpuFilterMode::Linear:  return WGPUFilterMode_Linear;
        default:                     return WGPUFilterMode_Linear;
    }
}

WGPUMipmapFilterMode DawnDevice::toWgpuMipmap(GpuFilterMode f)
{
    switch (f) {
        case GpuFilterMode::Nearest: return WGPUMipmapFilterMode_Nearest;
        case GpuFilterMode::Linear:  return WGPUMipmapFilterMode_Linear;
        default:                     return WGPUMipmapFilterMode_Nearest;
    }
}

WGPUAddressMode DawnDevice::toWgpuAddress(GpuAddressMode a)
{
    switch (a) {
        case GpuAddressMode::ClampToEdge:  return WGPUAddressMode_ClampToEdge;
        case GpuAddressMode::Repeat:       return WGPUAddressMode_Repeat;
        case GpuAddressMode::MirrorRepeat: return WGPUAddressMode_MirrorRepeat;
        default:                           return WGPUAddressMode_ClampToEdge;
    }
}

WGPUShaderStage DawnDevice::toWgpuShaderStage(GpuShaderStage s)
{
    switch (s) {
        case GpuShaderStage::Vertex:   return WGPUShaderStage_Vertex;
        case GpuShaderStage::Fragment: return WGPUShaderStage_Fragment;
        case GpuShaderStage::Compute:  return WGPUShaderStage_Compute;
        default:                       return WGPUShaderStage_Vertex;
    }
}

WGPULoadOp DawnDevice::toWgpuLoadOp(bool load)
{
    return load ? WGPULoadOp_Load : WGPULoadOp_Clear;
}

WGPUStoreOp DawnDevice::toWgpuStoreOp(bool store)
{
    return store ? WGPUStoreOp_Store : WGPUStoreOp_Discard;
}


// ============================================================================
//  DawnDevice — BindGroup Layout 缓存
// ============================================================================

WGPUBindGroupLayout DawnDevice::getOrCreateLayout(const GpuBindGroupEntry* entries, uint32_t count)
{
    // Linear search existing cache
    for (auto& cache : mLayoutCache) {
        if (cache.entries.size() != count) continue;
        bool match = true;
        for (uint32_t i = 0; i < count; i++) {
            if (cache.entries[i].binding != entries[i].binding ||
                cache.entries[i].type    != entries[i].type) {
                match = false;
                break;
            }
        }
        if (match) return cache.layout;
    }

    // Build layout entries
    std::vector<WGPUBindGroupLayoutEntry> layoutEntries;
    layoutEntries.reserve(count);
    for (uint32_t i = 0; i < count; i++) {
        WGPUBindGroupLayoutEntry le = {};
        le.binding = entries[i].binding;
        le.visibility = WGPUShaderStage_Vertex | WGPUShaderStage_Fragment | WGPUShaderStage_Compute;

        switch (entries[i].type) {
            case GpuBindingType::UniformBuffer: {
                le.buffer.type = WGPUBufferBindingType_Uniform;
                le.buffer.hasDynamicOffset = false;
                break;
            }
            case GpuBindingType::StorageBuffer: {
                le.buffer.type = WGPUBufferBindingType_ReadOnlyStorage;
                le.buffer.hasDynamicOffset = false;
                break;
            }
            case GpuBindingType::SampledTexture: {
                le.texture.sampleType = WGPUTextureSampleType_Float;
                le.texture.viewDimension = WGPUTextureViewDimension_2D;
                le.texture.multisampled = false;
                break;
            }
            case GpuBindingType::StorageTexture: {
                le.storageTexture.access = WGPUStorageTextureAccess_WriteOnly;
                le.storageTexture.format = WGPUTextureFormat_RGBA8Unorm;
                le.storageTexture.viewDimension = WGPUTextureViewDimension_2D;
                break;
            }
            case GpuBindingType::Sampler: {
                le.sampler.type = WGPUSamplerBindingType_Filtering;
                break;
            }
        }
        layoutEntries.push_back(le);
    }

    WGPUBindGroupLayoutDescriptor layoutDesc = {};
    layoutDesc.entryCount = count;
    layoutDesc.entries = layoutEntries.data();

    WGPUBindGroupLayout layout = wgpuDeviceCreateBindGroupLayout(mWgpuDevice, &layoutDesc);

    // Cache
    LayoutCacheEntry ce;
    for (uint32_t i = 0; i < count; i++) {
        ce.entries.push_back(entries[i]);
    }
    ce.layout = layout;
    mLayoutCache.push_back(ce);

    return layout;
}


// ============================================================================
//  DawnDevice — 预创建采样器
// ============================================================================

void DawnDevice::initializeSamplers()
{
    GpuSamplerDesc descNearestClamp;
    descNearestClamp.magFilter = GpuFilterMode::Nearest;
    descNearestClamp.minFilter = GpuFilterMode::Nearest;
    descNearestClamp.mipmapFilter = GpuFilterMode::Nearest;
    descNearestClamp.addressModeU = GpuAddressMode::ClampToEdge;
    descNearestClamp.addressModeV = GpuAddressMode::ClampToEdge;
    mSamplerNearestClamp = createSampler(descNearestClamp);

    GpuSamplerDesc descNearestRepeat;
    descNearestRepeat.magFilter = GpuFilterMode::Nearest;
    descNearestRepeat.minFilter = GpuFilterMode::Nearest;
    descNearestRepeat.mipmapFilter = GpuFilterMode::Nearest;
    descNearestRepeat.addressModeU = GpuAddressMode::Repeat;
    descNearestRepeat.addressModeV = GpuAddressMode::Repeat;
    mSamplerNearestRepeat = createSampler(descNearestRepeat);

    GpuSamplerDesc descLinearRepeat;
    descLinearRepeat.magFilter = GpuFilterMode::Linear;
    descLinearRepeat.minFilter = GpuFilterMode::Linear;
    descLinearRepeat.mipmapFilter = GpuFilterMode::Linear;
    descLinearRepeat.addressModeU = GpuAddressMode::Repeat;
    descLinearRepeat.addressModeV = GpuAddressMode::Repeat;
    mSamplerLinearRepeat = createSampler(descLinearRepeat);

    GpuSamplerDesc descLinearMirror;
    descLinearMirror.magFilter = GpuFilterMode::Linear;
    descLinearMirror.minFilter = GpuFilterMode::Linear;
    descLinearMirror.mipmapFilter = GpuFilterMode::Linear;
    descLinearMirror.addressModeU = GpuAddressMode::MirrorRepeat;
    descLinearMirror.addressModeV = GpuAddressMode::MirrorRepeat;
    mSamplerLinearMirror = createSampler(descLinearMirror);

    GpuSamplerDesc descLinearClamp;
    descLinearClamp.magFilter = GpuFilterMode::Linear;
    descLinearClamp.minFilter = GpuFilterMode::Linear;
    descLinearClamp.mipmapFilter = GpuFilterMode::Linear;
    descLinearClamp.addressModeU = GpuAddressMode::ClampToEdge;
    descLinearClamp.addressModeV = GpuAddressMode::ClampToEdge;
    mSamplerLinearClamp = createSampler(descLinearClamp);
}

void DawnDevice::releaseSamplers()
{
    destroySampler(mSamplerLinearClamp);
    destroySampler(mSamplerLinearMirror);
    destroySampler(mSamplerLinearRepeat);
    destroySampler(mSamplerNearestRepeat);
    destroySampler(mSamplerNearestClamp);
}


// ============================================================================
//  DawnDevice — 析构
// ============================================================================

DawnDevice::~DawnDevice()
{
    releaseSamplers();

    // Release pending command buffers
    for (auto& cmd : mPendingCommands) {
        wgpuCommandBufferRelease(cmd);
    }
    mPendingCommands.clear();

    // Release active command encoder
    if (mCommandEncoder) {
        wgpuCommandEncoderRelease(mCommandEncoder);
        mCommandEncoder = nullptr;
    }

    // Release layout cache
    for (auto& cache : mLayoutCache) {
        wgpuBindGroupLayoutRelease(cache.layout);
    }
    mLayoutCache.clear();

    // Release queue
    if (mWgpuQueue) {
        wgpuQueueRelease(mWgpuQueue);
        mWgpuQueue = nullptr;
    }

    // Release device
    if (mWgpuDevice) {
        wgpuDeviceRelease(mWgpuDevice);
        mWgpuDevice = nullptr;
    }

    // Release instance
    if (mWgpuInstance) {
        wgpuInstanceRelease(mWgpuInstance);
        mWgpuInstance = nullptr;
    }
}


// ============================================================================
//  DawnDevice — Buffer
// ============================================================================

GpuBuffer* DawnDevice::createBuffer(const GpuBufferDesc& desc)
{
    WGPUBufferUsage wgpuUsage = toWgpuBufferUsage(desc.usage);
    WGPUBufferDescriptor bufferDesc = {};
    bufferDesc.usage = wgpuUsage;
    bufferDesc.size = desc.size;
    bufferDesc.mappedAtCreation = false;

    WGPUBuffer wgpuBuffer = wgpuDeviceCreateBuffer(mWgpuDevice, &bufferDesc);
    if (!wgpuBuffer) return nullptr;

    // Write initial data if provided
    if (desc.initialData && desc.size > 0) {
        wgpuQueueWriteBuffer(mWgpuQueue, wgpuBuffer, 0, desc.initialData, desc.size);
    }

    auto* buffer = new DawnBuffer();
    buffer->wgpuBuffer = wgpuBuffer;
    buffer->size = desc.size;
    buffer->usage = desc.usage;
    return buffer;
}

void DawnDevice::writeBuffer(GpuBuffer* buffer, uint64_t offset, const void* data, uint64_t size)
{
    auto* b = static_cast<DawnBuffer*>(buffer);
    assert(offset + size <= b->size);
    wgpuQueueWriteBuffer(mWgpuQueue, b->wgpuBuffer, offset, data, size);
}

void* DawnDevice::mapBuffer(GpuBuffer* buffer, uint64_t offset, uint64_t size)
{
    auto* b = static_cast<DawnBuffer*>(buffer);

    // Initiate async map with no callback; we will poll for completion
    WGPUBufferMapCallbackInfo callbackInfo = {};
    callbackInfo.mode = WGPUCallbackMode_WaitAnyOnly;
    callbackInfo.callback = nullptr;
    wgpuBufferMapAsync(b->wgpuBuffer, WGPUMapMode_Write, offset, size, callbackInfo);

    // Poll until the buffer is mapped
    while (wgpuBufferGetMapState(b->wgpuBuffer) != WGPUBufferMapState_Mapped) {
        wgpuInstanceProcessEvents(mWgpuInstance);
    }

    return wgpuBufferGetMappedRange(b->wgpuBuffer, offset, size);
}

void DawnDevice::unmapBuffer(GpuBuffer* buffer)
{
    auto* b = static_cast<DawnBuffer*>(buffer);
    wgpuBufferUnmap(b->wgpuBuffer);
}

void DawnDevice::destroyBuffer(GpuBuffer* buffer)
{
    auto* b = static_cast<DawnBuffer*>(buffer);
    if (b->wgpuBuffer) {
        wgpuBufferDestroy(b->wgpuBuffer);
        wgpuBufferRelease(b->wgpuBuffer);
        b->wgpuBuffer = nullptr;
    }
    delete b;
}


// ============================================================================
//  DawnDevice — Texture
// ============================================================================

GpuTexture* DawnDevice::createTexture2D(const GpuTextureDesc& desc)
{
    WGPUTextureDescriptor texDesc = {};
    texDesc.usage = toWgpuTextureUsage(desc.usage);
    texDesc.dimension = WGPUTextureDimension_2D;
    texDesc.size = { desc.width, desc.height, 1 };
    texDesc.format = toWgpuFormat(desc.format);
    texDesc.mipLevelCount = 1;
    texDesc.sampleCount = desc.sampleCount;

    WGPUTexture wgpuTexture = wgpuDeviceCreateTexture(mWgpuDevice, &texDesc);
    if (!wgpuTexture) return nullptr;

    // Create default texture view
    WGPUTextureViewDescriptor viewDesc = {};
    viewDesc.format = texDesc.format;
    viewDesc.dimension = WGPUTextureViewDimension_2D;
    viewDesc.baseMipLevel = 0;
    viewDesc.mipLevelCount = 1;
    viewDesc.baseArrayLayer = 0;
    viewDesc.arrayLayerCount = 1;
    viewDesc.aspect = WGPUTextureAspect_All;

    WGPUTextureView wgpuView = wgpuTextureCreateView(wgpuTexture, &viewDesc);

    auto* texture = new DawnTexture();
    texture->wgpuTexture = wgpuTexture;
    texture->wgpuTextureView = wgpuView;
    texture->width = desc.width;
    texture->height = desc.height;
    texture->format = desc.format;
    return texture;
}

GpuTexture* DawnDevice::createTexStorage(uint32_t width, uint32_t height, uint32_t textureFormat)
{
    auto wgpuFmt = static_cast<WGPUTextureFormat>(textureFormat);
    GpuTextureDesc desc {};
    desc.width = width;
    desc.height = height;
    desc.format = toGpuFormat(wgpuFmt);
    desc.usage = GpuTextureUsage::CopySrc | GpuTextureUsage::CopyDst |
                 GpuTextureUsage::TextureBinding | GpuTextureUsage::StorageBinding |
                 GpuTextureUsage::RenderAttachment;
    desc.sampleCount = 1;
    return createTexture2D(desc);
}

void DawnDevice::writeTexture(GpuTexture* texture, uint32_t x, uint32_t y,
                              uint32_t width, uint32_t height,
                              const void* data, uint32_t bytesPerRow)
{
    auto* t = static_cast<DawnTexture*>(texture);
    WGPUTexelCopyTextureInfo dst = {};
    dst.texture = t->wgpuTexture;
    dst.mipLevel = 0;
    dst.origin = { x, y, 0 };
    dst.aspect = WGPUTextureAspect_All;

    WGPUTexelCopyBufferLayout layout = {};
    layout.offset = 0;
    layout.bytesPerRow = bytesPerRow;
    layout.rowsPerImage = height;

    WGPUExtent3D writeSize = { width, height, 1 };

    uint64_t dataSize = static_cast<uint64_t>(bytesPerRow) * height;
    wgpuQueueWriteTexture(mWgpuQueue, &dst, data, dataSize, &layout, &writeSize);
}

bool DawnDevice::allocateTexture(GpuTexture*& texture, uint32_t width, uint32_t height, uint32_t textureFormat, const void* data, uint32_t bytesPerRow, uint64_t dataSize)
{
    auto tex = static_cast<DawnTexture*>(texture);
    auto wgpuFmt = static_cast<WGPUTextureFormat>(textureFormat);

    if (tex && tex->width == width && tex->height == height && tex->format == toGpuFormat(wgpuFmt)) {
        // Same size/format -- just update texture data
        WGPUTexelCopyTextureInfo dst = {};
        dst.texture = tex->wgpuTexture;
        dst.mipLevel = 0;
        dst.origin = { 0, 0, 0 };
        dst.aspect = WGPUTextureAspect_All;

        WGPUTexelCopyBufferLayout layout = {};
        layout.offset = 0;
        layout.bytesPerRow = bytesPerRow;
        layout.rowsPerImage = height;

        WGPUExtent3D writeSize = { width, height, 1 };
        wgpuQueueWriteTexture(mWgpuQueue, &dst, data, dataSize, &layout, &writeSize);
        return false;
    } else {
        // Create new texture
        destroyTexture(texture);
        texture = nullptr;

        GpuTextureDesc desc {};
        desc.width = width;
        desc.height = height;
        desc.format = toGpuFormat(wgpuFmt);
        desc.usage = GpuTextureUsage::CopyDst | GpuTextureUsage::TextureBinding;
        desc.sampleCount = 1;
        texture = createTexture2D(desc);

        // Write initial data
        auto* newTex = static_cast<DawnTexture*>(texture);
        WGPUTexelCopyTextureInfo dst = {};
        dst.texture = newTex->wgpuTexture;
        dst.mipLevel = 0;
        dst.origin = { 0, 0, 0 };
        dst.aspect = WGPUTextureAspect_All;

        WGPUTexelCopyBufferLayout layout = {};
        layout.offset = 0;
        layout.bytesPerRow = bytesPerRow;
        layout.rowsPerImage = height;

        WGPUExtent3D writeSize = { width, height, 1 };
        wgpuQueueWriteTexture(mWgpuQueue, &dst, data, dataSize, &layout, &writeSize);
        return true;
    }
}

void DawnDevice::destroyTexture(GpuTexture* texture)
{
    auto* t = static_cast<DawnTexture*>(texture);
    if (t->wgpuTextureView) {
        wgpuTextureViewRelease(t->wgpuTextureView);
        t->wgpuTextureView = nullptr;
    }
    if (t->wgpuTexture) {
        wgpuTextureDestroy(t->wgpuTexture);
        wgpuTextureRelease(t->wgpuTexture);
        t->wgpuTexture = nullptr;
    }
    delete t;
}


// ============================================================================
//  DawnDevice — Sampler
// ============================================================================

GpuSampler* DawnDevice::createSampler(const GpuSamplerDesc& desc)
{
    WGPUSamplerDescriptor samplerDesc = {};
    samplerDesc.addressModeU = toWgpuAddress(desc.addressModeU);
    samplerDesc.addressModeV = toWgpuAddress(desc.addressModeV);
    samplerDesc.addressModeW = WGPUAddressMode_ClampToEdge;
    samplerDesc.magFilter = toWgpuFilter(desc.magFilter);
    samplerDesc.minFilter = toWgpuFilter(desc.minFilter);
    samplerDesc.mipmapFilter = toWgpuMipmap(desc.mipmapFilter);
    samplerDesc.lodMinClamp = 0.0f;
    samplerDesc.lodMaxClamp = 32.0f;
    samplerDesc.maxAnisotropy = 1;

    WGPUSampler wgpuSampler = wgpuDeviceCreateSampler(mWgpuDevice, &samplerDesc);

    auto* sampler = new DawnSampler();
    sampler->wgpuSampler = wgpuSampler;
    sampler->desc = desc;
    return sampler;
}

void DawnDevice::destroySampler(GpuSampler* sampler)
{
    if (!sampler) return;
    auto* s = static_cast<DawnSampler*>(sampler);
    if (s->wgpuSampler) {
        wgpuSamplerRelease(s->wgpuSampler);
        s->wgpuSampler = nullptr;
    }
    delete s;
}


// ============================================================================
//  DawnDevice — ShaderModule
// ============================================================================

GpuShaderModule* DawnDevice::createShaderModule(const GpuShaderModuleDesc& desc)
{
    const char* wgslSource = static_cast<const char*>(desc.source);
    if (!wgslSource && desc.language == GpuShaderLanguage::WGSL) return nullptr;

    WGPUShaderSourceWGSL wgslSourceDesc = {};
    wgslSourceDesc.chain.sType = WGPUSType_ShaderSourceWGSL;
    wgslSourceDesc.code = { wgslSource, WGPU_STRLEN };

    WGPUShaderModuleDescriptor shaderDesc = {};
    shaderDesc.nextInChain = &wgslSourceDesc.chain;

    WGPUShaderModule wgpuModule = wgpuDeviceCreateShaderModule(mWgpuDevice, &shaderDesc);
    if (!wgpuModule) return nullptr;

    auto* mod = new DawnShaderModule();
    mod->wgpuShaderModule = wgpuModule;
    mod->stage = desc.stage;
    return mod;
}

void DawnDevice::destroyShaderModule(GpuShaderModule* shaderModule)
{
    auto* m = static_cast<DawnShaderModule*>(shaderModule);
    if (m->wgpuShaderModule) {
        wgpuShaderModuleRelease(m->wgpuShaderModule);
        m->wgpuShaderModule = nullptr;
    }
    delete m;
}


// ============================================================================
//  DawnDevice — Pipeline
// ============================================================================

GpuRenderPipeline* DawnDevice::createRenderPipeline(const GpuRenderPipelineDesc& desc)
{
    auto* vs = static_cast<DawnShaderModule*>(desc.vertexShader);
    auto* fs = static_cast<DawnShaderModule*>(desc.fragmentShader);

    // --- Vertex buffer layouts ---
    std::vector<WGPUVertexBufferLayout> wgpuVbLayouts;
    std::vector<std::vector<WGPUVertexAttribute>> wgpuVbAttrs;
    wgpuVbLayouts.reserve(desc.vertexBufferLayoutCount);
    wgpuVbAttrs.reserve(desc.vertexBufferLayoutCount);

    for (uint32_t i = 0; i < desc.vertexBufferLayoutCount; i++) {
        auto& layout = desc.vertexBufferLayouts[i];
        std::vector<WGPUVertexAttribute> attrs;
        attrs.reserve(layout.attributeCount);
        for (uint32_t j = 0; j < layout.attributeCount; j++) {
            auto& attr = layout.attributes[j];
            attrs.push_back({
                .format = toWgpuVertexFormat(attr.format),
                .offset = attr.offset,
                .shaderLocation = attr.shaderLocation
            });
        }
        wgpuVbAttrs.push_back(std::move(attrs));
        wgpuVbLayouts.push_back({
            .stepMode = WGPUVertexStepMode_Vertex,
            .arrayStride = layout.arrayStride,
            .attributeCount = layout.attributeCount,
            .attributes = wgpuVbAttrs.back().data()
        });
    }

    // --- Color targets ---
    std::vector<WGPUColorTargetState> colorTargets;
    std::vector<WGPUBlendState> blendStates;
    colorTargets.reserve(desc.colorTargetCount);
    blendStates.reserve(desc.colorTargetCount);

    for (uint32_t i = 0; i < desc.colorTargetCount; i++) {
        auto& bs = desc.blendStates[i];
        WGPUBlendComponent alphaBlend = {
            .operation = toWgpuBlendOp(bs.alphaOp),
            .srcFactor = toWgpuBlendFactor(bs.srcAlphaFactor),
            .dstFactor = toWgpuBlendFactor(bs.dstAlphaFactor),
        };
        WGPUBlendComponent colorBlend = {
            .operation = toWgpuBlendOp(bs.colorOp),
            .srcFactor = toWgpuBlendFactor(bs.srcColorFactor),
            .dstFactor = toWgpuBlendFactor(bs.dstColorFactor),
        };
        blendStates.push_back({
            .color = colorBlend,
            .alpha = alphaBlend,
        });
        colorTargets.push_back({});
        colorTargets.back().format = toWgpuFormat(desc.colorTargetFormats[i]);
        colorTargets.back().writeMask = WGPUColorWriteMask_All;

        if (desc.blendStates[i].enable) {
            colorTargets.back().blend = &blendStates.back();
        }
    }

    // --- Fragment state ---
    WGPUFragmentState fragState = {};
    WGPUFragmentState* pFragState = nullptr;
    if (fs && desc.colorTargetCount > 0) {
        fragState.module = fs->wgpuShaderModule;
        fragState.entryPoint = { "main", WGPU_STRLEN };
        fragState.targetCount = desc.colorTargetCount;
        fragState.targets = colorTargets.data();
        pFragState = &fragState;
    }

    // --- Depth-stencil state ---
    WGPUDepthStencilState depthStencilState = {};
    WGPUDepthStencilState* pDepthStencilState = nullptr;

    bool hasDepthStencil = (desc.depthStencilFormat == GpuTextureFormat::Depth32Float ||
                            desc.depthStencilFormat == GpuTextureFormat::Depth24Stencil8);
    if (hasDepthStencil) {
        depthStencilState.format = toWgpuFormat(desc.depthStencilFormat);
        depthStencilState.depthWriteEnabled = desc.depthStencil.depthWriteEnabled ? WGPUOptionalBool_True : WGPUOptionalBool_False;
        depthStencilState.depthCompare = toWgpuCompareOp(desc.depthStencil.depthCompare);
        depthStencilState.stencilReadMask = desc.depthStencil.stencilReadMask;
        depthStencilState.stencilWriteMask = desc.depthStencil.stencilWriteMask;

        if (desc.depthStencil.stencilEnabled) {
            depthStencilState.stencilFront = {
                .compare = toWgpuCompareOp(desc.depthStencil.stencilFront.compare),
                .failOp = toWgpuStencilOp(desc.depthStencil.stencilFront.failOp),
                .depthFailOp = toWgpuStencilOp(desc.depthStencil.stencilFront.depthFailOp),
                .passOp = toWgpuStencilOp(desc.depthStencil.stencilFront.passOp),
            };
            depthStencilState.stencilBack = {
                .compare = toWgpuCompareOp(desc.depthStencil.stencilBack.compare),
                .failOp = toWgpuStencilOp(desc.depthStencil.stencilBack.failOp),
                .depthFailOp = toWgpuStencilOp(desc.depthStencil.stencilBack.depthFailOp),
                .passOp = toWgpuStencilOp(desc.depthStencil.stencilBack.passOp),
            };
        }
        pDepthStencilState = &depthStencilState;
    }

    // --- Pipeline ---
    WGPURenderPipelineDescriptor pipelineDesc = {};
    pipelineDesc.vertex.module = vs->wgpuShaderModule;
    pipelineDesc.vertex.entryPoint = { "main", WGPU_STRLEN };
    pipelineDesc.vertex.bufferCount = desc.vertexBufferLayoutCount;
    pipelineDesc.vertex.buffers = wgpuVbLayouts.data();
    pipelineDesc.primitive.topology = toWgpuTopology(desc.topology);
    pipelineDesc.primitive.stripIndexFormat = WGPUIndexFormat_Undefined;
    pipelineDesc.primitive.frontFace = WGPUFrontFace_CCW;
    pipelineDesc.primitive.cullMode = WGPUCullMode_None;
    pipelineDesc.depthStencil = pDepthStencilState;
    pipelineDesc.multisample.count = 1;
    pipelineDesc.multisample.mask = 0xFFFFFFFF;
    pipelineDesc.multisample.alphaToCoverageEnabled = false;
    pipelineDesc.fragment = pFragState;

    WGPURenderPipeline wgpuPipeline = wgpuDeviceCreateRenderPipeline(mWgpuDevice, &pipelineDesc);
    if (!wgpuPipeline) return nullptr;

    // Derive bind group layout from pipeline (index 0)
    WGPUBindGroupLayout derivedLayout = wgpuRenderPipelineGetBindGroupLayout(wgpuPipeline, 0);

    auto* pipeline = new DawnRenderPipeline();
    pipeline->wgpuPipeline = wgpuPipeline;
    pipeline->wgpuLayout = derivedLayout;
    return pipeline;
}

GpuComputePipeline* DawnDevice::createComputePipeline(const GpuComputePipelineDesc& desc)
{
    auto* cs = static_cast<DawnShaderModule*>(desc.computeShader);
    if (!cs) return nullptr;

    WGPUComputePipelineDescriptor pipelineDesc = {};
    pipelineDesc.compute.module = cs->wgpuShaderModule;
    pipelineDesc.compute.entryPoint = { "main", WGPU_STRLEN };

    WGPUComputePipeline wgpuPipeline = wgpuDeviceCreateComputePipeline(mWgpuDevice, &pipelineDesc);
    if (!wgpuPipeline) return nullptr;

    WGPUBindGroupLayout derivedLayout = wgpuComputePipelineGetBindGroupLayout(wgpuPipeline, 0);

    auto* pipeline = new DawnComputePipeline();
    pipeline->wgpuPipeline = wgpuPipeline;
    pipeline->wgpuLayout = derivedLayout;
    return pipeline;
}

void DawnDevice::destroyPipeline(GpuRenderPipeline* pipeline)
{
    auto* p = static_cast<DawnRenderPipeline*>(pipeline);
    if (p->wgpuLayout) {
        wgpuBindGroupLayoutRelease(p->wgpuLayout);
        p->wgpuLayout = nullptr;
    }
    if (p->wgpuPipeline) {
        wgpuRenderPipelineRelease(p->wgpuPipeline);
        p->wgpuPipeline = nullptr;
    }
    delete p;
}

void DawnDevice::destroyPipeline(GpuComputePipeline* pipeline)
{
    auto* p = static_cast<DawnComputePipeline*>(pipeline);
    if (p->wgpuLayout) {
        wgpuBindGroupLayoutRelease(p->wgpuLayout);
        p->wgpuLayout = nullptr;
    }
    if (p->wgpuPipeline) {
        wgpuComputePipelineRelease(p->wgpuPipeline);
        p->wgpuPipeline = nullptr;
    }
    delete p;
}


// ============================================================================
//  DawnDevice — BindGroup
// ============================================================================

GpuBindGroup* DawnDevice::createBindGroup(const GpuBindGroupDesc& desc)
{
    WGPUBindGroupLayout layout = getOrCreateLayout(desc.entries, desc.entryCount);
    if (!layout) return nullptr;

    std::vector<WGPUBindGroupEntry> wgpuEntries;
    wgpuEntries.reserve(desc.entryCount);

    for (uint32_t i = 0; i < desc.entryCount; i++) {
        auto& entry = desc.entries[i];
        WGPUBindGroupEntry wgpuEntry = {};
        wgpuEntry.binding = entry.binding;

        switch (entry.type) {
            case GpuBindingType::UniformBuffer:
            case GpuBindingType::StorageBuffer: {
                auto* buf = static_cast<DawnBuffer*>(entry.buffer);
                wgpuEntry.buffer = buf->wgpuBuffer;
                wgpuEntry.offset = entry.bufferOffset;
                wgpuEntry.size = entry.bufferSize > 0 ? entry.bufferSize : buf->size;
                break;
            }
            case GpuBindingType::SampledTexture:
            case GpuBindingType::StorageTexture: {
                auto* tex = static_cast<DawnTexture*>(entry.texture);
                wgpuEntry.textureView = tex->wgpuTextureView;
                break;
            }
            case GpuBindingType::Sampler: {
                auto* sam = static_cast<DawnSampler*>(entry.sampler);
                wgpuEntry.sampler = sam->wgpuSampler;
                break;
            }
        }
        wgpuEntries.push_back(wgpuEntry);
    }

    WGPUBindGroupDescriptor bgDesc = {};
    bgDesc.layout = layout;
    bgDesc.entryCount = desc.entryCount;
    bgDesc.entries = wgpuEntries.data();

    WGPUBindGroup wgpuBindGroup = wgpuDeviceCreateBindGroup(mWgpuDevice, &bgDesc);
    if (!wgpuBindGroup) return nullptr;

    auto* bg = new DawnBindGroup();
    bg->wgpuBindGroup = wgpuBindGroup;
    bg->wgpuLayout = layout;
    return bg;
}

void DawnDevice::destroyBindGroup(GpuBindGroup* bindGroup)
{
    auto* bg = static_cast<DawnBindGroup*>(bindGroup);
    // Note: wgpuLayout is owned by the cache, so we do NOT release it here
    if (bg->wgpuBindGroup) {
        wgpuBindGroupRelease(bg->wgpuBindGroup);
        bg->wgpuBindGroup = nullptr;
    }
    delete bg;
}


// ============================================================================
//  DawnDevice — RenderPass
// ============================================================================

GpuRenderPass* DawnDevice::beginRenderPass(const GpuRenderPassDesc& desc)
{
    // Create command encoder if not already created
    if (!mCommandEncoder) {
        WGPUCommandEncoderDescriptor encoderDesc = {};
        mCommandEncoder = wgpuDeviceCreateCommandEncoder(mWgpuDevice, &encoderDesc);
    }

    // Build color attachments
    std::vector<WGPURenderPassColorAttachment> colorAttachments;
    colorAttachments.reserve(desc.colorAttachmentCount);

    for (uint32_t i = 0; i < desc.colorAttachmentCount; i++) {
        auto& ca = desc.colorAttachments[i];
        auto* tex = static_cast<DawnTexture*>(ca.texture);
        WGPURenderPassColorAttachment wca = {};
        wca.view = tex->wgpuTextureView;
        wca.loadOp = toWgpuLoadOp(ca.load);
        wca.storeOp = toWgpuStoreOp(ca.store);
        wca.clearValue = {
            ca.clearColor[0], ca.clearColor[1], ca.clearColor[2], ca.clearColor[3]
        };
        if (ca.resolveTexture) {
            auto* resolveTex = static_cast<DawnTexture*>(ca.resolveTexture);
            wca.resolveTarget = resolveTex->wgpuTextureView;
        }
        colorAttachments.push_back(wca);
    }

    // Build depth-stencil attachment
    WGPURenderPassDepthStencilAttachment depthStencilAttachment = {};
    WGPURenderPassDepthStencilAttachment* pDepthStencil = nullptr;

    if (desc.depthStencilAttachment && desc.depthStencilAttachment->texture) {
        auto* dsa = desc.depthStencilAttachment;
        auto* dsTex = static_cast<DawnTexture*>(dsa->texture);
        depthStencilAttachment.view = dsTex->wgpuTextureView;
        depthStencilAttachment.depthLoadOp = toWgpuLoadOp(dsa->load);
        depthStencilAttachment.depthStoreOp = toWgpuStoreOp(dsa->store);
        depthStencilAttachment.depthClearValue = dsa->clearDepth;
        depthStencilAttachment.depthReadOnly = false;

        bool isDSFormat = (dsTex->format == GpuTextureFormat::Depth24Stencil8
                        || dsTex->format == GpuTextureFormat::Depth32Float);
        if (isDSFormat && dsTex->format == GpuTextureFormat::Depth24Stencil8) {
            depthStencilAttachment.stencilLoadOp = toWgpuLoadOp(dsa->load);
            depthStencilAttachment.stencilStoreOp = toWgpuStoreOp(dsa->store);
            depthStencilAttachment.stencilClearValue = dsa->clearStencil;
        } else {
            depthStencilAttachment.stencilLoadOp = WGPULoadOp_Undefined;
            depthStencilAttachment.stencilStoreOp = WGPUStoreOp_Undefined;
        }
        pDepthStencil = &depthStencilAttachment;
    }

    WGPURenderPassDescriptor passDesc = {};
    passDesc.colorAttachmentCount = desc.colorAttachmentCount;
    passDesc.colorAttachments = colorAttachments.data();
    passDesc.depthStencilAttachment = pDepthStencil;

    WGPURenderPassEncoder wgpuPass = wgpuCommandEncoderBeginRenderPass(mCommandEncoder, &passDesc);

    auto* pass = new DawnRenderPass();
    pass->wgpuPass = wgpuPass;
    pass->device = this;
    return pass;
}

void DawnDevice::endRenderPass(GpuRenderPass* renderPass)
{
    auto* pass = static_cast<DawnRenderPass*>(renderPass);
    wgpuRenderPassEncoderEnd(pass->wgpuPass);
    wgpuRenderPassEncoderRelease(pass->wgpuPass);
    pass->wgpuPass = nullptr;
    delete pass;
}


// ============================================================================
//  DawnDevice — ComputePass
// ============================================================================

GpuComputePass* DawnDevice::beginComputePass()
{
    if (!mCommandEncoder) {
        WGPUCommandEncoderDescriptor encoderDesc = {};
        mCommandEncoder = wgpuDeviceCreateCommandEncoder(mWgpuDevice, &encoderDesc);
    }

    WGPUComputePassDescriptor passDesc = {};
    WGPUComputePassEncoder wgpuPass = wgpuCommandEncoderBeginComputePass(mCommandEncoder, &passDesc);

    auto* pass = new DawnComputePass();
    pass->wgpuPass = wgpuPass;
    pass->device = this;
    return pass;
}

void DawnDevice::endComputePass(GpuComputePass* computePass)
{
    auto* pass = static_cast<DawnComputePass*>(computePass);
    wgpuComputePassEncoderEnd(pass->wgpuPass);
    wgpuComputePassEncoderRelease(pass->wgpuPass);
    pass->wgpuPass = nullptr;
    delete pass;
}


// ============================================================================
//  DawnDevice — Sync
// ============================================================================

void DawnDevice::submit()
{
    if (!mCommandEncoder) return;

    WGPUCommandBufferDescriptor cmdDesc = {};
    WGPUCommandBuffer cmdBuffer = wgpuCommandEncoderFinish(mCommandEncoder, &cmdDesc);

    wgpuCommandEncoderRelease(mCommandEncoder);
    mCommandEncoder = nullptr;

    wgpuQueueSubmit(mWgpuQueue, 1, &cmdBuffer);

    mPendingCommands.push_back(cmdBuffer);
}

bool DawnDevice::waitIdle()
{
    wgpuInstanceProcessEvents(mWgpuInstance);

    // Release all completed command buffers
    for (auto& cmd : mPendingCommands) {
        wgpuCommandBufferRelease(cmd);
    }
    mPendingCommands.clear();

    return true;
}
