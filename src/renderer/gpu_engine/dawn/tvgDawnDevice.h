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

#ifndef _TVG_DAWN_DEVICE_H_
#define _TVG_DAWN_DEVICE_H_

#include <webgpu/webgpu.h>
#include <cstdint>
#include <vector>
#include "tvgGpuDevice.h"

namespace tvg {

// ============================================================================
//  Internal Handle Types — WGPU 资源包装
// ============================================================================

struct DawnBuffer : GpuBuffer {
    WGPUBuffer      wgpuBuffer{};
    uint64_t        size{};
    GpuBufferUsage  usage{};
};

struct DawnTexture : GpuTexture {
    WGPUTexture         wgpuTexture{};
    WGPUTextureView     wgpuTextureView{};
    uint32_t            width{};
    uint32_t            height{};
    GpuTextureFormat    format{};
};

struct DawnSampler : GpuSampler {
    WGPUSampler         wgpuSampler{};
    GpuSamplerDesc      desc{};
};

struct DawnShaderModule : GpuShaderModule {
    WGPUShaderModule    wgpuShaderModule{};
    GpuShaderStage      stage{};
};

struct DawnRenderPipeline : GpuRenderPipeline {
    WGPURenderPipeline  wgpuPipeline{};
    WGPUBindGroupLayout wgpuLayout{};   // 从 shader 反射推导
};

struct DawnComputePipeline : GpuComputePipeline {
    WGPUComputePipeline wgpuPipeline{};
    WGPUBindGroupLayout wgpuLayout{};
};

struct DawnBindGroup : GpuBindGroup {
    WGPUBindGroup       wgpuBindGroup{};
    WGPUBindGroupLayout wgpuLayout{};
};

struct DawnDevice;

struct DawnRenderPass : GpuRenderPass {
    WGPURenderPassEncoder wgpuPass{};
    DawnDevice*           device{};

    void setViewport(float x, float y, float width, float height) override;
    void setScissor(uint32_t x, uint32_t y, uint32_t width, uint32_t height) override;
    void setRenderPipeline(GpuRenderPipeline* pipeline) override;
    void setBindGroup(uint32_t index, GpuBindGroup* bindGroup) override;
    void setVertexBuffer(uint32_t slot, GpuBuffer* buffer, uint64_t offset = 0) override;
    void setIndexBuffer(GpuBuffer* buffer, GpuIndexFormat format, uint64_t offset = 0) override;
    void setStencilReference(uint32_t reference) override;
    void draw(uint32_t vertexCount, uint32_t instanceCount = 1,
              uint32_t firstVertex = 0, uint32_t firstInstance = 0) override;
    void drawIndexed(uint32_t indexCount, uint32_t instanceCount = 1,
                     uint32_t firstIndex = 0, int32_t baseVertex = 0,
                     uint32_t firstInstance = 0) override;
};

struct DawnComputePass : GpuComputePass {
    WGPUComputePassEncoder wgpuPass{};
    DawnDevice*            device{};

    void setComputePipeline(GpuComputePipeline* pipeline) override;
    void setBindGroup(uint32_t index, GpuBindGroup* bindGroup) override;
    void dispatch(uint32_t groupCountX, uint32_t groupCountY = 1,
                  uint32_t groupCountZ = 1) override;
};

// ============================================================================
//  DawnDevice — GpuDevice 的 Dawn/wgpu-native 实现
// ============================================================================

struct DawnDevice : GpuDevice {
private:
    WGPUDevice      mWgpuDevice{};
    WGPUQueue       mWgpuQueue{};
    WGPUInstance    mWgpuInstance{};

    // 预创建的采样器
    GpuSampler*     mSamplerNearestClamp{};
    GpuSampler*     mSamplerNearestRepeat{};
    GpuSampler*     mSamplerLinearRepeat{};
    GpuSampler*     mSamplerLinearMirror{};
    GpuSampler*     mSamplerLinearClamp{};

    // Command encoding
    WGPUCommandEncoder  mCommandEncoder{};      // 当前帧的 encoder
    std::vector<WGPUCommandBuffer> mPendingCommands;  // 待提交的 command buffers

    // BindGroup layout 缓存
    struct LayoutCacheEntry {
        std::vector<GpuBindGroupEntry> entries;
        WGPUBindGroupLayout layout;
    };
    std::vector<LayoutCacheEntry> mLayoutCache;

    // helpers
    WGPUBindGroupLayout getOrCreateLayout(const GpuBindGroupEntry* entries, uint32_t count);
    WGPUTextureFormat toWgpuFormat(GpuTextureFormat fmt);
    GpuTextureFormat toGpuFormat(WGPUTextureFormat fmt);
    WGPUTextureUsage toWgpuTextureUsage(GpuTextureUsage u);
    WGPUBufferUsage toWgpuBufferUsage(GpuBufferUsage u);
    WGPUBlendFactor toWgpuBlendFactor(GpuBlendFactor f);
    WGPUBlendOperation toWgpuBlendOp(GpuBlendOp op);
    WGPUCompareFunction toWgpuCompareOp(GpuCompareOp op);
    WGPUStencilOperation toWgpuStencilOp(GpuStencilOp op);
    WGPUPrimitiveTopology toWgpuTopology(GpuPrimitiveTopology t);
    WGPUIndexFormat toWgpuIndexFormat(GpuIndexFormat f);
    WGPUVertexFormat toWgpuVertexFormat(GpuVertexFormat f);
    WGPUVertexStepMode toWgpuStepMode(GpuVertexStepMode t);
    WGPUFilterMode toWgpuFilter(GpuFilterMode f);
    WGPUMipmapFilterMode toWgpuMipmap(GpuFilterMode f);
    WGPUAddressMode toWgpuAddress(GpuAddressMode a);
    WGPUShaderStage toWgpuShaderStage(GpuShaderStage s);
    WGPULoadOp toWgpuLoadOp(bool load);
    WGPUStoreOp toWgpuStoreOp(bool store);

public:
    DawnDevice(WGPUDevice d, WGPUQueue q, WGPUInstance i) :
        mWgpuDevice(d), mWgpuQueue(q), mWgpuInstance(i) {}

    ~DawnDevice() override;

    // -- Buffer --
    GpuBuffer* createBuffer(const GpuBufferDesc& desc) override;
    void writeBuffer(GpuBuffer* buffer, uint64_t offset, const void* data, uint64_t size) override;
    void* mapBuffer(GpuBuffer* buffer, uint64_t offset, uint64_t size) override;
    void unmapBuffer(GpuBuffer* buffer) override;
    void destroyBuffer(GpuBuffer* buffer) override;

    // -- Texture --
    GpuTexture* createTexture2D(const GpuTextureDesc& desc) override;
    GpuTexture* createTexStorage(uint32_t width, uint32_t height, uint32_t textureFormat) override;
    bool allocateTexture(GpuTexture*& texture, uint32_t width, uint32_t height, uint32_t textureFormat, const void* data, uint32_t bytesPerRow, uint64_t dataSize) override;
    void writeTexture(GpuTexture* texture, uint32_t x, uint32_t y,
                      uint32_t width, uint32_t height,
                      const void* data, uint32_t bytesPerRow) override;
    void destroyTexture(GpuTexture* texture) override;

    // -- Sampler --
    GpuSampler* createSampler(const GpuSamplerDesc& desc) override;
    void destroySampler(GpuSampler* sampler) override;

    // -- ShaderModule --
    GpuShaderModule* createShaderModule(const GpuShaderModuleDesc& desc) override;
    void destroyShaderModule(GpuShaderModule* shaderModule) override;

    // -- Pipeline --
    GpuRenderPipeline* createRenderPipeline(const GpuRenderPipelineDesc& desc) override;
    GpuComputePipeline* createComputePipeline(const GpuComputePipelineDesc& desc) override;
    void destroyPipeline(GpuRenderPipeline* pipeline) override;
    void destroyPipeline(GpuComputePipeline* pipeline) override;

    // -- BindGroup --
    GpuBindGroup* createBindGroup(const GpuBindGroupDesc& desc) override;
    void destroyBindGroup(GpuBindGroup* bindGroup) override;

    // -- RenderPass --
    GpuRenderPass* beginRenderPass(const GpuRenderPassDesc& desc) override;
    void endRenderPass(GpuRenderPass* renderPass) override;

    // -- ComputePass --
    GpuComputePass* beginComputePass() override;
    void endComputePass(GpuComputePass* computePass) override;

    // -- Sync --
    void submit() override;
    bool waitIdle() override;

    // -- Dawn-specific helpers (for Renderer) --
    void initializeSamplers();
    void releaseSamplers();

    // WGPU surface operations (passed through from Renderer)

    // 直接访问内部 WGPU handles (供 WgCompositor 和现有代码过渡使用)
    WGPUDevice           wgpuDevice()          const { return mWgpuDevice; }
    WGPUQueue            wgpuQueue()           const { return mWgpuQueue; }
    WGPUCommandEncoder   wgpuCommandEncoder()  const { return mCommandEncoder; }
    GpuSampler* samplerNearestClamp()  const { return mSamplerNearestClamp; }
    GpuSampler* samplerNearestRepeat() const { return mSamplerNearestRepeat; }
    GpuSampler* samplerLinearRepeat()  const { return mSamplerLinearRepeat; }
    GpuSampler* samplerLinearMirror()  const { return mSamplerLinearMirror; }
    GpuSampler* samplerLinearClamp()   const { return mSamplerLinearClamp; }
};

// ============================================================================
//  DawnContext — GpuContext 的 Dawn 实现 (声明在 tvgDawnContext.h)
// ============================================================================

} // namespace tvg

#endif // _TVG_DAWN_DEVICE_H_
