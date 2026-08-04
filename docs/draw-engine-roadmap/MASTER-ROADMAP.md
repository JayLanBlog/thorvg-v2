# 绘制引擎平台 — 总路线图

**最后更新**：2026-08-01  
**状态**：Phase 1 准备中

---

## 一、目标

构建一个跨平台（移动端 / 嵌入式 / Web / 桌面）的高性能绘制引擎，支持：

- ThorVG 矢量渲染（SVG / Lottie / 2D UI）
- 3D 场景渲染（模型 / 光照 / 后处理）
- 百万级 GPU 粒子系统（烟花 / 弹幕）
- GPU 流体模拟（SPH / 网格 Navier-Stokes / FLIP）
- 一一映射后端：OpenGL 全走 GL，Vulkan 全走 VK（通过 WebGPU 统一）

---

## 二、已确认的五项核心决策

| # | 决策 | 结论 | 依据 |
|:---:|:---|:---|:---|
| 1 | 目标平台 | Windows / macOS / Linux + Android / iOS + 嵌入式 GPU + Web | 业务需求全覆盖 |
| 2 | GPU 路径 | WebGPU(Dawn) 统一桌面+Web + GLES 3.1 Compute 移动+嵌入式 | research-006 |
| 3 | Shader 转译 | WGSL → naga → SPIR-V + GLSL 对标 | 避免双写 Shader |
| 4 | 3D 渲染框架 | bgfx (Phase 1) → DiligentEngine (Phase 2-3 可选) | research-005 + research-006 |
| 5 | ThorVG Vulkan | **不写 VkRenderer**，直接走 WebGPU 后端 | research-006，节省 8000-10000 行 |

---

## 三、架构全景图（Phase 2 目标态）

```
                        用户设置 Engine 模式
                              │
              ┌───────────────┴───────────────┐
              ▼                               ▼
       Engine = OpenGL                  Engine = Vulkan/Metal/DX
              │                               │
  ┌───────────┴───────────┐       ┌───────────┴───────────────┐
  │ ThorVG GlEngine       │       │  ThorVG WgEngine (Dawn)    │
  │  → SVG/Lottie/矢量    │       │  → SVG/Lottie/矢量         │
  │                        │       │                            │
  │  自研 GL Compute       │       │  自研 WGSL Compute          │
  │  → 粒子/流体模拟       │       │  → 百万粒子/流体           │
  │                        │       │                            │
  │  bgfx GL 后端          │       │  bgfx/bgfx_webgpu         │
  │  → 3D 场景             │       │  → 3D 场景                 │
  │                        │       │                            │
  │  同一 glContext ✓      │       │  同一 Dawn 实例 ✓          │
  └────────────────────────┘       └────────────────────────────┘
```

**关键**：不写 VkRenderer — ThorVG 的 WgEngine 在 Dawn→Vulkan 路径已经实现了 GPU 矢量渲染。一一映射通过 Dawn 统一实现，无需为每个原生 API 写后端。

---

## 四、三阶段实施路线

### Phase 1（0-6 月）：最小可行路径

| 任务 | 预估 | 优先级 |
|:---|:---:|:---:|
| ThorVG GlEngine + 自研 GL Compute 粒子系统 | 2 周 | P0 |
| bgfx OpenGL 后端集成（同一 glContext） | 1 周 | P0 |
| 基础粒子系统（发射器/生命周期/渲染） | 2 周 | P0 |
| ThorVG + bgfx 纹理合成管线 | 1 周 | P1 |
| 简单 3D 场景（模型加载+光照） | 2 周 | P1 |
| **Phase 1 产出**：可运行的 Demo，包含矢量 UI + 粒子特效 + 简单 3D |

### Phase 2（6-18 月）：统一 WebGPU

| 任务 | 预估 | 优先级 |
|:---|:---:|:---:|
| ThorVG WgEngine 生产化（增强测试/修复） | 4 周 | P0 |
| WGSL Compute 粒子系统（替代 GL Compute） | 3 周 | P0 |
| bgfx WebGPU 后端评估或直接 WebGPU API 3D 渲染 | 3 周 | P1 |
| Shader 转译工具链（WGSL→SPIR-V+GLSL via naga） | 2 周 | P2 |
| Web 端适配（WASM + ThorVG + WebGPU） | 3 周 | P1 |
| iOS 适配（Dawn→Metal） | 2 周 | P2 |
| 百万粒子验证 + LOD 分级 + Indirect Draw | 2 周 | P1 |
| 流体模拟：SPH/PBF + 256² 网格 Eulerian | 4 周 | P2 |
| **Phase 2 产出**：全平台统一 WebGPU 路径，百万粒子+流体 Demo |

### Phase 3（18+ 月）：极致优化

| 任务 | 预估 | 优先级 |
|:---|:---:|:---:|
| DiligentEngine 替换 bgfx（Metal 原生）评估 | 调研 | P2 |
| GPU-Resident 静态形状组（ThorVG 形状→GPU Buffer） | 4 周 | P3 |
| 多线程渲染（Vulkan Command Buffer 并行录制） | 3 周 | P3 |
| Apple 平台 Metal 原生路径（若 DiligentEngine） | 2 周 | P3 |
| 嵌入式裁剪优化（无 Compute 设备降级路径） | 2 周 | P2 |
| **Phase 3 产出**：生产级跨平台绘制引擎 |

---

## 五、性能矩阵（60fps 目标，16.7ms）

| 场景组合 | 帧时间 | 可行性 |
|:---|---:|:---:|
| ThorVG (2ms) + bgfx 简单3D (3ms) | 5ms | ✅ |
| + 100万独立粒子 (0.5ms) | 5.5ms | ✅ |
| + 10万 SPH 流体 (8ms) | 13ms | ✅ |
| + 256² 网格烟雾 (3ms) | 8ms | ✅ |
| + 256² 烟雾 + 10万 SPH | 16ms | ⚠️ 近上限 |
| + 512² 网格烟雾 (11ms) | 16ms | ⚠️ 需降帧 |
| + 100万 SPH (80ms) | 85ms | ❌ |

---

## 六、关键风险

| 风险 | 应对 |
|:---|:---|
| ThorVG WgEngine 生产成熟度不足 | Phase 1 保留 GlEngine 作为 fallback |
| bgfx WebGPU 后端不稳定 | 直接使用 WebGPU Dawn API 替代 |
| Apple 平台 MoltenVK 限制 | Phase 2 验证 Dawn→Metal 性能，Phase 3 考虑 DiligentEngine |
| 百万粒子低端 GPU 不可行 | LOD：远距离降为点精灵，超远合并密度场 |

---

## 七、相关文档

- [README.md](README.md) — 目录索引
- [research/research-003-thorvg-overview.md](research/research-003-thorvg-overview.md) — ThorVG 五层架构与性能秘密
- [research/research-004-thorvg-3d.md](research/research-004-thorvg-3d.md) — ThorVG 3D 适配性调研
- [research/research-005-3d-libraries.md](research/research-005-3d-libraries.md) — 3D 轻量库对标
- [research/research-006-architecture-review.md](research/research-006-architecture-review.md) — 方案审查与极端替代
- [research/research-007-fluid-sphere.md](research/research-007-fluid-sphere.md) — 粒子/流体性能矩阵
