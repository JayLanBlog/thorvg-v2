# Ticket 01: 添加 VK 管线性能插桩工具

## 类型
prototype

## Question

如何在**不修改业务逻辑**的前提下，精确定位 VK 管线每个阶段的耗时占比？

## 目标

在 `VkRenderer` 的以下关键方法中添加高精度计时（`std::chrono`），输出每帧的各阶段耗时：

1. `prepare()` — 形状准备（三角剖分、buffer 创建）
2. `preRender()` — 帧前处理（command buffer 分配、布局转换、render pass 开始）
3. `renderShape()` — 绘制命令录制（累加所有形状的耗时）
4. `postRender()` — 帧后处理（endRenderPass）
5. `sync()` 内阶段：
   - submit 耗时
   - waitIdle 耗时
   - 布局转换 submit+wait 耗时（swapchain 路径）

## 约束

- 使用 `#ifdef TVG_VK_PERF_TRACE` 宏包裹，默认关闭
- 通过 cmake/meson 选项 `-Dvkperftrace=true` 开启
- 不影响正常渲染逻辑
- 输出格式：每 60 帧打印一次汇总，包含 avg/min/max

## 依赖

无

## 阻塞

无
