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

#include "tvgVkDevice.h"
#include <cstring>
#include <cassert>

namespace tvg {

// ============================================================================
//  VulkanDevice — 构造函数
// ============================================================================

VulkanDevice::VulkanDevice(VkInstance instance, VkPhysicalDevice pd, VkDevice d, VkQueue q, uint32_t qf)
    : mVkInstance(instance), mVkPhysicalDevice(pd), mVkDevice(d), mGraphicsQueue(q), mGraphicsQueueFamily(qf)
{
    // 创建 command pool
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = mGraphicsQueueFamily;
    vkCreateCommandPool(mVkDevice, &poolInfo, nullptr, &mCmdPool);

    // 创建 descriptor pool (large enough for all per-frame draw calls)
    VkDescriptorPoolSize poolSizes[] = {
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 4096 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2048 },
        { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1024 },
    };
    VkDescriptorPoolCreateInfo dpInfo{};
    dpInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dpInfo.flags = 0;  // Don't use FREE_DESCRIPTOR_SET — causes pool fragmentation
    dpInfo.maxSets = 65536;  // large pool for benchmark workloads
    dpInfo.poolSizeCount = 3;
    dpInfo.pPoolSizes = poolSizes;
    vkCreateDescriptorPool(mVkDevice, &dpInfo, nullptr, &mDescPool);

    // 创建 submit fence
    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    vkCreateFence(mVkDevice, &fenceInfo, nullptr, &mSubmitFence);
}

VulkanDevice::~VulkanDevice()
{
    printf("[VkDevice] destructor begin\n"); fflush(stdout);
    // Always wait for device to be completely idle before destroying
    if (mVkDevice) { printf("[VkDevice] calling vkDeviceWaitIdle...\n"); fflush(stdout); vkDeviceWaitIdle(mVkDevice); }
    printf("[VkDevice] vkDeviceWaitIdle done, cleaning up...\n"); fflush(stdout);
    // Destroy cached descriptor set layouts
    for (auto& kv : mLayoutCache) {
        vkDestroyDescriptorSetLayout(mVkDevice, kv.second, nullptr);
    }
    mLayoutCache.clear();
    // Destroy cached render passes
    for (auto& kv : mRpCache) {
        if (kv.second.framebuffer != VK_NULL_HANDLE)
            vkDestroyFramebuffer(mVkDevice, kv.second.framebuffer, nullptr);
        if (kv.second.vkRenderPass != VK_NULL_HANDLE)
            vkDestroyRenderPass(mVkDevice, kv.second.vkRenderPass, nullptr);
    }
    mRpCache.clear();
    if (mSubmitFence) vkDestroyFence(mVkDevice, mSubmitFence, nullptr);
    if (mDescPool) vkDestroyDescriptorPool(mVkDevice, mDescPool, nullptr);
    if (mCmdPool) vkDestroyCommandPool(mVkDevice, mCmdPool, nullptr);
    if (mDebugMessenger) {
        auto fn = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(mVkInstance, "vkDestroyDebugUtilsMessengerEXT");
        if (fn) fn(mVkInstance, mDebugMessenger, nullptr);
    }
    if (mVkDevice) vkDestroyDevice(mVkDevice, nullptr);
    if (mVkInstance) vkDestroyInstance(mVkInstance, nullptr);
    printf("[VkDevice] destructor complete\n"); fflush(stdout);
}

// ============================================================================
//  内部 helpers
// ============================================================================

uint32_t VulkanDevice::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props)
{
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(mVkPhysicalDevice, &memProps);
    for (uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
        if ((typeFilter & (1 << i)) && (memProps.memoryTypes[i].propertyFlags & props) == props)
            return i;
    }
    return 0; // fallback
}

VkFormat VulkanDevice::toVkFormat(GpuTextureFormat fmt)
{
    switch (fmt) {
        case GpuTextureFormat::RGBA8Unorm:    return VK_FORMAT_R8G8B8A8_UNORM;
        case GpuTextureFormat::BGRA8Unorm:    return VK_FORMAT_B8G8R8A8_UNORM;
        case GpuTextureFormat::Depth32Float:  return VK_FORMAT_D32_SFLOAT;
        case GpuTextureFormat::Depth24Stencil8: return VK_FORMAT_D24_UNORM_S8_UINT;
        default: return VK_FORMAT_R8G8B8A8_UNORM;
    }
}

uint32_t VulkanDevice::hashEntries(const GpuBindGroupEntry* entries, uint32_t count)
{
    uint32_t h = 0;
    for (uint32_t i = 0; i < count; i++) {
        h = h * 31 + entries[i].binding;
        h = h * 31 + static_cast<uint32_t>(entries[i].type);
    }
    return h;
}

void VulkanDevice::ensureCmdRecording()
{
    if (mCmdRecording) return;
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = mCmdPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;
    vkAllocateCommandBuffers(mVkDevice, &allocInfo, &mCurrentCmdBuf);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(mCurrentCmdBuf, &beginInfo);
    mCmdRecording = true;
}

// ============================================================================
//  Buffer
// ============================================================================

GpuBuffer* VulkanDevice::createBuffer(const GpuBufferDesc& desc)
{
    auto* buf = new VkBuffer();
    buf->size = desc.size;
    buf->usage = desc.usage;

    VkBufferUsageFlags vkUsage = 0;
    if (desc.usage & GpuBufferUsage::Vertex)   vkUsage |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    if (desc.usage & GpuBufferUsage::Index)    vkUsage |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    if (desc.usage & GpuBufferUsage::Uniform)  vkUsage |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    if (desc.usage & GpuBufferUsage::Storage)  vkUsage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    if (desc.usage & GpuBufferUsage::MapWrite) vkUsage |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = desc.size;
    bufferInfo.usage = vkUsage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(mVkDevice, &bufferInfo, nullptr, &buf->buffer);

    VkMemoryRequirements memReqs;
    vkGetBufferMemoryRequirements(mVkDevice, buf->buffer, &memReqs);

    VkMemoryPropertyFlags memProps = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memReqs.size;
    allocInfo.memoryTypeIndex = findMemoryType(memReqs.memoryTypeBits, memProps);
    vkAllocateMemory(mVkDevice, &allocInfo, nullptr, &buf->memory);
    vkBindBufferMemory(mVkDevice, buf->buffer, buf->memory, 0);

    // Persistently map HOST_VISIBLE buffers for zero-overhead writes
    vkMapMemory(mVkDevice, buf->memory, 0, desc.size, 0, &buf->mapped);

    if (desc.initialData) {
        memcpy(buf->mapped, desc.initialData, desc.size);
    }
    return buf;
}

void VulkanDevice::writeBuffer(GpuBuffer* buffer, uint64_t offset, const void* data, uint64_t size)
{
    auto* buf = static_cast<VkBuffer*>(buffer);
    if (buf->mapped) {
        memcpy((uint8_t*)buf->mapped + offset, data, size);
    } else {
        void* mapped;
        vkMapMemory(mVkDevice, buf->memory, offset, size, 0, &mapped);
        memcpy(mapped, data, size);
        vkUnmapMemory(mVkDevice, buf->memory);
    }
}

void* VulkanDevice::mapBuffer(GpuBuffer* buffer, uint64_t offset, uint64_t size)
{
    auto* buf = static_cast<VkBuffer*>(buffer);
    void* mapped;
    vkMapMemory(mVkDevice, buf->memory, offset, size, 0, &mapped);
    return mapped;
}

void VulkanDevice::unmapBuffer(GpuBuffer* buffer)
{
    auto* buf = static_cast<VkBuffer*>(buffer);
    vkUnmapMemory(mVkDevice, buf->memory);
}

void VulkanDevice::destroyBuffer(GpuBuffer* buffer)
{
    auto* buf = static_cast<VkBuffer*>(buffer);
    if (buf->mapped) { vkUnmapMemory(mVkDevice, buf->memory); buf->mapped = nullptr; }
    if (buf->buffer) vkDestroyBuffer(mVkDevice, buf->buffer, nullptr);
    if (buf->memory) vkFreeMemory(mVkDevice, buf->memory, nullptr);
    delete buf;
}

// ============================================================================
//  Texture
// ============================================================================

GpuTexture* VulkanDevice::createTexture2D(const GpuTextureDesc& desc)
{
    auto* tex = new VkTexture();
    tex->width = desc.width;
    tex->height = desc.height;
    tex->format = desc.format;

    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = toVkFormat(desc.format);
    imageInfo.extent = { desc.width, desc.height, 1 };
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = static_cast<VkSampleCountFlagBits>(desc.sampleCount);
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    auto usageFlags = static_cast<uint32_t>(desc.usage);
    if (usageFlags & static_cast<uint32_t>(GpuTextureUsage::RenderAttachment)) imageInfo.usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (usageFlags & static_cast<uint32_t>(GpuTextureUsage::StorageBinding)) imageInfo.usage |= VK_IMAGE_USAGE_STORAGE_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    vkCreateImage(mVkDevice, &imageInfo, nullptr, &tex->image);

    VkMemoryRequirements memReqs;
    vkGetImageMemoryRequirements(mVkDevice, tex->image, &memReqs);
    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memReqs.size;
    allocInfo.memoryTypeIndex = findMemoryType(memReqs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    vkAllocateMemory(mVkDevice, &allocInfo, nullptr, &tex->memory);
    vkBindImageMemory(mVkDevice, tex->image, tex->memory, 0);

    // ImageView
    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = tex->image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = toVkFormat(desc.format);
    viewInfo.subresourceRange.aspectMask = (usageFlags & static_cast<uint32_t>(GpuTextureUsage::RenderAttachment)) 
        ? VK_IMAGE_ASPECT_COLOR_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.layerCount = 1;
    vkCreateImageView(mVkDevice, &viewInfo, nullptr, &tex->imageView);

    return tex;
}

GpuTexture* VulkanDevice::createTexStorage(uint32_t width, uint32_t height, uint32_t textureFormat)
{
    auto fmt = static_cast<GpuTextureFormat>(textureFormat);
    return createTexture2D(GpuTextureDesc{
        width, height, fmt,
        static_cast<GpuTextureUsage>(
            static_cast<uint32_t>(GpuTextureUsage::TextureBinding) |
            static_cast<uint32_t>(GpuTextureUsage::CopyDst))
    });
}

bool VulkanDevice::allocateTexture(GpuTexture*& texture, uint32_t width, uint32_t height,
                                    uint32_t textureFormat, const void* data,
                                    uint32_t bytesPerRow, uint64_t dataSize)
{
    auto fmt = static_cast<GpuTextureFormat>(textureFormat);
    texture = createTexture2D(GpuTextureDesc{
        width, height, fmt,
        static_cast<GpuTextureUsage>(
            static_cast<uint32_t>(GpuTextureUsage::TextureBinding) |
            static_cast<uint32_t>(GpuTextureUsage::CopyDst))
    });
    if (!texture) return false;
    if (data && dataSize) {
        writeTexture(texture, 0, 0, width, height, data, bytesPerRow);
    }
    return true;
}

void VulkanDevice::writeTexture(GpuTexture* texture, uint32_t x, uint32_t y,
                                 uint32_t width, uint32_t height,
                                 const void* data, uint32_t bytesPerRow)
{
    auto* tex = static_cast<VkTexture*>(texture);
    if (!tex || !data || !bytesPerRow) return;

    // 计算 staging buffer 大小
    VkDeviceSize stagingSize = bytesPerRow * height;

    // 创建 staging buffer (host-visible)
    ::VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    {
        VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bufferInfo.size = stagingSize;
        bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        vkCreateBuffer(mVkDevice, &bufferInfo, nullptr, &stagingBuffer);

        VkMemoryRequirements memReqs;
        vkGetBufferMemoryRequirements(mVkDevice, stagingBuffer, &memReqs);
        VkMemoryAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
        allocInfo.allocationSize = memReqs.size;
        allocInfo.memoryTypeIndex = findMemoryType(memReqs.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(mVkDevice, &allocInfo, nullptr, &stagingMemory);
        vkBindBufferMemory(mVkDevice, stagingBuffer, stagingMemory, 0);

        // 拷贝数据到 staging buffer
        void* mapped;
        vkMapMemory(mVkDevice, stagingMemory, 0, stagingSize, 0, &mapped);
        if (bytesPerRow == width * 4) {
            memcpy(mapped, data, stagingSize);
        } else {
            // 逐行拷贝，处理 stride 不等宽的情况
            auto* dst = static_cast<uint8_t*>(mapped);
            auto* src = static_cast<const uint8_t*>(data);
            for (uint32_t row = 0; row < height; row++) {
                memcpy(dst + row * width * 4, src + row * bytesPerRow, width * 4);
            }
        }
        vkUnmapMemory(mVkDevice, stagingMemory);
    }

    // 转换 image layout 为 transfer dst
    ensureCmdRecording();
    VkImageMemoryBarrier barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = tex->image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(mCurrentCmdBuf, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT, 0,
                         0, nullptr, 0, nullptr, 1, &barrier);

    // 拷贝 staging buffer → image
    VkBufferImageCopy region{};
    region.bufferOffset = 0;
    region.bufferRowLength = bytesPerRow / 4;
    region.bufferImageHeight = height;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = { static_cast<int32_t>(x), static_cast<int32_t>(y), 0 };
    region.imageExtent = { width, height, 1 };
    vkCmdCopyBufferToImage(mCurrentCmdBuf, stagingBuffer, tex->image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    // 转换回 shader read 布局
    barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(mCurrentCmdBuf, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0,
                         0, nullptr, 0, nullptr, 1, &barrier);

    // 提交并等待完成（简化：骨架阶段 blocking upload）
    vkEndCommandBuffer(mCurrentCmdBuf);
    mCmdRecording = false;
    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &mCurrentCmdBuf;
    vkResetFences(mVkDevice, 1, &mSubmitFence);
    vkQueueSubmit(mGraphicsQueue, 1, &submitInfo, mSubmitFence);
    vkWaitForFences(mVkDevice, 1, &mSubmitFence, VK_TRUE, UINT64_MAX);

    // 释放 staging buffer
    vkDestroyBuffer(mVkDevice, stagingBuffer, nullptr);
    vkFreeMemory(mVkDevice, stagingMemory, nullptr);
}

void VulkanDevice::destroyTexture(GpuTexture* texture)
{
    auto* tex = static_cast<VkTexture*>(texture);
    if (tex->imageView) vkDestroyImageView(mVkDevice, tex->imageView, nullptr);
    if (tex->image) vkDestroyImage(mVkDevice, tex->image, nullptr);
    if (tex->memory) vkFreeMemory(mVkDevice, tex->memory, nullptr);
    delete tex;
}

// ============================================================================
//  Sampler
// ============================================================================

GpuSampler* VulkanDevice::createSampler(const GpuSamplerDesc& desc)
{
    // TODO: 添加 GetOrCreate 去重缓存
    auto* s = new VkSampler();
    s->desc = desc;

    VkFilter filter = (desc.magFilter == GpuFilterMode::Linear) ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    VkSamplerAddressMode addrMode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    if (desc.addressModeU == GpuAddressMode::Repeat) addrMode = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    else if (desc.addressModeU == GpuAddressMode::MirrorRepeat) addrMode = VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = filter;
    samplerInfo.minFilter = filter;
    samplerInfo.addressModeU = addrMode;
    samplerInfo.addressModeV = addrMode;
    samplerInfo.addressModeW = addrMode;
    samplerInfo.maxLod = 1.0f;
    vkCreateSampler(mVkDevice, &samplerInfo, nullptr, &s->sampler);
    return s;
}

void VulkanDevice::destroySampler(GpuSampler* sampler)
{
    auto* s = static_cast<VkSampler*>(sampler);
    if (s->sampler) vkDestroySampler(mVkDevice, s->sampler, nullptr);
    delete s;
}

// ============================================================================
//  ShaderModule
// ============================================================================

GpuShaderModule* VulkanDevice::createShaderModule(const GpuShaderModuleDesc& desc)
{
    auto* sm = new VkShaderModule();
    sm->stage = desc.stage;

    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = desc.sourceLength;
    createInfo.pCode = static_cast<const uint32_t*>(desc.source);
    vkCreateShaderModule(mVkDevice, &createInfo, nullptr, &sm->shaderModule);
    return sm;
}

void VulkanDevice::destroyShaderModule(GpuShaderModule* shaderModule)
{
    auto* sm = static_cast<VkShaderModule*>(shaderModule);
    if (sm->shaderModule) vkDestroyShaderModule(mVkDevice, sm->shaderModule, nullptr);
    delete sm;
}

// ============================================================================
//  Pipeline
// ============================================================================

GpuRenderPipeline* VulkanDevice::createRenderPipeline(const GpuRenderPipelineDesc& desc)
{
    auto* rp = new VkRenderPipeline();

    // Shader stages
    VkPipelineShaderStageCreateInfo stages[2]{};
    auto* vs = static_cast<VkShaderModule*>(desc.vertexShader);
    auto* fs = static_cast<VkShaderModule*>(desc.fragmentShader);
    stages[0] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, vs->shaderModule, "main" };
    stages[1] = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs->shaderModule, "main" };

    // Vertex input
    VkVertexInputBindingDescription bindings[4]{};
    VkVertexInputAttributeDescription attrs[8]{};
    uint32_t attrCount = 0;
    for (uint32_t i = 0; i < desc.vertexBufferLayoutCount; i++) {
        auto& layout = desc.vertexBufferLayouts[i];
        bindings[i] = { i, static_cast<uint32_t>(layout.arrayStride), VK_VERTEX_INPUT_RATE_VERTEX };
        for (uint32_t j = 0; j < layout.attributeCount; j++) {
            // Map GpuVertexFormat to VkFormat
            VkFormat fmt = VK_FORMAT_R32G32_SFLOAT; // default float2
            switch (layout.attributes[j].format) {
                case GpuVertexFormat::Float32:    fmt = VK_FORMAT_R32_SFLOAT;       break;
                case GpuVertexFormat::Float32x2:  fmt = VK_FORMAT_R32G32_SFLOAT;    break;
                case GpuVertexFormat::Float32x3:  fmt = VK_FORMAT_R32G32B32_SFLOAT; break;
                case GpuVertexFormat::Float32x4:  fmt = VK_FORMAT_R32G32B32A32_SFLOAT; break;
                default: break;
            }
            attrs[attrCount++] = { layout.attributes[j].shaderLocation, i, fmt, static_cast<uint32_t>(layout.attributes[j].offset) };
        }
    }
    VkPipelineVertexInputStateCreateInfo vertexInput{ VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    vertexInput.vertexBindingDescriptionCount = desc.vertexBufferLayoutCount;
    vertexInput.pVertexBindingDescriptions = bindings;
    vertexInput.vertexAttributeDescriptionCount = attrCount;
    vertexInput.pVertexAttributeDescriptions = attrs;

    // Dynamic states
    VkDynamicState dynamicStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicState{ VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{ VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewport{ VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    viewport.viewportCount = 1;
    viewport.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{ VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;

    VkPipelineMultisampleStateCreateInfo ms{ VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState blendAttach{};
    blendAttach.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    blendAttach.blendEnable = desc.blendStates[0].enable ? VK_TRUE : VK_FALSE;
    VkPipelineColorBlendStateCreateInfo blend{ VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blend.attachmentCount = 1;
    blend.pAttachments = &blendAttach;

    VkFormat colorFormat = toVkFormat(desc.colorTargetCount > 0 ? desc.colorTargetFormats[0] : GpuTextureFormat::RGBA8Unorm);
    VkPipelineRenderingCreateInfoKHR renderingInfo{ VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR };
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachmentFormats = &colorFormat;

    // Layout — create descriptor set layouts from bind group layout descriptors
    std::vector<VkDescriptorSetLayout> dslayouts;
    for (uint32_t i = 0; i < desc.bindGroupLayoutCount; i++) {
        auto& bgLayout = desc.bindGroupLayouts[i];
        std::vector<VkDescriptorSetLayoutBinding> bindings(bgLayout.entryCount);
        for (uint32_t j = 0; j < bgLayout.entryCount; j++) {
            auto& entry = bgLayout.entries[j];
            VkDescriptorType vkType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            switch (entry.type) {
                case GpuBindingType::UniformBuffer:   vkType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; break;
                case GpuBindingType::StorageBuffer:   vkType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; break;
                case GpuBindingType::SampledTexture:  vkType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; break;
                case GpuBindingType::Sampler:         vkType = VK_DESCRIPTOR_TYPE_SAMPLER; break;
                default: break;
            }
            VkShaderStageFlags stageFlags = 0;
            if (entry.visibility == GpuShaderStage::Vertex || entry.visibility == GpuShaderStage::Both) stageFlags |= VK_SHADER_STAGE_VERTEX_BIT;
            if (entry.visibility == GpuShaderStage::Fragment || entry.visibility == GpuShaderStage::Both) stageFlags |= VK_SHADER_STAGE_FRAGMENT_BIT;
            if (stageFlags == 0) stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
            bindings[j] = { entry.binding, vkType, 1, stageFlags, nullptr };
        }
        VkDescriptorSetLayoutCreateInfo dsInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        dsInfo.bindingCount = bgLayout.entryCount;
        dsInfo.pBindings = bindings.data();
        VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
        vkCreateDescriptorSetLayout(mVkDevice, &dsInfo, nullptr, &dsl);
        dslayouts.push_back(dsl);
    }
    rp->descSetLayout = dslayouts.empty() ? VK_NULL_HANDLE : dslayouts[0];

    VkPipelineLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    layoutInfo.setLayoutCount = static_cast<uint32_t>(dslayouts.size());
    layoutInfo.pSetLayouts = dslayouts.data();
    vkCreatePipelineLayout(mVkDevice, &layoutInfo, nullptr, &rp->layout);

    VkGraphicsPipelineCreateInfo pipelineInfo{ VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    pipelineInfo.pNext = &renderingInfo;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewport;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &ms;
    pipelineInfo.pColorBlendState = &blend;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = rp->layout;
    vkCreateGraphicsPipelines(mVkDevice, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &rp->pipeline);

    return rp;
}

GpuComputePipeline* VulkanDevice::createComputePipeline(const GpuComputePipelineDesc& desc)
{
    // TODO: 骨架阶段不需要 Compute Pipeline
    return nullptr;
}

void VulkanDevice::destroyPipeline(GpuRenderPipeline* pipeline)
{
    auto* rp = static_cast<VkRenderPipeline*>(pipeline);
    if (rp->pipeline) vkDestroyPipeline(mVkDevice, rp->pipeline, nullptr);
    if (rp->layout) vkDestroyPipelineLayout(mVkDevice, rp->layout, nullptr);
    if (rp->descSetLayout) vkDestroyDescriptorSetLayout(mVkDevice, rp->descSetLayout, nullptr);
    delete rp;
}

void VulkanDevice::destroyPipeline(GpuComputePipeline* pipeline)
{
    auto* cp = static_cast<VkComputePipeline*>(pipeline);
    if (cp) {
        if (cp->pipeline) vkDestroyPipeline(mVkDevice, cp->pipeline, nullptr);
        if (cp->layout)   vkDestroyPipelineLayout(mVkDevice, cp->layout, nullptr);
        if (cp->descSetLayout) vkDestroyDescriptorSetLayout(mVkDevice, cp->descSetLayout, nullptr);
        delete cp;
    }
}

// ============================================================================
//  BindGroup
// ============================================================================

GpuBindGroup* VulkanDevice::createBindGroup(const GpuBindGroupDesc& desc)
{
    auto* bg = new VkBindGroup();
    uint32_t hash = hashEntries(desc.entries, desc.entryCount);

    auto it = mLayoutCache.find(hash);
    if (it != mLayoutCache.end()) {
        bg->layout = it->second;
    } else {
        VkDescriptorSetLayoutCreateInfo layoutInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        layoutInfo.bindingCount = desc.entryCount;
        VkDescriptorSetLayoutBinding bindings[4]{};
        for (uint32_t i = 0; i < desc.entryCount; i++) {
            bindings[i].binding = desc.entries[i].binding;
            VkDescriptorType dt = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            switch (desc.entries[i].type) {
                case GpuBindingType::UniformBuffer:  dt = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; break;
                case GpuBindingType::StorageBuffer:  dt = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; break;
                case GpuBindingType::SampledTexture: dt = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; break;
                case GpuBindingType::StorageTexture: dt = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; break;
                case GpuBindingType::Sampler:        dt = VK_DESCRIPTOR_TYPE_SAMPLER; break;
            }
            bindings[i].descriptorType = dt;
            bindings[i].descriptorCount = 1;
            // Must match pipeline layout stageFlags exactly for Vulkan compatibility.
            // Pipeline layouts use Fragment-only for uniform buffers.
            bindings[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        }
        layoutInfo.pBindings = bindings;
        vkCreateDescriptorSetLayout(mVkDevice, &layoutInfo, nullptr, &bg->layout);
        mLayoutCache[hash] = bg->layout;
    }

    // Allocate descriptor set
    VkDescriptorSetAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    allocInfo.descriptorPool = mDescPool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts = &bg->layout;
    VkResult allocResult = vkAllocateDescriptorSets(mVkDevice, &allocInfo, &bg->descriptorSet);
    if (allocResult != VK_SUCCESS) {
        fprintf(stderr, "[VK] vkAllocateDescriptorSets failed: %d (pool maxSets=%u)\n",
                allocResult, 4096U);
    }

    // Write bindings
    VkWriteDescriptorSet writes[4]{};
    VkDescriptorBufferInfo bufInfos[4]{};
    VkDescriptorImageInfo imageInfos[4]{};
    uint32_t writeCount = 0;
    for (uint32_t i = 0; i < desc.entryCount; i++) {
        auto& entry = desc.entries[i];
        writes[writeCount].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[writeCount].dstSet = bg->descriptorSet;
        writes[writeCount].dstBinding = entry.binding;
        writes[writeCount].descriptorCount = 1;
        switch (entry.type) {
            case GpuBindingType::UniformBuffer:
            case GpuBindingType::StorageBuffer: {
                auto* buf = static_cast<VkBuffer*>(entry.buffer);
                bufInfos[writeCount] = { buf->buffer, entry.bufferOffset, entry.bufferSize ? entry.bufferSize : buf->size };
                writes[writeCount].pBufferInfo = &bufInfos[writeCount];
                writes[writeCount].descriptorType = (entry.type == GpuBindingType::UniformBuffer) ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
                break;
            }
            case GpuBindingType::SampledTexture: {
                auto* tex = static_cast<VkTexture*>(entry.texture);
                auto* smp = static_cast<VkSampler*>(desc.entries[i+1].sampler);
                imageInfos[writeCount] = { smp->sampler, tex->imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
                writes[writeCount].pImageInfo = &imageInfos[writeCount];
                writes[writeCount].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
                break;
            }
            case GpuBindingType::StorageTexture: {
                auto* tex = static_cast<VkTexture*>(entry.texture);
                imageInfos[writeCount] = { VK_NULL_HANDLE, tex->imageView, VK_IMAGE_LAYOUT_GENERAL };
                writes[writeCount].pImageInfo = &imageInfos[writeCount];
                writes[writeCount].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
                break;
            }
            default: break;
        }
        writeCount++;
    }
    vkUpdateDescriptorSets(mVkDevice, writeCount, writes, 0, nullptr);

    return bg;
}

void VulkanDevice::destroyBindGroup(GpuBindGroup* bindGroup)
{
    auto* bg = static_cast<VkBindGroup*>(bindGroup);
    if (bg->descriptorSet != VK_NULL_HANDLE) {
        vkFreeDescriptorSets(mVkDevice, mDescPool, 1, &bg->descriptorSet);
    }
    // Layout is cached, don't destroy
    delete bg;
}

// ============================================================================
//  RenderPass
// ============================================================================

GpuRenderPass* VulkanDevice::beginRenderPass(const GpuRenderPassDesc& desc)
{
    ensureCmdRecording();
    auto* rp = new VkRenderPass();
    rp->cmdBuf = mCurrentCmdBuf;
    rp->device = this;

    // Dynamic rendering (VK_KHR_dynamic_rendering) — use KHR suffix for Vulkan 1.1 compat
    VkRenderingInfoKHR renderingInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO_KHR };
    renderingInfo.pNext = nullptr;
    renderingInfo.flags = 0;
    renderingInfo.layerCount = 1;
    renderingInfo.viewMask = 0;
    renderingInfo.colorAttachmentCount = 0;
    renderingInfo.pColorAttachments = nullptr;
    renderingInfo.pDepthAttachment = nullptr;
    renderingInfo.pStencilAttachment = nullptr;

    VkRenderingAttachmentInfoKHR colorAttach{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR };
    colorAttach.pNext = nullptr;
    colorAttach.resolveMode = VK_RESOLVE_MODE_NONE;
    colorAttach.resolveImageView = VK_NULL_HANDLE;
    colorAttach.resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (desc.colorAttachmentCount > 0 && desc.colorAttachments[0].texture) {
        auto* tex = static_cast<VkTexture*>(desc.colorAttachments[0].texture);
        colorAttach.imageView = tex->imageView;
        colorAttach.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorAttach.loadOp = desc.colorAttachments[0].load ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttach.storeOp = desc.colorAttachments[0].store ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE;
        colorAttach.clearValue.color = { desc.colorAttachments[0].clearColor[0], desc.colorAttachments[0].clearColor[1], desc.colorAttachments[0].clearColor[2], desc.colorAttachments[0].clearColor[3] };
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttach;
        uint32_t rw = tex->width > 0 ? tex->width : 800;
        uint32_t rh = tex->height > 0 ? tex->height : 600;
        renderingInfo.renderArea = { { 0, 0 }, { rw, rh } };
    } else {
        renderingInfo.renderArea = { { 0, 0 }, { 0, 0 } };
    }

    // Use cached function pointer (no per-frame vkGetDeviceProcAddr)
    if (!mFnBeginRendering) {
        delete rp;
        return nullptr;
    }
    mFnBeginRendering(mCurrentCmdBuf, &renderingInfo);
    return rp;
}

void VulkanDevice::endRenderPass(GpuRenderPass* renderPass)
{
    auto* rp = static_cast<VkRenderPass*>(renderPass);
    if (mFnEndRendering) {
        mFnEndRendering(rp->cmdBuf);
    }
    delete rp;
}

// ============================================================================
//  VkRenderPass — 9 个绘制方法实现
// ============================================================================

void VkRenderPass::setViewport(float x, float y, float width, float height)
{
    VkViewport vp{ x, y, width, height, 0.0f, 1.0f };
    vkCmdSetViewport(cmdBuf, 0, 1, &vp);
}

void VkRenderPass::setScissor(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
    VkRect2D scissor{ { static_cast<int32_t>(x), static_cast<int32_t>(y) }, { width, height } };
    vkCmdSetScissor(cmdBuf, 0, 1, &scissor);
}

void VkRenderPass::setRenderPipeline(GpuRenderPipeline* pipeline)
{
    auto* rp = static_cast<VkRenderPipeline*>(pipeline);
    currentLayout = rp->layout;
    vkCmdBindPipeline(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS, rp->pipeline);
}

void VkRenderPass::setBindGroup(uint32_t index, GpuBindGroup* bindGroup)
{
    auto* bg = static_cast<VkBindGroup*>(bindGroup);
    vkCmdBindDescriptorSets(cmdBuf, VK_PIPELINE_BIND_POINT_GRAPHICS,
        currentLayout, index, 1, &bg->descriptorSet, 0, nullptr);
}

void VkRenderPass::setVertexBuffer(uint32_t slot, GpuBuffer* buffer, uint64_t offset)
{
    auto* buf = static_cast<VkBuffer*>(buffer);
    VkDeviceSize off = offset;
    vkCmdBindVertexBuffers(cmdBuf, slot, 1, &buf->buffer, &off);
}

void VkRenderPass::setIndexBuffer(GpuBuffer* buffer, GpuIndexFormat format, uint64_t offset)
{
    auto* buf = static_cast<VkBuffer*>(buffer);
    VkIndexType idxType = (format == GpuIndexFormat::Uint32) ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16;
    vkCmdBindIndexBuffer(cmdBuf, buf->buffer, offset, idxType);
}

void VkRenderPass::setStencilReference(uint32_t reference)
{
    vkCmdSetStencilReference(cmdBuf, VK_STENCIL_FACE_FRONT_AND_BACK, reference);
}

void VkRenderPass::draw(uint32_t vertexCount, uint32_t instanceCount,
                         uint32_t firstVertex, uint32_t firstInstance)
{
    vkCmdDraw(cmdBuf, vertexCount, instanceCount, firstVertex, firstInstance);
}

void VkRenderPass::drawIndexed(uint32_t indexCount, uint32_t instanceCount,
                                uint32_t firstIndex, int32_t baseVertex,
                                uint32_t firstInstance)
{
    vkCmdDrawIndexed(cmdBuf, indexCount, instanceCount, firstIndex, baseVertex, firstInstance);
}

// ============================================================================
//  VkComputePass — 3 个方法实现
// ============================================================================

void VkComputePass::setComputePipeline(GpuComputePipeline* pipeline)
{
    auto* cp = static_cast<VkComputePipeline*>(pipeline);
    currentLayout = cp->layout;
    vkCmdBindPipeline(cmdBuf, VK_PIPELINE_BIND_POINT_COMPUTE, cp->pipeline);
}

void VkComputePass::setBindGroup(uint32_t index, GpuBindGroup* bindGroup)
{
    auto* bg = static_cast<VkBindGroup*>(bindGroup);
    vkCmdBindDescriptorSets(cmdBuf, VK_PIPELINE_BIND_POINT_COMPUTE,
        currentLayout, index, 1, &bg->descriptorSet, 0, nullptr);
}

void VkComputePass::dispatch(uint32_t groupCountX, uint32_t groupCountY, uint32_t groupCountZ)
{
    vkCmdDispatch(cmdBuf, groupCountX, groupCountY, groupCountZ);
}

// ============================================================================
//  ComputePass (Device-level)
// ============================================================================

GpuComputePass* VulkanDevice::beginComputePass()
{
    ensureCmdRecording();
    auto* cp = new VkComputePass();
    cp->cmdBuf = mCurrentCmdBuf;
    cp->device = this;
    return cp;
}

void VulkanDevice::endComputePass(GpuComputePass* computePass)
{
    delete computePass;
}

// ============================================================================
//  Sync
// ============================================================================

void VulkanDevice::submit()
{
    if (!mCmdRecording) return;
    vkEndCommandBuffer(mCurrentCmdBuf);
    VkSubmitInfo submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &mCurrentCmdBuf;
    vkResetFences(mVkDevice, 1, &mSubmitFence);
    vkQueueSubmit(mGraphicsQueue, 1, &submitInfo, mSubmitFence);
    mCmdRecording = false;
    mSubmitted = true;
}

bool VulkanDevice::waitIdle()
{
    if (mSubmitted) {
        vkWaitForFences(mVkDevice, 1, &mSubmitFence, VK_TRUE, UINT64_MAX);
        vkResetCommandPool(mVkDevice, mCmdPool, 0);
        mSubmitted = false;
    }
    return true;
}

void VulkanDevice::waitSubmit()
{
    if (mSubmitted) {
        vkWaitForFences(mVkDevice, 1, &mSubmitFence, VK_TRUE, UINT64_MAX);
        // Reset only the single CB instead of the whole pool
        vkResetCommandBuffer(mCurrentCmdBuf, 0);
        VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(mCurrentCmdBuf, &beginInfo);
        mCmdRecording = true;
        mSubmitted = false;
    }
}

// ============================================================================
//  工厂方法
// ============================================================================

VulkanDevice* VulkanDevice::create(bool enableValidation)
{
    printf("[VkDevice] create() begin\n"); fflush(stdout);
    // Debug callback - capture ALL severity levels for diagnosis
    static auto debugCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                    VkDebugUtilsMessageTypeFlagsEXT type,
                                    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
                                    void* pUserData) -> VkBool32 {
        const char* sev = (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) ? "ERROR" :
                          (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) ? "WARN" :
                          (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) ? "INFO" : "VERBOSE";
        const char* typ = (type & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT) ? "VALIDATION" :
                          (type & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT) ? "PERF" : "GENERAL";
        printf("[VK-%s|%s] %s\n", sev, typ, pCallbackData->pMessage);
        fflush(stdout);
        return VK_FALSE;
    };

    // Create instance
    VkApplicationInfo appInfo{ VK_STRUCTURE_TYPE_APPLICATION_INFO };
    appInfo.apiVersion = VK_API_VERSION_1_1;

    VkInstanceCreateInfo instanceInfo{ VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    instanceInfo.pApplicationInfo = &appInfo;

    const char* validationLayers[] = { "VK_LAYER_KHRONOS_validation" };
    bool hasValidation = false;

    if (enableValidation) {
        printf("[VkDevice] checking validation layers...\n"); fflush(stdout);
        // Check if validation layer is available
        uint32_t layerCount = 0;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        printf("[VkDevice] layerCount = %u\n", layerCount); fflush(stdout);
        std::vector<VkLayerProperties> availableLayers(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());
        for (const auto& layer : availableLayers) {
            if (strcmp(layer.layerName, "VK_LAYER_KHRONOS_validation") == 0) {
                hasValidation = true;
                break;
            }
        }
        if (hasValidation) {
            instanceInfo.enabledLayerCount = 1;
            instanceInfo.ppEnabledLayerNames = validationLayers;
            //printf("[VkDevice] Validation layer enabled\n");
        } else {
            //printf("[VkDevice] Validation layer not found, continuing without it\n");
        }
    }

    // Surface + Win32 surface extensions + debug utils extension
    std::vector<const char*> extensions = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        "VK_KHR_win32_surface"
    };
    if (hasValidation) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    instanceInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    instanceInfo.ppEnabledExtensionNames = extensions.data();
    printf("[VkDevice] extensions setup done, %zu extensions\n", extensions.size()); fflush(stdout);

    VkInstance instance;
    printf("[VkDevice] calling vkCreateInstance...\n"); fflush(stdout);
    VkResult res = vkCreateInstance(&instanceInfo, nullptr, &instance);
    printf("[VkDevice] vkCreateInstance result: %d\n", res); fflush(stdout);
    if (res != VK_SUCCESS) {
        printf("[VkDevice] vkCreateInstance failed: %d\n", res);
        return nullptr;
    }

    // Create debug messenger — capture ALL severity for diagnosis
    VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
    if (hasValidation) {
        VkDebugUtilsMessengerCreateInfoEXT debugInfo{ VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
        debugInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                                     VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |
                                     VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                     VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        debugInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                                 VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                 VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        debugInfo.pfnUserCallback = debugCallback;
        auto fn = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
        if (fn) {
            fn(instance, &debugInfo, nullptr, &debugMessenger);
        }
    }

    // Pick first physical device
    printf("[VkDevice] enumerating physical devices...\n"); fflush(stdout);
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    printf("[VkDevice] found %u physical devices\n", deviceCount); fflush(stdout);
    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

    if (deviceCount == 0) {
        vkDestroyInstance(instance, nullptr);
        return nullptr;
    }
    VkPhysicalDevice physicalDevice = devices[0];

    // Find graphics queue family
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
    std::vector<VkQueueFamilyProperties> qfProps(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, qfProps.data());

    uint32_t qfIndex = 0;
    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        if (qfProps[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { qfIndex = i; break; }
    }

    // Check which device extensions are supported
    uint32_t extCount = 0;
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extCount, nullptr);
    std::vector<VkExtensionProperties> availableExts(extCount);
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extCount, availableExts.data());
    
    auto hasExt = [&](const char* name) -> bool {
        for (auto& e : availableExts) {
            if (strcmp(e.extensionName, name) == 0) return true;
        }
        return false;
    };
    
    printf("[VkDevice] GPU supports %u extensions, dynamic_rendering: %s, swapchain: %s\n",
           extCount,
           hasExt(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME) ? "YES" : "NO",
           hasExt(VK_KHR_SWAPCHAIN_EXTENSION_NAME) ? "YES" : "NO");
    fflush(stdout);

    // Create device
    float queuePriority = 1.0f;
    VkDeviceQueueCreateInfo queueInfo{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
    queueInfo.queueFamilyIndex = qfIndex;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &queuePriority;

    // Build extension list from supported extensions
    std::vector<const char*> deviceExtensions;
    if (hasExt(VK_KHR_SWAPCHAIN_EXTENSION_NAME))
        deviceExtensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    bool hasDynamicRendering = hasExt(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME);
    if (hasDynamicRendering) {
        // VK_KHR_dynamic_rendering requires VK_KHR_depth_stencil_resolve and VK_KHR_create_renderpass2
        if (hasExt(VK_KHR_DEPTH_STENCIL_RESOLVE_EXTENSION_NAME))
            deviceExtensions.push_back(VK_KHR_DEPTH_STENCIL_RESOLVE_EXTENSION_NAME);
        if (hasExt(VK_KHR_CREATE_RENDERPASS_2_EXTENSION_NAME))
            deviceExtensions.push_back(VK_KHR_CREATE_RENDERPASS_2_EXTENSION_NAME);
        deviceExtensions.push_back(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME);
    }

    VkDeviceCreateInfo deviceInfo{ VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;
    deviceInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    deviceInfo.ppEnabledExtensionNames = deviceExtensions.data();

    VkPhysicalDeviceDynamicRenderingFeaturesKHR dynRender{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR };
    dynRender.dynamicRendering = VK_TRUE;
    if (hasDynamicRendering) {
        deviceInfo.pNext = &dynRender;
    }

    VkDevice device;
    printf("[VkDevice] calling vkCreateDevice...\n"); fflush(stdout);
    res = vkCreateDevice(physicalDevice, &deviceInfo, nullptr, &device);
    printf("[VkDevice] vkCreateDevice result: %d\n", res); fflush(stdout);
    if (res != VK_SUCCESS) {
        printf("[VkDevice] vkCreateDevice failed: %d\n", res);
        fflush(stdout);
        // Fallback: try without dynamic rendering feature (but keep extension)
        if (hasDynamicRendering) {
            deviceInfo.pNext = nullptr;
            res = vkCreateDevice(physicalDevice, &deviceInfo, nullptr, &device);
            printf("[VkDevice] vkCreateDevice fallback (no dynRender feature): %d\n", res);
            fflush(stdout);
        }
    }
    if (res != VK_SUCCESS) {
        printf("[VkDevice] vkCreateDevice ultimately failed: %d\n", res);
        fflush(stdout);
        if (debugMessenger) {
            auto fn = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
            if (fn) fn(instance, debugMessenger, nullptr);
        }
        vkDestroyInstance(instance, nullptr);
        return nullptr;
    }
    printf("[VkDevice] vkCreateDevice SUCCESS, dynamicRendering=%s\n", hasDynamicRendering ? "YES" : "NO");
    fflush(stdout);

    VkQueue queue;
    vkGetDeviceQueue(device, qfIndex, 0, &queue);

    auto* dev = new VulkanDevice(instance, physicalDevice, device, queue, qfIndex);
    dev->mDebugMessenger = debugMessenger;

    // Cache dynamic rendering function pointers (avoid per-frame vkGetDeviceProcAddr)
    dev->mFnBeginRendering = (PFN_vkCmdBeginRenderingKHR)vkGetDeviceProcAddr(device, "vkCmdBeginRenderingKHR");
    dev->mFnEndRendering   = (PFN_vkCmdEndRenderingKHR)vkGetDeviceProcAddr(device, "vkCmdEndRenderingKHR");

    return dev;
}

} // namespace tvg
