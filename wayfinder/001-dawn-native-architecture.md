# Dawn `dawn_native` 内部架构分析

标签: `wayfinder:research` `status:resolved`

父级: [GPU 抽象层与 Vulkan 后端架构设计](map-gpu-abstraction-layer.md)

## Question

分析 Dawn 的 `dawn_native` 内部 C++ GPU 抽象架构，提炼可复用于 ThorVG `tvgGpuDevice` 的设计模式。

## Resolution

### 1. Device / Adapter / Instance 抽象层次

三层架构：`InstanceBase`(final) → `AdapterBase`(final) → `DeviceBase`(纯虚基类，后端实现)。Instance 负责后端发现与适配器枚举；Adapter 封装物理设备选择与 limits；Device 是所有资源的工厂和命令执行核心。

- 对 ThorVG 的启示：三层对 ThorVG 过重。建议简化为 **Device + Context 两层**：Context 合并 Adapter+Instance 职责（后端发现、设备选择、limits 查询），Device 负责资源工厂和命令执行。
- DeviceBase 的 `GetOrCreate*` 去重缓存体系值得直接复用。

### 2. Buffer / Texture / Sampler 资源管理

- Buffer 使用原子状态机 (Unmapped→Mapped→InUse→Destroyed) + staging buffer 透明支持
- Texture 使用 LRU TextureView 缓存 (容量 4) + subresource 初始化状态追踪
- Sampler 通过 `ContentLessObjectCacheable` 实现去重
- `DynamicUploader` + `RingBufferAllocator` 是 Dawn 最值得借鉴的内部设施：rings buffer 管理 CPU→GPU 上传，按 `ExecutionSerial` 追踪生命周期

### 3. Pipeline / BindGroup / RenderPass / CommandEncoder

- `PipelineBase → ComputePipelineBase / RenderPipelineBase`，去重缓存
- BindGroup 使用 placement new 可变大小内存布局，hot-path 直接指针访问
- **CommandEncoder 是 final 类，不做后端子类化** —— 所有后端共享同一套 Command 录制逻辑，这是 Dawn 架构的关键设计
- RenderPass 管理通过 `EncodingContext` 委托

### 4. Vulkan 后端分界

后端完全封装在 `dawn::native::vulkan` 命名空间。通用层只依赖 `DeviceBase` 和基类指针。每个后端实现约 15 个 `Create*Impl()` / `Import*Impl()` 虚方法 + `CreateCommandBuffer()` + `PhysicalDeviceBase` 的 5 个纯虚方法。

### 5. 值得直接借鉴的非 WebGPU 概念

| 概念 | 可复用程度 | 说明 |
|------|-----------|------|
| RingBufferAllocator | **直接复用** | 纯逻辑类，按 serial 追踪子分配生命周期 |
| DynamicUploader | **直接复用** | CPU→GPU 上传系统，ThorVG 的 `WgStageBuffer` 可基于此重构 |
| PipelineCache | 借鉴 | 持久化编译结果，Vulkan 端尤其关键 |
| ResourceMemoryAllocator | 借鉴 | 按 memory type 分桶的 VkDeviceMemory 子分配 |
| FencedDeleter / SerialQueue | **直接复用** | GPU 资源延迟释放，避免 use-after-free |
| GetOrCreate 去重体系 | **直接复用** | 不可变对象全局去重 |
| ObjectBase 错误处理 | 借鉴 | ErrorTag + 两阶段构造，不抛异常 |

### 对 tvgGpuDevice 设计的核心建议

1. CommandEncoder 不子类化 → 抽象层提供统一的 Command 构建接口
2. 资源创建失败返回 ErrorObject 而非 null
3. 内置 RingBuffer + SerialQueue 基础设施
4. Device 级对象去重缓存（Pipeline、Sampler、BindGroupLayout）
5. 后端物理隔离在独立的命名空间/目录，仅通过 15-20 个纯虚方法暴露
