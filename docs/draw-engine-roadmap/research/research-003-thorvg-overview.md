# 调研报告 — ThorVG 矢量图形引擎深度解析

**日期**：2026-08-01  
**状态**：✅ 已完成  
**基于**：`E:\AI\highperformance\drawengine\thorvg-v2\` 源码 + 官方 README + thorvg.org

## 一、ThorVG 概览

- **全称**: Thor Vector Graphics
- **定位**: 生产级轻量 2D 矢量图形引擎
- **语言**: C++14
- **许可**: MIT
- **核心体积**: ~170KB
- **CPU 性能**: Apple M2 Pro 上对 Skia 平均快 2.3x
- **维护方**: Linux 基金会项目，三星主导

## 二、五层架构

```
API 层           → tvg::Shape, tvg::Canvas, tvg::Scene
Loader/Saver 层  → SVG解析(Lottie动画)，零依赖静态loader
核心渲染层       → 保留模式场景图(Paint Tree)
引擎层           → 线程池 + 部分渲染(Dirty Region)
渲染后端层       → CPU/SIMD, OpenGL/ES, WebGL, WebGPU
```

## 三、八大性能关键技术

1. **保留模式 + 脏区追踪**：帧间只重绘变化区域，静态背景零开销
2. **线程池任务调度**：编码/解码/更新/渲染四类任务并行
3. **CPU SIMD 光栅化**：SSE/AVX/NEON 加速，SwEngine 主战场
4. **零外部依赖**：PNG/JPG/WebP loader 内置源码
5. **核心 170KB**：裁剪到极致可 ~170KB（仅 SVG，无线程）
6. **四渲染后端**：CPU/SIMD + OpenGL/ES + WebGL + WebGPU
7. **108 个 Shader 变体懒初始化**：首次使用动态编译
8. **Canva 验证**：iOS Lottie 渲染快 80%，内存低 70%

## 四、ThorVG 没有的 3D 能力

| 3D 能力 | 支持？ |
|:---|:---:|
| 3D 几何体（顶点/Mesh/三角面） | ❌ |
| 3D 空间变换（MVP 矩阵） | ❌ |
| 深度缓冲（Z-Buffer） | ❌ |
| 3D 光照模型（Phong/PBR） | ❌ |
| 3D 摄像机（投影/FOV） | ❌ |

**结论**：ThorVG 是纯 2D 引擎，3D 场景需外部框架配合。

## 五、ThorVG 生产用户

| 用户 | 场景 |
|:---|:---|
| Canva | iOS Lottie 渲染 |
| Godot Engine | 2D 矢量 UI 和资源 |
| Samsung Tizen | 系统图形后端 |
| LVGL | 嵌入式矢量图形 |
| SEGGER | 嵌入式 GUI GPU 驱动 |
| ESP32 | MCU 级矢量渲染 |

## 六、关键参考

- 官方: https://www.thorvg.org/about ✅
- GitHub: https://github.com/thorvg/thorvg ✅
- 本地项目: `E:\AI\highperformance\drawengine\thorvg-v2\` ✅
