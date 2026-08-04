/*
 * Copyright (c) 2026 the ThorVG project. All rights reserved.
 */

#ifndef _TVG_DAWN_CONTEXT_H_
#define _TVG_DAWN_CONTEXT_H_

#include "tvgGpuDevice.h"

namespace tvg {

struct WgCanvasContext {
    void*   instance;
    void*   adapter;
    void*   device;
};

struct DawnContext : GpuContext {
private:
    GpuBackend  mBackend{};

public:
    DawnContext(GpuBackend b) : mBackend(b) {}
    ~DawnContext() override;

    GpuDevice* createDevice(const char* gpuName = nullptr) override;

    // 从外部已创建的 WGPU handles 初始化 (与现有 WgCanvas::Context 对接)
    GpuDevice* createDeviceFromHandles(const WgCanvasContext& ctx);
    void release() override;
};

} // namespace tvg

#endif // _TVG_DAWN_CONTEXT_H_
