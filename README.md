# ThorVG v2 — Vulkan GPU 优化分支

基于 [Thor Vector Graphics](https://github.com/thorvg/thorvg) 的 **Vulkan GPU 渲染器深度优化版本**，针对高吞吐量矢量渲染场景进行底层管线重构。

---

## 核心能力

- **Shape**: 矩形、圆形、路径、任意矢量几何
- **Fill**: 纯色填充、线性渐变、径向渐变
- **Stroke**: 线宽、Join/Cap 样式、Dash 模式、TrimPath
- **Scene**: 保留模式场景图、层级变换、嵌套 Scene
- **Compositing**: W3C 混合模式、Mask (Alpha/InvAlpha/Luma/InvLuma)、Clip
- **Text**: Unicode TTF/OTF 字体、多行排版
- **Image**: SVG, PNG, JPEG, WebP, 原始位图
- **Effects**: 模糊、投影 (DropShadow)、Tint、Tritone
- **Animation**: Lottie (JSON) 播放与渲染

---

## Vulkan 渲染器性能优化

本分支在 ThorVG 主线 Vulkan 后端基础上进行了以下深度优化：

### 1. 帧间资源复用

| 优化项 | 实现 | 收益 |
|--------|------|------|
| Buffer 映射持久化 | 消除每帧 `vkMapMemory`/`vkUnmapMemory` 调用 | 减少 GPU 同步点 |
| 重复布局屏障跳过 | 纹理已在正确 Layout → 跳过 Barrier | 减少冗余 Pipeline Barrier |
| 内部纹理标记 | `mImageLayout` 追踪，帧间 Layout 复用 | 避免不必要的 `TRANSFER → SHADER_READ` |

### 2. GPU 纹理渲染

| 优化项 | 实现 |
|--------|------|
| Picture 纹理上传 | `renderImage()` — Picture/Lottie 直接作为 GPU 纹理渲染 |
| 纹理 Pipeline | `frag_texture.frag` — 全屏四边形纹理采样 |
| External Texture 支持 | VkCanvas::target() 支持外部 Vulkan Image 输入 |

### 3. Pipeline 与底层状态

| 优化项 | 位置 | 说明 |
|--------|------|------|
| Descriptor Pool 扩展 | `tvgVkDevice.cpp:52` | `maxSets: 4096 → 65536`，支持 5000+ Shape 场景 |
| Dynamic Rendering | `VK_KHR_dynamic_rendering` | 零固定 RenderPass，运行时灵活组装 |
| 三重缓存去重 | VertexCache / RenderDataCache / BindGroupCache | FNV-1a Hash，跨帧复用几何体和 Uniform |
| 状态跳过 | `mLastPipeline` / `mLastBindGroup` / `mLastVB` / `mLastIB` | 相邻 Shape 同状态时跳过 Vulkan 绑定 |
| 双缓冲 GPU 同步 | `mFrameSubmitted` + `waitSubmit()` | CPU-GPU 流水线重叠 |

### 4. 着色器优化

```
shaders/
├── vert_common.vert       # 统一顶点着色器 (NDC 变换)
├── frag_solid.frag         # 纯色填充
├── frag_linear.frag        # 线性渐变 (mix 首尾色)
├── frag_radial.frag        # 径向渐变 (距离衰减)
└── frag_texture.frag       # 纹理采样
```

---

## 性能基准测试

### 测试条件

| 参数 | 值 |
|------|-----|
| 渲染分辨率 | 800 × 800 |
| 图形对象数 | 5,000 个（随机位置、大小、颜色） |
| Alpha 范围 | [240, 255] |
| 预热帧数 | 30 帧 |
| 测量帧数 | 100 帧 |
| RNG 种子 | 12345 (PCG32 确定性) |
| Vk 后端 | Vulkan 1.3, headless, Dynamic Rendering, RTX 4060 |
| GL 后端 | WGL headless context, OpenGL |
| 测试项目 | rect / circle / stroke / strokerect / lineargradient / radialgradient |

### Vk Canvas vs GL Canvas 性能对比

| 基准 | VkCanvas (FPS) | GlCanvas (FPS) | Vk 加速比 |
|------|:---:|:---:|:---:|
| **Rect**（填充矩形） | 257.84 | 251.80 | **1.0×** |
| **Circle**（填充圆形） | 165.69 | 65.11 | **2.5×** |
| **Stroke**（描边矩形） | 270.96 | 47.06 | **5.8×** |
| **StrokeRect**（填充+描边） | 273.83 | 18.24 | **15.0×** |
| **LinearGrad**（线性渐变） | 239.55 | 70.54 | **3.4×** |
| **RadialGrad**（径向渐变） | 221.24 | 74.12 | **3.0×** |
| **总计** | **1429.12** | **526.88** | **2.7×** |

### 结果分析

- **填充矩形持平 (1.0×)**: VkCanvas 的批处理优势被 overhead 抵消，建议进一步优化 DrawCall 合并
- **描边场景巨大优势 (5.8×)**: 我们的 Vk 渲染器对 stroke shape 的几何生成和 GPU 提交显著优于 GL 后端
- **StrokeRect 极值 (15.0×)**: GL 后端在复合操作（填充+描边同时存在）时存在明显瓶颈；VkCanvas 在相同路径上不受影响
- **渐变场景 (3.0-3.4×)**: Vulkan shader-based gradient 避免了 GL 的 CPU 端逐像素计算
- **综合加速 2.7×**: 所有场景加权平均，VkCanvas 达到 GlCanvas 的 **2.7 倍吞吐**

---

## 快速开始

### 初始化引擎

```cpp
tvg::Initializer::init(0);  // 0 = 使用硬件线程数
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
tvg::Fill::ColorStop cs[] = {{0, 255, 50, 50}, {1, 50, 50, 255}};
lg->colorStops(cs, 2);

auto shape = tvg::Shape::gen();
shape->appendRect(0, 0, 400, 400);
shape->fill(lg);
```

### Lottie 动画

```cpp
auto animation = tvg::Animation::gen();
auto picture = animation->picture();
picture->load("animation.json");
canvas->add(picture);

// 逐帧更新
animation->frame(animation->totalFrame() * progress);
canvas->update(animation->picture());
```

---

## 构建

### 前置依赖

- Visual Studio 2022 (MSVC)
- Vulkan SDK 1.3+
- Meson + Ninja

### 构建命令

```bash
# Vulkan 后端构建
meson setup build_glvk -Dengines="vulkan"
ninja -C build_glvk
```

### 构建选项

| 选项 | 值 | 说明 |
|------|-----|------|
| `engines` | `vulkan` | 仅构建 Vulkan 后端 |
| `loaders` | `svg,png,jpg,webp,lottie` | 资源加载器 |
| `savers` | `gif` | GIF 导出 |
| `buildtype` | `release` | 发布构建 |

---

## 基准测试运行

```bash
# 编译
cl /O2 /std:c++17 /Fe:allbench_vk.exe allbench_thorvg_vk.cpp thorvg-1.lib

# 运行 Vk 基准测试
.\allbench_vk.exe

# 运行 GL 基准测试
.\allbench_gl.exe

# 生成对比报告
python tools/compare_vk_gl.py
```

结果输出为 JSON 文件（兼容 thorvg.benchmark 格式），存放在 `results_vk/` 和 `results_gl/` 目录。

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
├── benchmarks/              # 基准测试
│   ├── src/thorvg/          # 测试源码 (Vk + GL)
│   ├── tools/               # 分析脚本
│   └── results_*/           # 测试结果 (JSON)
├── docs/                    # 技术文档
│   ├── ecs-feasibility-report.md
│   └── 3d-pipeline-feasibility-report.md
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
