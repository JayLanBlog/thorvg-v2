# 绘制引擎平台 — 架构路线图

> **目的**：统一管理 ThorVG + 3D 渲染 + 粒子/流体特效的架构决策、技术调研与实施路线。

## 目录结构

```
draw-engine-roadmap/
├── README.md                          ← 你在这里
├── MASTER-ROADMAP.md                  ← 总路线图（决策终点站）
├── decisions/                         ← 各阶段架构决策记录
│   └── (未来补充)
└── research/                          ← 前置调研报告
    ├── research-001-canvas-engines.md ← 画板引擎创意设计调研
    ├── research-002-svg-deep.md       ← SVG 本质与能力
    ├── research-003-thorvg-overview.md← ThorVG 深度解析
    ├── research-004-thorvg-3d.md      ← ThorVG 3D 适配性
    ├── research-005-3d-libraries.md   ← 3D 轻量库对标
    ├── research-006-architecture-review.md ← 方案审查与极端替代
    └── research-007-fluid-sphere.md   ← 粒子/流体性能矩阵
```

## 五个核心决策（已做出）

| # | 决策 | 结论 |
|:---:|:---|:---|
| 1 | 目标平台 | 移动端 + 嵌入式 + Web 全覆盖 |
| 2 | GPU 路径 | WebGPU 统一桌面+Web，GLES 3.1 Compute 覆盖移动+嵌入式 |
| 3 | Shader 转译 | WGSL 源码经 naga 产出 SPIR-V + GLSL |
| 4 | 3D 框架 | bgfx（Phase 1），DiligentEngine（Phase 2 备选） |
| 5 | ThorVG Vulkan | **不写 VkRenderer**，用 WebGPU 后端（Dawn→Vulkan）替代 |

## 三阶段路线图

| 阶段 | 时间 | 行动 |
|:---|:---|:---|
| **Phase 1** | 0-6 月 | ThorVG GlEngine + bgfx GL/Vulkan，GL Compute 粒子 |
| **Phase 2** | 6-18 月 | ThorVG→WebGPU(Dawn)，全平台统一，百万粒子 |
| **Phase 3** | 18+ 月 | DiligentEngine Metal 原生，GPU-Resident 静态形状 |

## 关键文档入口

- 完整路线图 → [MASTER-ROADMAP.md](MASTER-ROADMAP.md)
- 方案审查报告 → [research/research-006-architecture-review.md](research/research-006-architecture-review.md)
- 粒子/流体性能矩阵 → [research/research-007-fluid-sphere.md](research/research-007-fluid-sphere.md)
- ThorVG 深度解析 → [research/research-003-thorvg-overview.md](research/research-003-thorvg-overview.md)
