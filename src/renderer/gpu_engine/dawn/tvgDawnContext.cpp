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
#include "tvgDawnContext.h"

using namespace tvg;

// ============================================================================
//  DawnContext — 析构
// ============================================================================

DawnContext::~DawnContext()
{
    // Resources owned by DawnDevice instances created through this context.
    // The caller is responsible for destroying returned GpuDevice* objects.
}


// ============================================================================
//  DawnContext — 从外部 WGPU handles 创建设备 (与 WgCanvas::Context 对接)
// ============================================================================

GpuDevice* DawnContext::createDeviceFromHandles(const WgCanvasContext& ctx)
{
    auto instance = static_cast<WGPUInstance>(ctx.instance);
    auto device   = static_cast<WGPUDevice>(ctx.device);

    if (!instance || !device) return nullptr;

    WGPUQueue queue = wgpuDeviceGetQueue(device);
    if (!queue) return nullptr;

    auto* dawnDevice = new DawnDevice(device, queue, instance);
    dawnDevice->initializeSamplers();

    return dawnDevice;
}


// ============================================================================
//  DawnContext — 从头创建 WGPU 设备和实例
// ============================================================================

GpuDevice* DawnContext::createDevice(const char* gpuName)
{
    // Stub: ThorVG uses createDeviceFromHandles for real device creation.
    return nullptr;
}
//  DawnContext — release
// ============================================================================

void DawnContext::release()
{
    // Context does not own individual DawnDevice instances.
    // The caller destroys GpuDevice objects via delete.
}


// ============================================================================
//  GpuContext::create — 静态工厂
// ============================================================================

GpuContext* GpuContext::create(const GpuContextDesc& desc)
{
    if (desc.backend == GpuBackend::Dawn) {
        return new DawnContext(desc.backend);
    }
    return nullptr;
}
