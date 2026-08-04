# 调研报告 — SVG 本质与能力

**日期**：2026-08-01  
**状态**：✅ 已完成

## 一、SVG 是什么

SVG（Scalable Vector Graphics）是基于 XML 的二维矢量图形格式，由 W3C 制定。每个图形不是像素点阵，而是数学公式描述的图形——圆的方程是 f(θ)=(cx+r·cosθ, cy+r·sinθ)。

## 二、SVG 本质是数学函数

| SVG 元素 | 数学本质 |
|:---|:---|
| `<circle>` | f(θ) = (cx + r·cosθ, cy + r·sinθ) |
| `<rect>` | 集合 {(x,y) ∣ x₀≤x≤x₁, y₀≤y≤y₁} |
| `<line>` | P(t) = (x₀+(x₁-x₀)t, y₀+(y₁-y₀)t) |
| `<path>` (贝塞尔) | B(t) = Σ Bᵢ,n(t)·Pᵢ |
| `transform="rotate(θ)"` | 2×2 旋转矩阵 |
| `opacity="0.5"` | C_result = α·C_source + (1-α)·C_background |

**核心洞察**：SVG 存的是公式，不是结果。每次显示时重新执行函数求值，因此无限缩放不失真。

## 三、为什么 SVG 慢于 Canvas

SVG（Retained Mode）把每个图形存为 DOM 节点，Canvas（Immediate Mode）画完即丢弃。Retained Mode 的优势（可交互、CSS 动画、可查询）同时也是它的瓶颈（大量 DOM 节点时遍历开销巨大）。

## 四、SVG vs Canvas 决策表

| 维度 | SVG | Canvas |
|:---|:---|:---|
| 渲染方式 | 矢量（保留图形信息） | 位图（逐像素） |
| DOM | 每个图形是独立节点 | 无 DOM |
| 元素 <1000 | ✅ 最佳 | ✅ |
| 元素 >10000 | ❌ 崩溃 | ✅ |
| 交互/事件 | ✅ 原生 DOM 事件 | ❌ 手动碰撞检测 |
| 缩放 | 无损 | 模糊 |
| 粒子系统 | ❌ 不适合 | ✅ 最佳 |
| 游戏帧刷新 | ❌ O(N) DOM 遍历 | ✅ O(1) 像素缓冲 |

## 五、3D 类比：SDF（Signed Distance Field）

SVG 的 3D 等价物是 SDF/Implicit Surface：
- SVG 圆形：f(θ) = (cx+r·cosθ, cy+r·sinθ)
- SDF 球体：f(p) = ‖p-center‖ - radius
- 渲染：Raymarching（沿光线步进直到 f(p)≈0）

**Shadertoy** 社区证明了纯数学描述完整 3D 场景的可能性——零 Mesh、零 Texture。

## 六、参考资料

- MDN SVG 教程: https://developer.mozilla.org/en-US/docs/Web/SVG ✅
- W3C SVG 规范: https://www.w3.org/TR/SVG11/ ✅
- SVG 2.0 草案: https://w3c.github.io/svgwg/svg2-draft/ ✅
- Can I Use SVG: https://caniuse.com/svg ✅
