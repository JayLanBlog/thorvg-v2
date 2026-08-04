# wg_engine 重构策略 —— 逐模块改造方案

标签: `wayfinder:grilling` `status:resolved`

父级: [GPU 抽象层与 Vulkan 后端架构设计](map-gpu-abstraction-layer.md)

阻塞于: [抽象层接口范围与边界](002-abstraction-layer-scope.md), [抽象层接口草稿](005-abstraction-layer-draft.md)

## Resolution

### 1. WgContext → 拆分为 DawnContext + DawnDevice

- **新增** `gpu_engine/gpu/tvgGpuDevice.h` — 抽象层接口
- **新增** `gpu_engine/dawn/tvgDawnDevice.h/.cpp` — `DawnDevice : GpuDevice`，接管 WgContext 中 80% 代码
- **新增** `gpu_engine/dawn/tvgDawnContext.h/.cpp` — `DawnContext : GpuContext`
- **删除** `tvgWgCommon.h/.cpp`

### 2. WgPipelines → 平移

- Shader 创建通过 `GpuDevice::createShaderModule`
- Pipeline 创建通过 `GpuDevice::createRenderPipeline`/`createComputePipeline`
- Pipeline handle 类型从 `WGPURenderPipeline` 改为 `GpuRenderPipeline*`/`GpuComputePipeline*`
- `tvgWgShaderSrc.*` / `tvgWgShaderTypes.*` 保持不变

### 3. WgBindGroups → 重写

- `WgBindGroupLayouts` 删除，Layout 移入 `DawnDevice` 内部 hash 缓存
- 10 个 `createBindGroup*` 工厂方法删除
- 调用方构造 `GpuBindGroupEntry[]` → `device->createBindGroup(desc)`

### 4. WgCompositor → 平移

- 接口签名: `WgContext&` → `GpuDevice*`
- `WGPURenderPassEncoder` → `GpuRenderPass*`
- `WGPUCommandEncoder` → 删除（移入 Device 内部）
- 绘制调度逻辑（requestShape/flush/按 BlendMethod 分发）完全保留

### 5. WgRenderTask → 平移

- 仅签名替换: `run(WgContext&, WgCompositor&, WGPUCommandEncoder)` → `run(GpuDevice*, WgCompositor&)`
- 任务树结构完全保持

### 6. 其余模块

| 文件 | 策略 | 关键改动 |
|------|------|----------|
| tvgWgGeometry.* | **不变** | — |
| tvgWgRenderData.* | 平移 | handle 类型 `WGPUBindGroup`/`WGPUBuffer` → `GpuBindGroup*`/`GpuBuffer*` |
| tvgWgRenderTarget.* | 平移 | handle 类型 `WGPUTexture` → `GpuTexture*` |
| tvgWgTextureMgr.* | 平移 | handle 类型 `WGPUTexture` → `GpuTexture*` |
| tvgWgTessellator.* | 平移 | handle 类型 `WGPUBindGroup`/`WGPUBuffer` → `GpuBindGroup*`/`GpuBuffer*`/`GpuComputePipeline*` |
| tvgWgRenderer.* | 平移 | `WgContext mContext` → `GpuDevice* mDevice`; `surfaceConfigure` 适配; submit/waitIdle 替换 |
| tvgWgShaderSrc.* | **不变** | — |
| tvgWgShaderTypes.* | **不变** | — |

### 改动量总览

| 类型 | 数量 | 说明 |
|------|------|------|
| **新增** | 3 文件 (~1070行) | tvgGpuDevice.h, tvgDawnDevice.h/.cpp, tvgDawnContext.h/.cpp |
| **删除** | 1 文件 (~300行) | tvgWgCommon.h/.cpp |
| **重写** | 1 文件 | tvgWgBindGroups.* (Layout 移入 Device 内部) |
| **平移** | 8 文件 | tvgWgPipelines, Compositor, RenderTask, RenderData, RenderTarget, TextureMgr, Tessellator, Renderer |
| **不变** | 3 文件 | tvgWgGeometry, ShaderSrc, ShaderTypes |

核心复杂度集中: `DawnDevice` 实现 24 个纯虚方法 + `WgCompositor` 的 GpuRenderPass 适配。
