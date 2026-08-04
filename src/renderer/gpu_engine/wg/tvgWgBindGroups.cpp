/*
 * Copyright (c) 2023 - 2026 ThorVG project. All rights reserved.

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

#include "tvgWgBindGroups.h"

namespace tvg {

GpuBindGroup* WgBindGroupLayouts::createBindGroupTexSampled(GpuDevice* device, GpuSampler* sampler, GpuTexture* texture)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::Sampler, .sampler = sampler },
        { .binding = 1, .type = GpuBindingType::SampledTexture, .texture = texture }
    };
    const GpuBindGroupDesc desc { .entryCount = 2, .entries = entries };
    return device->createBindGroup(desc);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupTexSampledBuff1Un(GpuDevice* device, GpuSampler* sampler, GpuTexture* texture, GpuBuffer* buff)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::Sampler, .sampler = sampler },
        { .binding = 1, .type = GpuBindingType::SampledTexture, .texture = texture },
        { .binding = 2, .type = GpuBindingType::UniformBuffer, .buffer = buff, .bufferOffset = 0, .bufferSize = static_cast<DawnBuffer*>(buff)->size }
    };
    const GpuBindGroupDesc desc { .entryCount = 3, .entries = entries };
    return device->createBindGroup(desc);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupTexSampledBuff2Un(GpuDevice* device, GpuSampler* sampler, GpuTexture* texture, GpuBuffer* buff0, GpuBuffer* buff1)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::Sampler, .sampler = sampler },
        { .binding = 1, .type = GpuBindingType::SampledTexture, .texture = texture },
        { .binding = 2, .type = GpuBindingType::UniformBuffer, .buffer = buff0, .bufferOffset = 0, .bufferSize = static_cast<DawnBuffer*>(buff0)->size },
        { .binding = 3, .type = GpuBindingType::UniformBuffer, .buffer = buff1, .bufferOffset = 0, .bufferSize = static_cast<DawnBuffer*>(buff1)->size }
    };
    const GpuBindGroupDesc desc { .entryCount = 4, .entries = entries };
    return device->createBindGroup(desc);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupStrorage1WO(GpuDevice* device, GpuTexture* texture)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::StorageTexture, .texture = texture }
    };
    const GpuBindGroupDesc desc { .entryCount = 1, .entries = entries };
    return device->createBindGroup(desc);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupStrorage1RO(GpuDevice* device, GpuTexture* texture)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::SampledTexture, .texture = texture }
    };
    const GpuBindGroupDesc desc { .entryCount = 1, .entries = entries };
    return device->createBindGroup(desc);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupStrorage2RO(GpuDevice* device, GpuTexture* texture0, GpuTexture* texture1)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::SampledTexture, .texture = texture0 },
        { .binding = 1, .type = GpuBindingType::SampledTexture, .texture = texture1 }
    };
    const GpuBindGroupDesc desc { .entryCount = 2, .entries = entries };
    return device->createBindGroup(desc);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupStrorage3RO(GpuDevice* device, GpuTexture* texture0, GpuTexture* texture1, GpuTexture* texture2)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::SampledTexture, .texture = texture0 },
        { .binding = 1, .type = GpuBindingType::SampledTexture, .texture = texture1 },
        { .binding = 2, .type = GpuBindingType::SampledTexture, .texture = texture2 }
    };
    const GpuBindGroupDesc desc { .entryCount = 3, .entries = entries };
    return device->createBindGroup(desc);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupBuffer1Un(GpuDevice* device, GpuBuffer* buff)
{
    return createBindGroupBuffer1Un(device, buff, 0, static_cast<DawnBuffer*>(buff)->size);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupBuffer1Un(GpuDevice* device, GpuBuffer* buff, uint64_t offset, uint64_t size)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::UniformBuffer, .buffer = buff, .bufferOffset = offset, .bufferSize = size }
    };
    const GpuBindGroupDesc desc { .entryCount = 1, .entries = entries };
    return device->createBindGroup(desc);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupBuffer2Un(GpuDevice* device, GpuBuffer* buff0, GpuBuffer* buff1)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::UniformBuffer, .buffer = buff0, .bufferOffset = 0, .bufferSize = static_cast<DawnBuffer*>(buff0)->size },
        { .binding = 1, .type = GpuBindingType::UniformBuffer, .buffer = buff1, .bufferOffset = 0, .bufferSize = static_cast<DawnBuffer*>(buff1)->size }
    };
    const GpuBindGroupDesc desc { .entryCount = 2, .entries = entries };
    return device->createBindGroup(desc);
}


GpuBindGroup* WgBindGroupLayouts::createBindGroupBuffer3Un(GpuDevice* device, GpuBuffer* buff0, GpuBuffer* buff1, GpuBuffer* buff2)
{
    const GpuBindGroupEntry entries[] = {
        { .binding = 0, .type = GpuBindingType::UniformBuffer, .buffer = buff0, .bufferOffset = 0, .bufferSize = static_cast<DawnBuffer*>(buff0)->size },
        { .binding = 1, .type = GpuBindingType::UniformBuffer, .buffer = buff1, .bufferOffset = 0, .bufferSize = static_cast<DawnBuffer*>(buff1)->size },
        { .binding = 2, .type = GpuBindingType::UniformBuffer, .buffer = buff2, .bufferOffset = 0, .bufferSize = static_cast<DawnBuffer*>(buff2)->size }
    };
    const GpuBindGroupDesc desc { .entryCount = 3, .entries = entries };
    return device->createBindGroup(desc);
}


void WgBindGroupLayouts::releaseBindGroup(GpuDevice* device, GpuBindGroup*& bindGroup)
{
    if (bindGroup) {
        device->destroyBindGroup(bindGroup);
        bindGroup = nullptr;
    }
}


void WgBindGroupLayouts::initialize(GpuDevice* device)
{
    // BindGroup layouts are now managed internally by DawnDevice.
    // No explicit layout creation needed here.
}


void WgBindGroupLayouts::release(GpuDevice* device)
{
    // BindGroup layouts are managed by DawnDevice and released when the device is destroyed.
}

} // namespace tvg
