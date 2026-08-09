# ThorVG v2 — Vulkan GPU 优化分支

<p align="center">
  <img width="800" src="assets/images/BenchmarkScene1.png">
</p>

基于 [Thor Vector Graphics](https://github.com/thorvg/thorvg) 的 **Vulkan GPU 渲染器深度优化分支**。在主线基础上重构了帧间资源复用、GPU 纹理渲染、管线状态去重等关键路径，面向高吞吐量 2D 矢量渲染场景。

---

## 核心特性

<p align="center">
  <img width="780" src="assets/images/details/scene1.png"> &nbsp;
  <img width="780" src="assets/images/details/scene4.png">
</p>

- **Shape** — 矩形、圆形、路径、任意矢量几何
- **Fill** — 纯色填充、线性渐变、径向渐变
- **Stroke** — 线宽、Join/Cap 样式、Dash 模式、TrimPath
- **Scene** — 保留模式场景图、层级变换、嵌套 Scene
- **Compositing** — W3C 混合模式、Mask (Alpha/InvAlpha/Luma/InvLuma)、Clip
- **Text** — Unicode TTF/OTF 字体、多行排版
- **Image** — SVG, PNG, JPEG, WebP, 原始位图
- **Effects** — 模糊、投影 (DropShadow)、Tint、Tritone
- **Animation** — Lottie (JSON) 播放与渲染

<p align="center">
  <img width="230" src="assets/images/details/scene5.png"> &nbsp;
  <img width="230" src="assets/images/details/scene7.png"> &nbsp;
  <img width="230" src="assets/images/details/scene9.png">
</p>

---

## 特性展示

<p align="center">
  <img width="230" src="assets/images/details/scene10.png"> &nbsp;
  <img width="230" src="assets/images/details/scene11.png"> &nbsp;
  <img width="230" src="assets/images/details/scene12.png">
</p>

<p align="center">
  <img width="230" src="assets/images/details/scene13.png"> &nbsp;
  <img width="230" src="assets/images/details/scene14.png"> &nbsp;
  <img width="230" src="assets/images/details/scene3.png">
</p>

---

## Vulkan 渲染器优化

本分支在 ThorVG 主线 Vulkan 后端基础上进行了以下深度优化：

### 帧间资源复用

| 优化项 | 说明 | 收益 |
|--------|------|------|
| Buffer 映射持久化 | 消除每帧 `vkMapMemory`/`vkUnmapMemory` | 减少 GPU 同步点 |
| 布局屏障跳过 | 纹理已在正确 Layout → 跳过 Pipeline Barrier | 消除冗余的 TRANSFER ↔ SHADER_READ 转换 |
| 内部纹理追踪 | `mImageLayout` 帧间复用 | 避免不必要的布局转换 |

### GPU 纹理渲染

| 优化项 | 说明 |
|--------|------|
| Picture/Lottie 纹理上传 | `renderImage()` — 矢量内容直接作为 GPU 纹理渲染 |
| 纹理 Pipeline | `frag_texture.frag` — 全屏四边形纹理采样 |
| External Texture | `VkCanvas::target()` 支持外部 Vulkan Image 输入 |

### Pipeline 与底层状态

| 优化项 | 位置 | 说明 |
|--------|------|------|
| Descriptor Pool | `tvgVkDevice.cpp` | `maxSets: 4096 → 65536`，支持 5000+ Shape 场景 |
| Dynamic Rendering | `VK_KHR_dynamic_rendering` | 零固定 RenderPass，运行时灵活组装 |
| 三重缓存去重 | VertexCache / RenderDataCache / BindGroupCache | FNV-1a Hash 跨帧复用几何体与 Uniform |
| 状态跳过 | Last Pipeline / BindGroup / VB / IB | 相邻 Shape 同状态时跳过 Vulkan 绑定调用 |
| 双缓冲同步 | `mFrameSubmitted` + `waitSubmit()` | CPU-GPU 流水线重叠 |

### 着色器

```
shaders/
├── vert_common.vert       # 统一顶点着色器 (NDC 变换)
├── frag_solid.frag         # 纯色填充
├── frag_linear.frag        # 线性渐变
├── frag_radial.frag        # 径向渐变
└── frag_texture.frag       # 纹理采样
```

---

## 性能基准测试

<p align="center">
  <img width="800" src="assets/images/BenchmarkScene2.png">
</p>

### 测试条件

| 参数 | 值 |
|------|-----|
| 分辨率 | 800 × 800 |
| 图形计数 | 5,000 个（随机位置、大小、颜色, Alpha: [240, 255]） |
| 预热 / 测量 | 30 帧预热 + 100 帧测量 |
| RNG | PCG32, Seed = 12345（确定性可复现） |
| Vk 后端 | Vulkan 1.3, Headless, Dynamic Rendering, NVIDIA RTX 4060 |
| GL 后端 | WGL Headless Context, OpenGL |
| 测试项 | Rect / Circle / Stroke / StrokeRect / LinearGradient / RadialGradient |

### Vk Canvas vs GL Canvas

| 基准 | VkCanvas | GlCanvas | 加速比 |
|------|:---:|:---:|:---|
| **Rect** 填充矩形 | 257.84 fps | 251.80 fps | 1.0× ▏ |
| **Circle** 填充圆形 | 165.69 fps | 65.11 fps | 2.5× █▌ |
| **Stroke** 描边矩形 | 270.96 fps | 47.06 fps | 5.8× ███▊ |
| **StrokeRect** 填充+描边 | 273.83 fps | 18.24 fps | 15.0× ██████████ |
| **LinearGrad** 线性渐变 | 239.55 fps | 70.54 fps | 3.4× ██▍ |
| **RadialGrad** 径向渐变 | 221.24 fps | 74.12 fps | 3.0× ██ |
| **总计** | **1429 fps** | **527 fps** | **2.7×** █▊ |

### 结果分析

- **填充矩形持平 (1.0×)** — 纯 fill 场景下 GL 后端已经做了有效的批处理，VkCanvas overhead 尚可优化
- **描边场景 5.8×** — Vk 渲染器对 stroke shape 的几何生成和 GPU 提交显著优于 GL 后端
- **StrokeRect 15.0×** — GL 后端在复合操作（填充+描边同时）上存在明显瓶颈；VkCanvas 不受影响
- **渐变 3.0-3.4×** — Vulkan shader-based gradient 避免了 GL 的 CPU 端逐像素计算
- **综合 2.7×** — 所有场景加权平均，VkCanvas 达到 GlCanvas 的 **2.7 倍吞吐**

---

## 快速开始

### 初始化引擎

```cpp
tvg::Initializer::init(0);  // 0 = 硬件线程数
```

### VkCanvas 基础用法

```cpp
auto canvas = tvg::VkCanvas::gen();
canvas->target(800, 800, tvg::ColorSpace::ARGB8888S);

auto shape = tvg::Shape::gen();
shape->appendRect(50, 50, 200, 200, 20, 20);
shape->fill(100, 150, 255);
canvas->add(shape);

canvas->update();
canvas->draw();
canvas->sync();
```

### 渐变填充

```cpp
auto lg = tvg::LinearGradient::gen();
lg->linear(0, 0, 400, 400);
tvg::Fill::ColorStop cs[] = {{0, 255, 50, 50, 255}, {1, 50, 50, 255, 255}};
lg->colorStops(cs, 2);

auto shape = tvg::Shape::gen();
shape->appendRect(0, 0, 400, 400);
shape->fill(lg);
canvas->add(shape);
```

### Lottie 动画

```cpp
auto animation = tvg::Animation::gen();
auto picture = animation->picture();
picture->load("animation.json");
canvas->add(picture);

animation->frame(animation->totalFrame() * progress);
canvas->update(animation->picture());
```

---

## 构建

### 前置依赖

- Visual Studio 2022 (MSVC)
- Vulkan SDK 1.3+
- Meson + Ninja

### 构建

```bash
meson setup build_glvk -Dengines="vulkan" -Dloaders="svg,png,jpg,webp,lottie"
ninja -C build_glvk
```

| 选项 | 推荐值 | 说明 |
|------|--------|------|
| `engines` | `vulkan` | Vulkan 后端 |
| `loaders` | `svg,png,jpg,webp,lottie` | 资源加载器 |
| `savers` | `gif` | GIF 导出 |
| `buildtype` | `release` | 发布构建 |

---

## 基准测试

```bash
# 编译 Vk 基准
cl /O2 /std:c++17 /Fe:allbench_vk.exe allbench_thorvg_vk.cpp thorvg-1.lib

# 运行
.\allbench_vk.exe     # → results_vk/*.json
.\allbench_gl.exe     # → results_gl/*.json

# 对比报告
python tools/compare_vk_gl.py
```

结果输出为 JSON 文件，兼容 [thorvg.benchmark](https://github.com/thorvg/thorvg.benchmark) 格式。

---

## 项目结构

```
thorvg-v2/
├── inc/thorvg.h             # 公共 C++ API
├── src/
│   ├── renderer/
│   │   ├── gpu_engine/vk/   # Vulkan 渲染器核心
│   │   ├── gpu_engine/gpu/  # GPU 抽象层
│   │   └── sw_engine/       # 软件光栅化器
│   ├── loaders/             # SVG/Lottie/PNG/JPG 加载器
│   └── common/              # 数学/内存/工具
├── assets/                  # README 素材
├── docs/                    # 技术文档
│   ├── ecs-feasibility-report.md
│   └── 3d-pipeline-feasibility-report.md
├── benchmarks/              # 基准测试 (本地)
├── shaders/                 # GLSL 着色器
└── meson.build              # 构建入口
```

---

## 技术文档

- [ECS 架构可行性分析](docs/ecs-feasibility-report.md)
- [3D 管线集成可行性分析](docs/3d-pipeline-feasibility-report.md)

---

## 许可

基于 [MIT License](LICENSE) 发布。本项目是 Thor Vector Graphics (thorvg/thorvg) 的衍生作品。
