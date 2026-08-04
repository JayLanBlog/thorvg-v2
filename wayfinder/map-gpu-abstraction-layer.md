# Map: ThorVG GPU 抽象层与 Vulkan 后端架构设计

标签: `wayfinder:map`

## Destination

产出一份 ADR（架构决策记录），定义 ThorVG 中的深层次 GPU 抽象层（`tvgGpuDevice`，近似迷你 WebGPU），包含：抽象层接口契约、与 `RenderMethod` 的关系设计、`wg_engine` 基于抽象层的完整逐文件重构方案、`vk_engine` 基于抽象层的最小骨架设计。成功标准：(1) `wg_engine` 改造后通过全部现有 SVG 回归测试；(2) `vk_engine` 骨架渲染一个带渐变填充的形状；(3) 接口一次设计，WG 和 VK 两个后端均能干净实现；(4) Android Vulkan 可跑通。参考对象：Dawn 的 `dawn_native` 内部架构。

## Notes

- 领域：ThorVG 渲染引擎，C++，GPU 抽象层设计
- 参考基准：Dawn (`dawn_native`) 的内部 C++ GPU 抽象架构
- GL 后端保持不变，不在本次范围内
- 抽象层为 WG 和 VK 的共同底座，两者平级实现同一套 `tvgGpuDevice` 接口
- 技能：主会话用 `/grilling` + `/domain-modeling`；子任务用 `/research`

## Decisions so far

- [Dawn `dawn_native` 内部架构分析](001-dawn-native-architecture.md) — Device/Context 两层架构；`CommandEncoder` 不子类化；`RingBufferAllocator`/`DynamicUploader`/`FencedDeleter`/`GetOrCreate` 直接复用；后端通过 ~20 个纯虚方法暴露
- [Dawn 的 Vulkan 后端能力与成熟度](003-dawn-vulkan-backend-capability.md) — Linux Vulkan 生产可用；Android Vulkan 为 WIP（驱动碎片化是主要障碍）；Vulkan 1.1 最低要求覆盖 ~90% Android 设备；需 ADR 包含 GLES 回退策略
- [Android Vulkan 平台适配](004-android-vulkan-platform.md) — wgpu-native 提供 Android 预编译 .so；需薄层 JNI 桥接；ThorVG 当前 CI 不含 wg engine；推荐 VK→GL→SW 三级运行时回退
- [抽象层接口范围与边界](002-abstraction-layer-scope.md) — 8 项决策全部确认：Context+Device 两层；Buffer map/unmap + writeBuffer；Texture2D 单层单 mip；Sampler 独立+去重；Pipeline 分拆+ShaderModule 独立+Layout 隐式；BindGroup Layout 隐式；RenderPass 级别暴露；仅帧同步；Surface 不暴露
- [抽象层接口草稿](005-abstraction-layer-draft.md) — `wayfinder/prototypes/tvgGpuDevice.h` 完成，~86 个名目
- [wg_engine 重构策略](006-wg-engine-refactor-strategy.md) — 新增 3 文件(1070行)，删除 1 文件，重写 1 文件，平移 8 文件，不变 3 文件；WgContext 拆分为 DawnContext+DawnDevice；WgPipelines 平移；WgBindGroups 重写；WgCompositor/WgRenderTask 平移；其余模块平移或不变
- [vk_engine 骨架范围](007-vk-engine-skeleton-scope.md) — 8 个 RenderMethod 方法 + 16 个 VulkanDevice 方法；~1000 行骨架；WGSL→SPIR-V 离线编译；一次性预构建 5 个 Pipeline；单 Fence 同步；独立 test_vk_skeleton 验证

## Not yet specified

- GL 后端重构方案（明确排除出本次范围）
- Metal / DX 未来后端的扩展点预留方式（待抽象层接口稳定后再讨论）
- 性能基准测试方案与回归门槛（待重构完成后再定）

## Out of scope

_none yet_

---

**地图到达目的地。** 7/7 Tickets 已决议，路线清晰。ADR 见 `wayfinder/ADR-gpu-abstraction-layer.md`。
