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

#ifndef _TVG_WG_BIND_GROUPS_H_
#define _TVG_WG_BIND_GROUPS_H_

#include "../dawn/tvgDawnDevice.h"

namespace tvg {

struct WgBindGroupLayouts
{
    GpuBindGroup* createBindGroupTexSampled(GpuDevice* device, GpuSampler* sampler, GpuTexture* texture);
    GpuBindGroup* createBindGroupTexSampledBuff1Un(GpuDevice* device, GpuSampler* sampler, GpuTexture* texture, GpuBuffer* buff);
    GpuBindGroup* createBindGroupTexSampledBuff2Un(GpuDevice* device, GpuSampler* sampler, GpuTexture* texture, GpuBuffer* buff0, GpuBuffer* buff1);
    GpuBindGroup* createBindGroupStrorage1WO(GpuDevice* device, GpuTexture* texture);
    // for read-only access in compute shaders, use texture_2d<f32> instead of texture_storage_2d<rgba8unorm, read>
    GpuBindGroup* createBindGroupStrorage1RO(GpuDevice* device, GpuTexture* texture);
    GpuBindGroup* createBindGroupStrorage2RO(GpuDevice* device, GpuTexture* texture0, GpuTexture* texture1);
    GpuBindGroup* createBindGroupStrorage3RO(GpuDevice* device, GpuTexture* texture0, GpuTexture* texture1, GpuTexture* texture2);
    GpuBindGroup* createBindGroupBuffer1Un(GpuDevice* device, GpuBuffer* buff);
    GpuBindGroup* createBindGroupBuffer1Un(GpuDevice* device, GpuBuffer* buff, uint64_t offset, uint64_t size);
    GpuBindGroup* createBindGroupBuffer2Un(GpuDevice* device, GpuBuffer* buff0, GpuBuffer* buff1);
    GpuBindGroup* createBindGroupBuffer3Un(GpuDevice* device, GpuBuffer* buff0, GpuBuffer* buff1, GpuBuffer* buff2);

    void releaseBindGroup(GpuDevice* device, GpuBindGroup*& bindGroup);

    void initialize(GpuDevice* device);
    void release(GpuDevice* device);
};

} // namespace tvg

#endif // _TVG_WG_BIND_GROUPS_H_
