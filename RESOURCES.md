# ThorVG 学习资源

## Knowledge

- [Official Website: thorvg.org](https://www.thorvg.org)
  ThorVG 官方门户，涵盖架构总览、性能基准（CPU ~2.3x vs Skia、WebGPU ~1.8x vs OpenGL）、渲染后端矩阵、平台支持。Use for: 快速建立宏观认知，性能数据引用。

- [GitHub: thorvg/thorvg](https://github.com/thorvg/thorvg)
  主仓库，README 是核心功能的精简文档。`inc/` 目录下的头文件是 API 的权威参考。Use for: 查阅 API、编译构建、跟踪最新变更。

- [GitHub Wiki](https://github.com/thorvg/thorvg/wiki)
  19 页技术 Wiki：Lottie 特性支持矩阵（Expressions ~75%）、SVG Tiny 1.2 支持清单、API 迁移指南（v0.15→v1.0, v1→v2）、编码规范、WebGPU 引擎开发计划。Use for: 选型决策、版本升级、深入理解特定功能支持度。

- [DeepWiki: ThorVG](https://deepwiki.com/thorvg/thorvg)
  AI 生成的深度技术 Wiki，对架构、特性和用法提供结构化解读。Use for: 快速查阅某个模块的设计和用法。

- [A Primer on Bézier Curves — Pomax](https://pomax.github.io/bezierinfo/)
  贝塞尔曲线圣经，44 章交互式可视化，从 de Casteljau 算法到投影、交点、曲线拟合。Use for: 理解矢量图形底层数学基础，常备参考。

- [2D 渲染模型：从原理到实现 (掘金)](https://juejin.cn/post/7601387539334021156)
  系统性讲解 Geometry+Fill+Stroke 渲染模型、Porter-Duff 合成、Clip/Mask、变换层级。Use for: 建立 2D 渲染管线的通用知识框架。

- [ThorVG Benchmark](https://github.com/thorvg/thorvg.benchmark)
  官方性能基准测试工具。Use for: 在目标平台上复现性能数据或对比不同版本。

- [Smart Partial Rendering 在线演示](https://hermet.github.io/partial-test/)
  ThorVG 部分渲染的交互式可视化对比。Use for: 直观理解增量渲染的性能收益。

- [Universal Motion Graphics across All Platforms (YouTube)](https://youtu.be/qhHMycRPQ9M)
  ThorVG 社区演讲，介绍跨平台矢量图形与动画的统一方案。Use for: 理解 ThorVG 在行业中的定位。

- [CSDN ThorVG 源码分析系列](https://blog.csdn.net/weixin_42208702/category_12575845.html)
  中文社区对 Paint、Fill、RadialGradient 等核心类的源码解读。Use for: 辅助源码阅读的中文参考。

## Wisdom (Communities)

- [GitHub Discussions](https://github.com/orgs/thorvg/discussions)
  官方讨论区，维护者活跃。Use for: 架构设计提问、使用方式咨询、功能建议。

- [ThorVG Discord](https://discord.gg/n25xj6J6HM)
  实时社区交流。Use for: 快速答疑、社区动态、贡献者沟通。

## Gaps

- 缺少系统的 ThorVG 中文视频教程或书籍
- 缺少从零到一构建 GUI 框架的 ThorVG 实践教程
- 嵌入式（ESP32）上使用 ThorVG 的中文资料较少
