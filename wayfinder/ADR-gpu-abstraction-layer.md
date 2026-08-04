# ADR: ThorVG GPU 抽象层与 Vulkan 后端架构设计

**状态**: 提案（Proposed）
**日期**: 2026-08-01
**决策者**: ThorVG 项目组

---

## 1. 背景与动因

ThorVG 现有三个渲染后端：CPU (SwRenderer)、OpenGL (GlRenderer)、WebGPU (WgRenderer)。WgRenderer 通过 wgpu-native（Dawn 的 C API）使用 WebGPU，依赖 Dawn 底层已有的 Vulkan/Metal/D3D 后端。但 Dawn 的抽象层不归 ThorVG 控制——升级、bug 修复、平台支持策略都受 Dawn 发布节奏制约。同时，Dawn 的 Android Vulkan 支持仍处于 Work in Progress，驱动碎片化导致部分设备不可用。

引入一套 ThorVG 自有的 GPU 抽象层 (`tvgGpuDevice`)，使 WgRenderer 和未来的 VkRenderer 共享同一套接口，带来以下收益：

- **降低对外部抽象的依赖**：ThorVG 控制自己的 GPU 抽象层的演进节奏
- **Vulkan 原生路径**：绕过 Dawn，直接在 Vulkan 1.1+ 上运行，减少抽象开销
- **Android 回退灵活性**：Vulkan 不可用时回退到 Dawn（再回退 GL/CPU）
- **未来扩展性**：为 Metal/DX 后端预留统一接口

参考基准：Dawn 的 `dawn_native` 内部 C++ GPU 抽象架构。

---

## 2. 决策

### 2.1 架构层次

采用 **GpuContext + GpuDevice 两层架构**（简化 Dawn 的 Instance→Adapter→Device 三层）：

- **GpuContext**：后端类型发现（Dawn/Vulkan）、物理设备枚举、创建 Device
- **GpuDevice**：纯虚基类，资源工厂 + 命令执行。`DawnDevice` 和 `VulkanDevice` 平级实现

### 2.2 抽象层接口范围

`tvgGpuDevice` 暴露以下概念（完整接口见 `wayfinder/prototypes/tvgGpuDevice.h`）：

| 概念 | 暴露方式 | 决策 |
|------|---------|------|
| **Buffer** | `createBuffer` / `writeBuffer` / `map` / `unmap` | Staging/Uniform 通过 map 写入，Vertex/Index/Storage 通过 writeBuffer 一次性上传 |
| **Texture** | `GpuTexture2D`（单层、单 mip） | RGBA8/Depth 格式，简化建模 |
| **Sampler** | 独立对象 + Device 级 `GetOrCreate` 去重 | ThorVG 只有 Nearest/Linear × Clamp/Repeat/Mirror 有限模式 |
| **RenderPipeline** | 与 ComputePipeline 分开 | ShaderModule 独立（`createShaderModule`），支持跨 Pipeline 复用 |
| **ComputePipeline** | 独立类型 | — |
| **PipelineLayout** | **不暴露** | 由 Shader 反射 + BindGroup 条目自动推导 |
| **BindGroup** | `createBindGroup(entries[], count)` | Layout 隐式，Device 内部按 hash 缓存 |
| **Command 录制** | RenderPass 级别接口（`beginRenderPass` / `GpuRenderPass`） | 不暴露底层 CommandEncoder |
| **同步** | 仅 `submit()` + `waitIdle()` | 不暴露 Fence/Semaphore/Barrier |
| **Surface/SwapChain** | **不暴露** | 由宿主应用创建，`RenderMethod::surfaceConfigure` 处理 |

### 2.3 wg_engine 重构方案

| 变更类型 | 文件 | 说明 |
|---------|------|------|
| **新增** | `gpu_engine/gpu/tvgGpuDevice.h` | 抽象层接口 (~470行) |
| **新增** | `gpu_engine/dawn/tvgDawnDevice.h/.cpp` | DawnDevice 实现 24 个纯虚方法 (~500行) |
| **新增** | `gpu_engine/dawn/tvgDawnContext.h/.cpp` | Instance/Adapter 创建 (~100行) |
| **删除** | `tvgWgCommon.h/.cpp` | 内容拆分到上述新文件 |
| **重写** | `tvgWgBindGroups.*` | Layout 移入 DawnDevice 内部缓存 |
| **平移** | `tvgWgPipelines.*` / `tvgWgCompositor.*` / `tvgWgRenderTask.*` / `tvgWgRenderer.*` / `tvgWgRenderData.*` / `tvgWgRenderTarget.*` / `tvgWgTextureMgr.*` / `tvgWgTessellator.*` | handle 类型替换 (WGPU* → Gpu*) + 接口签名替换 (WgContext& → GpuDevice*) |
| **不变** | `tvgWgGeometry.*` / `tvgWgShaderSrc.*` / `tvgWgShaderTypes.*` | — |

预估改动量：新增 3 文件 ~1070 行，删除 1 文件 ~300 行，修改 12 文件。

### 2.4 vk_engine 骨架方案

**最小功能集**：实现 `RenderMethod` 的 8 个核心方法 + `VulkanDevice` 的 16 个核心方法。

**Shader**：复用现有 WGSL 源码，通过 naga CLI 离线编译为 SPIR-V，嵌入 `tvgVkShaderSrc.h`。骨架阶段 ~4 个 Shader（vertex_common, fragment_solid/radial/linear）。

**Pipeline**：一次性预构建 5 个 Pipeline（solid/linear/radial fill + blit）。

**同步**：单 `VkFence` + 每帧 `vkResetCommandPool`。

**验证**：独立测试程序 `test_vk_skeleton`，构造矩形路径 + 线性渐变，像素级验证渐变方向和 α 通道。

预估骨架代码量：~1000 行（VkRenderer ~200 + VulkanDevice ~800）。

---

## 3. 后果与风险

### 正面后果

- WgRenderer 和 VkRenderer 共享同一套 GPU 抽象，代码复用度显著提升
- Vulkan 原生路径减少一层抽象开销（Dawn validation + state tracking）
- ThorVG 可自主控制抽象层演进，不依赖 Dawn 发布节奏

### 负面后果与缓解

| 风险 | 等级 | 缓解措施 |
|------|------|---------|
| Android Vulkan 驱动碎片化 | **高** | 三级运行时回退：VK → Dawn(GL) → CPU；维护已知不兼容设备黑名单 |
| wg_engine 重构引入回归 | **中** | 现有 SVG 回归测试套件（`svg_regression.yml`）全覆盖；分批提交、逐步验证 |
| 两套 Shader 源码维护成本 | **中** | WGSL 为单一源，naga 离线编译 SPIR-V；遇问题可按 Shader 粒度回退手写 GLSL |
| VulkanDevice 接口实现工作量 | **中** | 骨架阶段只实现 16/24 方法；剩余 8 个（Compute + destroy 系列）延后到完整实现阶段 |
| Dawn 升级导致 DawnDevice 需要同步适配 | **低** | DawnDevice 封装稳定的 wgpu-native C API，API 面小（~20 个方法） |

---

## 4. 成功标准

1. **wg_engine 重构后通过全部现有 SVG 回归测试**
2. **vk_engine 骨架渲染一个带渐变填充的形状**（像素级验证，10+ 采样位置）
3. **接口一次设计，WG 和 VK 两个后端均能干净实现**
4. **Android Vulkan 可跑通**（至少 Pixel 设备，通过 wgpu-native 预编译 .so）

---

## 5. 参考

- 地图: [wayfinder/map-gpu-abstraction-layer.md](map-gpu-abstraction-layer.md)
- 接口原型: [wayfinder/prototypes/tvgGpuDevice.h](prototypes/tvgGpuDevice.h)
- 研究材料: [001-dawn-native-architecture](001-dawn-native-architecture.md) / [003-dawn-vulkan-capability](003-dawn-vulkan-backend-capability.md) / [004-android-vulkan-platform](004-android-vulkan-platform.md)
- 决策详情: [002-abstraction-layer-scope](002-abstraction-layer-scope.md) / [006-wg-engine-refactor](006-wg-engine-refactor-strategy.md) / [007-vk-engine-skeleton](007-vk-engine-skeleton-scope.md)
