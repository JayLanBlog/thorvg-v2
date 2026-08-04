# Wayfinder Map: ThorVG Vulkan vs OpenGL 性能对比

## Destination

一份完整的 ThorVG Vulkan vs OpenGL GPU 后端性能对比测试报告，采用 ThorVG 官方 benchmark 方法论，包含定量指标和分析。

## Notes

- 领域: GPU 渲染性能基准测试
- 参考: `thorvg.benchmark` 官方仓库方法论
- 本 effort 包含执行（不仅规划），最终产出为测试报告
- GL 引擎源码完整但需重新配置构建（当前 build_vk 仅编译了 vk）
- 报告格式: HTML（视觉效果好）

## Decisions so far

- [ThorVG官方性能测试方法调研](#) — 官方有两套：本地 benchmark.cpp (VK vs SW) 和独立 thorvg.benchmark 仓库 (ThorVG vs Skia, 多后端)；CI 中无帧时间性能回归
- [GL引擎当前状态确认](#) — GL 源码完整（31个文件），GlCanvas API 已实现，但当前 build_vk 仅编译 vk；需重新配置构建启用 GL

## Not yet specified

- 测试场景选择（对齐官方6种 vs 简化3种）
- 指标选择（基础 + P95/P99 百分位数）
- GL benchmark 窗口创建方式（EGL 离屏 vs SDL+GL 窗口）
- 报告格式和内容结构

## Out of scope

- Skia 对比（需要 Skia 依赖，不在本 effort 范围）
- WebGPU 后端对比（当前 WGPU 未集成）
- CI/CD 集成（一次性报告，非持续监控）