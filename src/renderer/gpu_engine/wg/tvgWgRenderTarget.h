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

#ifndef _TVG_WG_RENDER_TARGET_H_
#define _TVG_WG_RENDER_TARGET_H_

#include "tvgWgPipelines.h"
#include "tvgRender.h"
#include "../dawn/tvgDawnDevice.h"

struct WgRenderTarget {
    tvg::GpuTexture* texture{};
    tvg::GpuTexture* textureMS{};
    tvg::GpuTexture* texView{};
    tvg::GpuTexture* texViewMS{};
    tvg::GpuBindGroup* bindGroupRead{};
    tvg::GpuBindGroup* bindGroupWrite{};
    tvg::GpuBindGroup* bindGroupTexture{};
    uint32_t width{};
    uint32_t height{};

    void initialize(tvg::GpuDevice* device, uint32_t width, uint32_t height);
    void release(tvg::GpuDevice* device);
};


class WgRenderTargetPool {
private:
    Array<WgRenderTarget*> list;
    Array<WgRenderTarget*> pool;
    uint32_t width{};
    uint32_t height{};
public:
    WgRenderTarget* allocate(tvg::GpuDevice* device);
    void free(tvg::GpuDevice* device, WgRenderTarget* renderTarget);

    void initialize(tvg::GpuDevice* device, uint32_t width, uint32_t height);
    void release(tvg::GpuDevice* device);
};
#endif // _TVG_WG_RENDER_TARGET_H_
