<p align="center">
  <img src="https://img.shields.io/badge/Vulkan-1.3-crimson?logo=vulkan" alt="Vulkan">
  <img src="https://img.shields.io/badge/C%2B%2B-17-blue?logo=c%2B%2B" alt="C++17">
  <img src="https://img.shields.io/badge/license-MIT-green" alt="MIT">
</p>

<p align="center">
  <img width="640" src="assets/images/details/scene4.png">
</p>

# ThorVG v2 — Vulkan GPU 渲染分支

基于 Thor Vector Graphics 的 **Vulkan GPU 管线深度优化版本**。重构了帧间资源复用、纹理渲染、状态去重等关键路径，面向高吞吐量 2D 矢量渲染。

<p align="center">
  <b>平均 2.7× 于 GlCanvas</b> &nbsp;·&nbsp; <b>Stroke 场景领先 15×</b> &nbsp;·&nbsp; <b>5000 对象稳定渲染</b>
</p>

---

## 系统架构

<p align="center">
  <img width="720" src="assets/images/architecture.svg">
</p>

---

## 亮点

<p align="center">
  <img width="240" src="assets/images/details/scene11.png">
  <img width="240" src="assets/images/details/scene9.png">
  <img width="240" src="assets/images/details/scene12.png">
</p>

| 矢量渲染 | 渐变与特效 | Lottie 动画 |
|:---:|:---:|:---:|
| Shape / Path / Scene / Clip | Linear & Radial Gradient / DropShadow | 完整 Lottie JSON 播放 |

- **Shape & Path** — 矩形、圆形、贝塞尔曲线、复合路径
- **Fill & Stroke** — 纯色、线性渐变、径向渐变、描边（Dash/Join/Cap）
- **Scene & 变换** — 层级场景图、嵌套 Scene、矩阵变换
- **Compositing** — 混合模式、Alpha/Luma Mask、Clip
- **Text** — TTF/OTF 字体、多行排版、间距控制
- **Image** — SVG / PNG / JPEG / WebP / 原始位图
- **Effects** — 投影、模糊、Tint、Tritone
- **Animation** — Lottie 完整播放、帧控制、表达式

---

## 性能

<p align="center">
  <img width="700" src="assets/images/BenchmarkScene2.png">
</p>

| 测试条件 | |
|---|---|
| 分辨率 | 800 × 800 |
| 图形数 | 5,000 个（随机位置 / 大小 / 颜色） |
| 测量 | 30 帧预热 + 100 帧计时 |
| Vk | Vulkan 1.3 / Dynamic Rendering / RTX 4060 |
| GL | WGL Headless / OpenGL |

| 基准 | VkCanvas | GlCanvas | 加速比 |
|---|:---:|:---:|:---:|
| Rect 填充 | 257.8 fps | 251.8 fps | 1.0× |
| Circle 填充 | 165.7 fps | 65.1 fps | 2.5× |
| Stroke 描边 | 271.0 fps | 47.1 fps | 5.8× |
| StrokeRect 填充+描边 | 273.8 fps | 18.2 fps | **15.0×** |
| LinearGrad | 239.6 fps | 70.5 fps | 3.4× |
| RadialGrad | 221.2 fps | 74.1 fps | 3.0× |
| **总计** | **1429** | **527** | **2.7×** |

---

## 快速开始

```cpp
#include <thorvg.h>
using namespace tvg;

// 初始化
Initializer::init(0);

// 创建 VkCanvas
auto canvas = VkCanvas::gen();
canvas->target(800, 800, ColorSpace::ARGB8888S);

// 绘制
auto shape = Shape::gen();
shape->appendRect(50, 50, 200, 200, 20, 20);
shape->fill(100, 150, 255);
canvas->add(shape);

canvas->update();
canvas->draw();
canvas->sync();
```

```cpp
// 渐变
auto lg = LinearGradient::gen();
lg->linear(0, 0, 400, 400);
Fill::ColorStop cs[] = {{0, 255, 50, 50, 255}, {1, 50, 50, 255, 255}};
lg->colorStops(cs, 2);
shape->fill(lg);
```

```cpp
// Lottie 动画
auto animation = Animation::gen();
animation->picture()->load("scene.json");
canvas->add(animation->picture());
animation->frame(animation->totalFrame() * progress);
canvas->update(animation->picture());
```

---

## 构建

**依赖**：Visual Studio 2022 · Vulkan SDK 1.3+ · Meson + Ninja

```bash
meson setup build_glvk -Dengines="vulkan" -Dloaders="svg,png,jpg,webp,lottie" -Dbuildtype=release
ninja -C build_glvk
```

---

## 结构

```
thorvg-v2/
├── inc/thorvg.h
├── src/renderer/gpu_engine/vk/   ← Vulkan 核心
├── shaders/                       ← GLSL 着色器
├── assets/                        ← README 素材
├── docs/                          ← 技术报告 (ECS / 3D 管线)
└── benchmarks/                    ← VK/GL 基准测试
```

---

## 文档

- [ECS 架构可行性分析](docs/ecs-feasibility-report.md)
- [3D 管线集成可行性分析](docs/3d-pipeline-feasibility-report.md)

---

基于 [MIT License](LICENSE) 发布 · [Thor Vector Graphics](https://github.com/thorvg/thorvg) 衍生作品
