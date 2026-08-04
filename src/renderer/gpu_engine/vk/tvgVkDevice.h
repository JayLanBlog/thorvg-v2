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

#ifndef _TVG_VK_DEVICE_H_
#define _TVG_VK_DEVICE_H_

#include <vulkan/vulkan.h>
#include <vector>
#include <unordered_map>
#include "tvgGpuDevice.h"

namespace tvg {

// Vulkan 内部 Handle 类型
struct VkBuffer : GpuBuffer {
    ::VkBuffer          buffer = VK_NULL_HANDLE;
    VkDeviceMemory      memory = VK_NULL_HANDLE;
    uint64_t            size{};
    GpuBufferUsage      usage{};
    void*               mapped = nullptr;  // persistent mapping for HOST_VISIBLE buffers
};

struct VkTexture : GpuTexture {
    VkImage             image = VK_NULL_HANDLE;
    VkDeviceMemory      memory = VK_NULL_HANDLE;
    VkImageView         imageView = VK_NULL_HANDLE;
    uint32_t            width{};
    uint32_t            height{};
    GpuTextureFormat    format{};
};

struct VkSampler : GpuSampler {
    ::VkSampler         sampler = VK_NULL_HANDLE;
    GpuSamplerDesc      desc{};
};

struct VkShaderModule : GpuShaderModule {
    ::VkShaderModule    shaderModule = VK_NULL_HANDLE;
    GpuShaderStage      stage{};
};

struct VkRenderPipeline : GpuRenderPipeline {
    VkPipeline          pipeline = VK_NULL_HANDLE;
    VkPipelineLayout    layout = VK_NULL_HANDLE;
    VkDescriptorSetLayout descSetLayout = VK_NULL_HANDLE;
};

struct VkComputePipeline : GpuComputePipeline {
    VkPipeline          pipeline = VK_NULL_HANDLE;
    VkPipelineLayout    layout = VK_NULL_HANDLE;
    VkDescriptorSetLayout descSetLayout = VK_NULL_HANDLE;
};

struct VkBindGroup : GpuBindGroup {
    VkDescriptorSet     descriptorSet = VK_NULL_HANDLE;
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
};

struct VulkanDevice;

struct VkRenderPass : GpuRenderPass {
    VkCommandBuffer     cmdBuf = VK_NULL_HANDLE;
    ::VkRenderPass      vkRenderPass = VK_NULL_HANDLE;
    ::VkFramebuffer     framebuffer = VK_NULL_HANDLE;
    VulkanDevice*       device{};
    VkPipelineLayout    currentLayout = VK_NULL_HANDLE;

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

struct VkComputePass : GpuComputePass {
    VkCommandBuffer     cmdBuf = VK_NULL_HANDLE;
    VulkanDevice*       device{};
    VkPipelineLayout    currentLayout = VK_NULL_HANDLE;

    void setComputePipeline(GpuComputePipeline* pipeline) override;
    void setBindGroup(uint32_t index, GpuBindGroup* bindGroup) override;
    void dispatch(uint32_t groupCountX, uint32_t groupCountY = 1,
                  uint32_t groupCountZ = 1) override;
};

// ============================================================================
//  VulkanDevice
// ============================================================================

struct VulkanDevice : GpuDevice {
private:
    VkInstance          mVkInstance = VK_NULL_HANDLE;
    VkPhysicalDevice    mVkPhysicalDevice = VK_NULL_HANDLE;
    VkDevice            mVkDevice = VK_NULL_HANDLE;
    VkQueue             mGraphicsQueue = VK_NULL_HANDLE;
    uint32_t            mGraphicsQueueFamily{};

    VkCommandPool       mCmdPool = VK_NULL_HANDLE;
    VkCommandBuffer     mCurrentCmdBuf = VK_NULL_HANDLE;
    bool                mCmdRecording{};

    VkDescriptorPool    mDescPool = VK_NULL_HANDLE;

    VkFence             mSubmitFence = VK_NULL_HANDLE;
    bool                mSubmitted{};

    VkDebugUtilsMessengerEXT mDebugMessenger = VK_NULL_HANDLE;

    std::unordered_map<uint32_t, VkDescriptorSetLayout> mLayoutCache;
    std::unordered_map<uint64_t, VkRenderPass>          mRpCache;

    // Cached function pointers (avoid per-frame vkGetDeviceProcAddr)
    PFN_vkCmdBeginRenderingKHR mFnBeginRendering = nullptr;
    PFN_vkCmdEndRenderingKHR   mFnEndRendering = nullptr;

    uint32_t     findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props);
    VkFormat     toVkFormat(GpuTextureFormat fmt);
    uint32_t     hashEntries(const GpuBindGroupEntry* entries, uint32_t count);

public:
    void         ensureCmdRecording();  // public for external layout barriers
    VulkanDevice(VkInstance instance, VkPhysicalDevice pd, VkDevice d, VkQueue q, uint32_t qf);
    ~VulkanDevice() override;

    static VulkanDevice* create(bool enableValidation);

    // -- Buffer --
    GpuBuffer* createBuffer(const GpuBufferDesc& desc) override;
    void writeBuffer(GpuBuffer* buffer, uint64_t offset, const void* data, uint64_t size) override;
    void* mapBuffer(GpuBuffer* buffer, uint64_t offset, uint64_t size) override;
    void unmapBuffer(GpuBuffer* buffer) override;
    void destroyBuffer(GpuBuffer* buffer) override;

    // -- Texture --
    GpuTexture* createTexture2D(const GpuTextureDesc& desc) override;
    GpuTexture* createTexStorage(uint32_t width, uint32_t height, uint32_t textureFormat) override;
    bool allocateTexture(GpuTexture*& texture, uint32_t width, uint32_t height,
                         uint32_t textureFormat, const void* data,
                         uint32_t bytesPerRow, uint64_t dataSize) override;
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
    void waitSubmit();  // wait fence + reset single CB (no pool reset)

    // -- Native handles for external swapchain --
    VkInstance getNativeInstance() const { return mVkInstance; }
    VkPhysicalDevice getNativePhysicalDevice() const { return mVkPhysicalDevice; }
    VkDevice getNativeDevice() const { return mVkDevice; }
    VkQueue getNativeQueue() const { return mGraphicsQueue; }
    uint32_t getQueueFamily() const { return mGraphicsQueueFamily; }
    VkCommandBuffer getCurrentCmdBuf() { ensureCmdRecording(); return mCurrentCmdBuf; }
};

} // namespace tvg

#endif // _TVG_VK_DEVICE_H_
