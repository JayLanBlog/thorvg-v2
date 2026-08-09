# ThorVG 在 3D 渲染框架中的集成调研报告

> 调研日期：2026-08-06 | 来源：官方文档、源码仓库、技术博客、本地项目文档

---

## 1. ThorVG 简况

Thor Vector Graphics (ThorVG) 是一个生产级轻量 2D 矢量图形引擎，C++14 编写，MIT 许可证，Linux 基金会项目，由三星主导维护。

| 指标 | 数据 |
|------|------|
| 核心二进制大小 | ~170 KB |
| 外部依赖 | 零 |
| 渲染后端 | CPU/SIMD、OpenGL ES、WebGL、WebGPU |
| CPU 性能 (vs Skia) | 平均快 **2.3x**（Apple M2 Pro 基准） |
| Lottie 支持 | Expression 覆盖率约 75%（业界最完整开源实现之一） |
| 许可证 | MIT |

---

## 2. 使用 ThorVG 的框架 / 平台总览

### 2.1 系统级集成

#### Tizen（三星操作系统）

- **集成层级**：操作系统图形子系统核心后端
- **方式**：ThorVG 被 Tizen 图形栈（EFL / DALi / NUI）直接编译进系统库，通过动态链接调用
- **用途**：矢量图形基元渲染、SVG 图标、Lottie 动画
- **3D 角色**：DALi 处理 3D 场景，ThorVG 负责 2D UI 叠加层

#### OpenVela（AIoT 操作系统）

- **方式**：系统级编译集成
- **用途**：AIoT 系统图形后端

### 2.2 游戏引擎级集成

#### Godot Engine

- **集成层级**：`thirdparty/` 目录源码集成
- **方式**：ThorVG 源码放入 Godot 源码树的 `thirdparty/` 目录，通过 SCons 构建系统编译进引擎二进制
- **用途**：
  - 2D 矢量 UI / HUD 渲染
  - SVG 资源导入为纹理
  - Editor UI 组件
- **3D 角色**：Godot 的 3D 场景由 Vulkan / OpenGL 管线独立完成；2D 矢量通过 SubViewport 机制渲染为纹理，再叠加到 3D 场景中（对应＂纹理烘焙＂模式）
- **身份**：Godot 是 ThorVG 官方 Contributor 和 Partner

#### Unity

- **集成层级**：UPM Package + C# 绑定
- **方式**：
  1. 通过 Unity Package Manager，以 Git URL 安装 `thorvg.unity` 包
  2. Python 脚本 (`build-thorvg.py`) 跨平台编译原生库
  3. C# API 封装原生调用
- **用途**：SVG → Sprite 渲染、Lottie 动画播放（`TvgPlayer` 组件）
- **平台**：Windows (x64)、macOS (Apple Silicon)、Linux (x64)、WebGL、Android、iOS
- **3D 角色**：Lottie 动画渲染到纹理 → 3D 材质贴图；SVG → Sprite → 3D UI

### 2.3 嵌入式 / IoT 集成

#### LVGL（嵌入式 GUI 框架）

- **集成层级**：可选绘制后端
- **方式**：编译时 feature flag 启用，替代或补充原有位图绘制路径
- **用途**：SVG 渲染、抗锯齿矢量形状、矢量绘制原语库
- **为何选择 ThorVG**：170 KB 核心体积 + 零依赖 + 纯 CPU 光栅化，适合资源受限 MCU

#### Espressif / ESP32（ESP-IDF 官方组件）

- **集成层级**：ESP-IDF Component
- **方式**：通过 ESP-IDF 组件管理系统引入，针对 Xtensa (ESP32) / RISC-V (ESP32-P4) 编译
- **用途**：MCU 端矢量 UI 渲染
- **为何选择 ThorVG**：唯一能在极度受限环境下提供完整 SVG/Lottie 渲染的方案

#### SEGGER

- **集成层级**：GPU 驱动层
- **方式**：作为嵌入式 GUI 的 GPU 驱动程序集成
- **用途**：高性能矢量渲染

### 2.4 移动 / 跨平台框架

#### Flutter

- **集成层级**：pub Package (`thorvg.flutter`)，git submodule + Dart FFI
- **方式**：
  1. ThorVG 源码作为 git submodule 引入
  2. NDK 编译 `libthorvg.so`（Android）、编译 `libthorvg.dylib`（iOS）
  3. `ffigen` 工具从 C 头文件自动生成 Dart FFI 绑定
  4. API 兼容 `lottie-flutter`，用户替换 import 即可切换渲染后端
- **用途**：Lottie 动画播放（当前仅支持动画功能）
- **版本**：v1.1.0（2026-07-27 发布）

#### Canva iOS

- **集成层级**：Swift Package 封装 C API + Metal 纹理共享
- **方式**：
  1. Swift Package 封装 `thorvg_capi.h`（C API 桥接 C++ 到 Swift）
  2. 渲染到裸缓冲区后通过 Metal iOS 视频合成器共享（零拷贝或最小拷贝）
- **性能收益**（1 分钟 Lottie 视频基准）：
  - 速度：10.2s → 2.34s，**快 80%**
  - 峰值内存：236 MB → 72 MB，**省 70%**
- **迁移背景**：从 rLottie 切换，rLottie 缺乏维护

### 2.5 Web / 其他

#### Lottie Creator（Web）

- **方式**：Emscripten 编译为 WebAssembly → npm 包 → JavaScript 调用
- **用途**：Canvas 引擎矢量渲染

#### dotLottie Player

- **方式**：运行时库集成
- **用途**：通用 Lottie 动画播放器

#### Chromium（实验性集成）

- Chromium 社区有讨论将 ThorVG 作为 SVG 渲染备选后端（替代或补充现有 SVG 路径），利用其 CPU 和 GPU 多后端优势

---

## 3. 集成方式分类

| 集成模式 | 代表框架 | 技术特征 |
|----------|---------|----------|
| **系统级源码编译** | Tizen、OpenVela | OS 构建系统直接编译进基础库 |
| **Thirdparty 源码树集成** | Godot | 放入 `thirdparty/`，引擎构建系统编译 |
| **可选绘制后端 (feature flag)** | LVGL | 编译时开关启用，替换绘制路径 |
| **git submodule + FFI 绑定** | Flutter | submodule 拉源码 → NDK 编译 .so → ffigen 生成绑定 |
| **UPM Package + 脚本编译** | Unity | Python 脚本交叉编译 → C# API 封装 |
| **Swift Package + C API 桥接** | Canva iOS | 封装 `thorvg_capi.h` → 缓冲区共享 Metal |
| **ESP-IDF 组件系统** | ESP32 | 官方组件注册表，针对 MCU 架构编译 |
| **WebAssembly / npm** | Lottie Creator、ThorVG View | Emscripten 编译 WASM → JS 加载 |
| **动态链接库** | ArcBrush、Flux Audio 等 | 标准 .so/.dll/.dylib 链接 |

---

## 4. 为何选择 ThorVG（替代方案对比）

### 4.1 量化对比

| 维度 | ThorVG | Skia | librsvg | nanosvg | Cairo |
|------|--------|------|---------|---------|-------|
| 核心二进制 | **~170 KB** | 3~5 MB+ | 500 KB+ | ~60 KB (仅头文件) | 1 MB+ |
| CPU 性能 (vs ThorVG) | **1x** | 0.43x | — | 仅解析，无渲染 | 0.5~0.7x |
| 外部依赖 | **零** | zlib, libpng, libjpeg 等 | Cairo, glib | 零 | 多个 |
| Lottie 动画 | **完整支持** | 部分 | 不支持 | 不支持 | 不支持 |
| 渲染后端 | CPU/GL/WebGL/WebGPU | CPU/GL/Metal/Vulkan | Cairo (CPU) | 无 | CPU/GL |
| 线程池 | **支持** (四类任务池) | 支持 | 不支持 | 不支持 | 不支持 |
| 脏区追踪/部分渲染 | **支持** | 有限 | 不支持 | 不支持 | 不支持 |
| 嵌入式适用 | **已验证** (ESP32) | 困难 | 不可能 | 仅解析 | 困难 |
| 许可证 | MIT | BSD | LGPL | Zlib | LGPL/MPL |

### 4.2 决策驱动因素

1. **极致轻量**：170 KB 核心 + 零依赖 → Godot 和 LVGL 选型的核心理由
2. **CPU 性能领先**：M2 Pro 上比 Skia 平均快 2.3x，几何密集型场景优势更大
3. **Lottie 动画**：业界最完整开源实现 → Flutter、Unity、Canva、dotLottie 集成均围绕 Lottie
4. **四后端统一 API**：CPU/GL/WebGL/WebGPU 跨平台一致体验，WebGPU 在 Web 生态领先
5. **MIT 许可**：商业友好，无 LGPL 传染风险（librsvg/Cairo 在此受限）
6. **三星生态驱动**：Tizen 智能电视/手表/家电千万级设备预装，生产验证充分
7. **活跃维护**：Linux 基金会项目，4,600+ 次提交（截至 2026.08），Discord + GitHub 社区活跃

---

## 5. ThorVG 在 3D 渲染管线中的角色

### 5.1 核心定位

ThorVG 是**纯 2D 矢量引擎**，原生不支持：
- 3D 几何体（顶点 / Mesh / 三角面）
- 3D 空间变换（MVP 矩阵）
- 深度缓冲（Z-Buffer）
- 3D 光照模型（Phong / PBR）
- 3D 摄像机（投影 / FOV）

### 5.2 实际角色

| 3D 框架 | ThorVG 的角色 |
|---------|-------------|
| Godot | 2D 矢量 UI / HUD；SVG 导入 → 纹理 → 3D Viewport 叠加 |
| Tizen / DALi | 2D UI 叠加层；DALi 处理 3D 场景，ThorVG 处理 2D 界面 |
| Unity | Lottie 动画 → 纹理 → 3D 材质贴图；SVG → Sprite → 3D UI |
| Flutter | Lottie 动画组件（纯 2D 框架中的动画部分） |

### 5.3 2D/3D 混合的四种架构模式

#### 方案 A：纹理烘焙（当前推荐）

```
[3D Scene] → [Offscreen RenderPass + depth] → [Texture2D]
                                                     ↓
[2D Shape/Scene] → [2D RenderPass] ← [renderImage(texture)]
```

- 零改动零风险
- 额外一次纹理复制开销

#### 方案 B：独立 3D Pass + 合成

```
preRender(): 2D Pass (CLEAR color) → 2D draws
             3D Pass (LOAD color, CLEAR depth) → 3D draws (depth test ON)
```

- 无纹理复制，同一帧内完成
- 2D 始终在 3D 之上

#### 方案 C：统一深度管线 (2D-in-3D)

- 单一 RenderPass + 深度缓冲，2D/3D 正确遮挡
- 需解决 painter's algorithm 与 depth test 冲突

#### 方案 D：完整 ECS + Frame Graph 重构

- 不推荐，超出 ThorVG 范围

### 5.4 GPU 抽象层预留扩展点

ThorVG Vulkan 后端已在 GPU 抽象层预留 3D 扩展结构，虽未实现：
- `GpuTextureFormat::Depth32Float` — 深度格式
- `GpuDepthStencilState` — 深度/模板状态
- `GpuRenderPipelineDesc::depthStencil` — Pipeline 深度描述符
- `GpuRenderPassDepthStencilAttachment` — RenderPass 深度附件
- `GpuVertexFormat::Float32x3/Float32x4` — 3D 顶点格式
- Compute Pipeline 接口骨架

---

## 6. 结论

ThorVG 被从 MCU (ESP32) 到游戏引擎 (Godot/Unity)、移动框架 (Flutter)、操作系统 (Tizen) 的全谱系平台集成。集成模式从系统级源码编译到插件化 Package 均有覆盖。

选型的核心驱动力：极致轻量 (170 KB / 零依赖)、CPU 性能领先 (2.3x vs Skia)、业界领先的 Lottie 支持、MIT 许可证。

在 3D 渲染管线中，ThorVG 定位于 2D 矢量辅助渲染（UI / HUD / 动画叠加），3D 部分由各框架自身渲染管线负责；2D/3D 混合主流方案为纹理烘焙或独立 RenderPass 叠加。

> 本文档基于以下来源：ThorVG 官方 GitHub、ThorVG 官网、Canva 技术博客、Flutter/Unity ThorVG 插件仓库、以及本地项目 `docs/` 下的现有调研报告。
