# 抽象层接口范围与边界

标签: `wayfinder:grilling` `status:resolved`

父级: [GPU 抽象层与 Vulkan 后端架构设计](map-gpu-abstraction-layer.md)

## Question

逐项确定 `tvgGpuDevice` 抽象层应暴露哪些概念，每个概念的"露多少"——哪些是公共接口，哪些留给后端私有实现。

## Resolution

### 1. Device/Context 两层架构

**决定**: `GpuContext` + `GpuDevice` 两层（Dawn 的 Instance→Adapter→Device 三层对 ThorVG 过重）。

- **GpuContext**: 合并 Instance + Adapter。后端类型发现（Dawn/Vulkan）、物理设备枚举、limits 查询、创建 Device。
- **GpuDevice**: 纯虚基类。资源工厂 + 命令执行。`DawnDevice` 和 `VulkanDevice` 分别实现。

### 2. Buffer 抽象

**决定**: 暴露 `map()/unmap()`，Staging/Uniform 通过 map 写入，Vertex/Index/Storage 通过 `writeBuffer()` 走一次性上传（内部 RingBuffer staging）。

Buffer 类型: Vertex, Index, Uniform, Storage, Staging（通过 usage flags 区分）。

### 3. Texture / Sampler

**决定**:
- Texture: 简化为 `GpuTexture2D`（单层、单 mip-level），格式 RGBA8 + depth-stencil。
- Sampler: **独立对象**，Device 级 `GetOrCreate` 去重缓存。ThorVG 只有有限几种采样模式（Nearest/Linear × Clamp/Repeat/Mirror）。

### 4. Pipeline 抽象

**决定**:
- RenderPipeline 与 ComputePipeline **分开**。
- ShaderModule **独立对象**（`createShaderModule`），支持跨 Pipeline 复用。
- PipelineLayout **不显式暴露**，由 Shader 反射 + BindGroup 条目自动推导。

### 5. BindGroup 抽象

**决定**: BindGroupLayout **不显式暴露**。`createBindGroup(entries[], count)` 直接创建，Device 内部按 hash 缓存 Layout。

ThorVG 的 10 种固定布局由 `WgBindGroups` 工厂方法迁移为设备内部的预缓存 Layout。

### 6. RenderPass / CommandEncoder

**决定**: 暴露 **RenderPass 级别**接口。

```
GpuRenderPass* beginRenderPass(attachment);
  setPipeline() / setBindGroup() / setVertexBuffer() / setIndexBuffer()
  draw() / drawIndexed() / dispatch()
endRenderPass();
```

不暴露底层 CommandEncoder，Dawn/Vulkan 的 CommandBuffer 录制在 Device 内部完成。

### 7. 同步原语

**决定**: **仅帧同步**。`device->submit(cmdBuf)` + `device->waitIdle()`。

不暴露 Fence/Semaphore/Barrier。ThorVG 的保留模式渲染（每帧完整重绘）不需要细粒度同步。

### 8. SwapChain / Surface

**决定**: **不暴露**在抽象层。Surface 由宿主应用创建（与当前架构一致），每个后端的 `surfaceConfigure()` 在 `RenderMethod` 层面实现，不经由 `GpuDevice`。

### 设计总结

```
GpuContext（后端类型 + 设备选择 + 创建 Device）
  └─ GpuDevice（纯虚基类）
       ├─ createBuffer / writeBuffer / map / unmap
       ├─ createTexture2D / writeTexture
       ├─ createSampler（内置 GetOrCreate 去重）
       ├─ createShaderModule
       ├─ createRenderPipeline / createComputePipeline（Layout 隐式推导）
       ├─ createBindGroup（Layout 隐式，Device 内部缓存）
       ├─ beginRenderPass / endRenderPass → GpuRenderPass
       │    ├─ setPipeline / setBindGroup / setVertexBuffer / setIndexBuffer
       │    ├─ draw / drawIndexed / dispatch
       │    └─ endRenderPass
       ├─ submit / waitIdle
       └─ 销毁方法（release* 系列）
```

暴露给后端实现的纯虚方法: ~18 个（`createBufferImpl`, `createTextureImpl`, `createSamplerImpl`, `createShaderModuleImpl`, `createRenderPipelineImpl`, `createComputePipelineImpl`, `createBindGroupImpl`, `beginRenderPassImpl`, `submitImpl`, `waitIdleImpl` 等）。
