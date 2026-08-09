# ThorVG 集成 3D 渲染管线可行性分析

> 生成日期: 2026-08-06
> 基于代码分析: ThorVG-v2 Vulkan 后端 (src/renderer/gpu_engine/vk/)
> 参考产业案例: Skia, Godot, Pathfinder, Rive, Android HWComposer, Unity SRP

---

## 1. 当前 2D 管线架构回顾

### 1.1 数据流全景

```
Canvas::update()
  └─> Scene → Paint::update(renderer, matrix, clips, opacity, flag)
       └─> ShapeImpl::update()
            └─> RenderMethod::prepare(RenderShape, ...)   [tvgRender.h:606]
                 └─> VkRenderer::prepare()                [tvgVkRenderer.cpp:396]
                      ├─ 路径三角剖分 (triangle-fan) → CPU 计算 world-space 顶点
                      ├─ World → NDC 转换: ndcX = (wx / W) * 2 - 1, ndcY = 1 - (wy / H) * 2
                      ├─ 生成 VkRenderDataShape {vertices, indices, uniformBuffer, fill}
                      └─ 三级缓存: mRenderDataCache / mVertexCache / mBindGroupCache

Canvas::draw()
  └─> RenderMethod::preRender()                           [tvgVkRenderer.cpp:832]
       ├─ double-buffered: waitSubmit() 等待上一帧
       ├─ Image layout transition: UNDEFINED/PRESENT_SRC → COLOR_ATTACHMENT_OPTIMAL
       └─ beginRenderPass() — 单一动态 RenderPass (VK_KHR_dynamic_rendering)

       └─> Scene::render(renderer)
            └─> ShapeImpl::render() → renderer->renderShape(rd)  [tvgVkRenderer.cpp:919]
                 ├─ bind pipeline (solid/linear/radial/texture)
                 ├─ bind descriptor set + vertex/index buffer
                 └─ drawIndexed(indexCount, 1, 0, 0, 0)

  └─> RenderMethod::postRender()                          [tvgVkRenderer.cpp:979]
       ├─ endRenderPass()
       └─ Layout transition: COLOR_ATTACHMENT → PRESENT_SRC_KHR

Canvas::sync()
  └─> RenderMethod::sync() → mDevice->submit() → mFrameSubmitted = true
```

### 1.2 当前约束与限制

#### (A) 顶点格式 — 纯 2D

`vert_common.vert` 中顶点输入严格限定为 `float2 aPos + float2 aUV`，Z 硬编码为 0。顶点缓冲区布局固定为 `[float2 pos, float2 uv]` = 16 bytes/vertex，无法线/切向量槽位。

#### (B) 无深度缓冲 / 无深度测试

- `beginRenderPass()` 仅 `colorAttachmentCount=1`，`pDepthAttachment=nullptr`
- 所有 pipeline 创建时无 `VkPipelineDepthStencilStateCreateInfo`
- 虽 `GpuTextureFormat::Depth32Float` 和 `GpuDepthStencilState` 已在抽象层定义，但 VK 后端从未使用

#### (C) 单 RenderPass, 4 个 Pipeline

4 个 pipeline (solid/linear/radial/texture) 全部用于 2D 填充，fragment shader 仅接受 `vec2 vUV` 输入，无 3D 空间信息。

#### (D) 变换在 CPU 侧展平为 2x3 仿射矩阵

不支持 4x4 透视投影，Scene/Sprite 层级变换递推被展平为单一 `Matrix transform`。

#### (E) 无面剔除，frontFace=CLOCKWISE

2D NDC 坐标系 Y 轴向上 (`ndcY = 1.0f - (wy * invH) * 2.0f`)，与 Vulkan 默认 Y 向下相反。

### 1.3 为 3D 预留的扩展点

| 扩展点 | 位置 | 说明 |
|--------|------|------|
| `GpuTextureFormat::Depth32Float` | `tvgGpuDevice.h:93` | 深度格式已定义，VK 映射已实现 |
| `GpuDepthStencilState` | `tvgGpuDevice.h:252-260` | 完整的深度/模板状态结构 |
| `GpuRenderPipelineDesc::depthStencil` | `tvgGpuDevice.h:290` | Pipeline 描述符已预留 |
| `GpuRenderPassDepthStencilAttachment` | `tvgGpuDevice.h:351-357` | RenderPass 深度附件已定义 |
| `GpuVertexFormat::Float32x3/Float32x4` | `tvgGpuDevice.h:178-179` | 3D 顶点格式已定义 |
| VulkanDevice native handles | `tvgVkDevice.h:203-207` | 允许外部持有 VkInstance/Device/Queue |
| Compute pipeline 接口 | `tvgGpuDevice.h:398` | 计算管线骨架已就绪 |

**小结**：GPU 抽象层在设计时保留了 3D 的可能性，但当前 VK 后端实现完全忽略这些扩展点。

---

## 2. 3D 需求场景定义

| 层级 | 需求 | 不做 |
|------|------|------|
| **2.5D** | 透视投影、Z 排序精灵、视差滚动 | 真实 3D 网格、光照 |
| **中等 3D** | 简单几何体、3D 变换、深度缓冲、与 2D 混合 | PBR 材质、阴影 |
| **完整 3D** | Mesh / 材质 / 光照 / Shadow | **不在 ThorVG 范围内** |

---

## 3. 候选技术方案

### 3.1 方案 A: 纹理烘焙 + 2D 管线（最轻量）

**核心**：3D 内容渲染到离屏纹理 → 作为 `Picture`/`renderImage()` 插入 2D 管线。

```
[3D Scene] → [Offscreen 3D RenderPass + depth] → [Texture2D]
                                                       ↓
[2D Shape/Scene] → [2D RenderPass (current)] ← [renderImage(texture)]
```

**ThorVG 侧改动**：零。`VulkanDevice` 已暴露 native handles，外部 `Vk3DHelper` 完全独立。

- 优点：零侵入、零回归风险、可复用 VulkanDevice 资源管理
- 缺点：额外纹理复制开销、无像素级 2D/3D 混合遮挡

### 3.2 方案 B: 独立 3D Pass + 合成

**核心**：`preRender()` 后增加独立 3D RenderPass，共享 swapchain color attachment。

```
preRender(): 2D Pass (CLEAR color, no depth) → 2D draws
             3D Pass (LOAD color, CLEAR depth) → 3D draws (depth test ON)
postRender(): layout transition → PRESENT_SRC
```

**改动**：新增 `renderMesh(RenderData)` + `VkRenderDataMesh` + 3D pipeline，`preRender()` 增加第二个 RenderPass。

- 优点：无纹理复制、同 frame 完成
- 缺点：2D 始终在 3D 之上、多 RenderPass 增加 DRAM 带宽

### 3.3 方案 C: 统一深度管线（2D-in-3D）

**核心**：单一 RenderPass + depth attachment。所有绘制共享深度缓冲，2D Z 值可配置。

```
[Unified RenderPass: color + depth]
  [3D Mesh, depthWrite=true, depthCompare=LESS, Z=from_MVP]
  [2D Shape, depthWrite=true, depthCompare=LESS, Z=configurable]
```

**改动**：vertex shader 升级 `float3 aPos`、所有 pipeline 增加 depthStencil state、`preRender()` 增加 depth attachment、vertex stride 从 16→20 bytes。

- 优点：正确遮挡、单 RenderPass 高效
- 缺点：painter's algorithm 与 depth test 语义冲突、需 CPU 侧 Z 排序

### 3.4 方案 D: 完整 ECS + Frame Graph 重构

推翻 `RenderMethod` 接口，引入 ECS 架构和 RenderGraph。**不推荐，不深入分析**。

### 方案对比总览

| 维度 | 方案 A | 方案 B | 方案 C | 方案 D |
|------|--------|--------|--------|--------|
| 侵入性 | 零 | 低 | 中 | 极高 |
| 工作量 | 3-5 天 | 10-15 天 | 20-30 天 | 60-90 天 |
| 2D/3D 遮挡 | 无 | 无 | 有 | 有 |
| 性能开销 | 中等 | 中低 | 低 | 不确定 |
| 着色器改动 | 无 | +2 shader | 改所有 vertex shader | 重写 |
| API 改动 | 无 | 可选新增 | 新增 zDepth() | 重写 |
| 推荐度 | **强烈推荐** | **推荐** | **条件推荐** | 不推荐 |

---

## 4. 各方案纵深分析

### 4.1 方案 A 详细设计

利用 `VulkanDevice` 暴露的 native handles (`tvgVkDevice.h:203-207`)：

```cpp
// 新增 tvgVk3dHelper.h
class Vk3dHelper {
    VulkanDevice* mDevice;
    GpuTexture* mDepthTex;
    GpuTexture* mOutputTex;  // 离屏渲染目标
    std::vector<GpuRenderPipeline*> mPipelines;

    void loadMesh(const float* vertices, size_t vSize, const uint32_t* indices, size_t iSize);
    void renderToTexture();
};
```

外部使用模式：`vkCanvas->getVulkanDevice()` → `Vk3dHelper` 创建离屏 3D Pass → 输出 Texture → `canvas->add(picture)` 渲染。

### 4.2 方案 B/C 关键 Vulkan 改动

**Depth attachment 创建**：

```cpp
VkRenderingAttachmentInfoKHR depthAttach{};
depthAttach.imageView = mDepthTexture->imageView;
depthAttach.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
depthAttach.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
depthAttach.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
depthAttach.clearValue.depthStencil = {1.0f, 0};
renderingInfo.pDepthAttachment = &depthAttach;
```

**Pipeline Depth/Stencil state**：

```cpp
VkPipelineDepthStencilStateCreateInfo depthStencil{};
depthStencil.depthTestEnable = VK_TRUE;
depthStencil.depthWriteEnable = VK_TRUE;
depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
```

### 4.3 方案 C 的 Painter's Algorithm vs Depth Test 冲突

关键问题：ThorVG 当前按 painter's algorithm 顺序（添加顺序 = 绘制顺序）遍历子节点；如果先绘制前方形状 (Z=0.9) 再绘制后方形状 (Z=0.1)，后者被 depth test 剔除。

**解决策略**：
- **2D 形状使用 `VK_COMPARE_OP_ALWAYS` + `depthWrite=false`** — 穿透模式，不参与深度竞争
- **仅 3D 对象使用真正的深度测试**
- 2D 精灵（带 Z 值的）在 CPU 侧按 depth 排序后再绘制

---

## 5. 参考实现对比

### 5.1 行业 2D+3D 混合模式

| 引擎/库 | 3D 策略 | 对应方案 |
|---------|---------|---------|
| Android Skia + GL | 独立 2D/3D, HWComposer 合成 | A |
| Godot | Viewport 嵌套, 2D-in-3D | B |
| Pathfinder 3 | 统一 depth buffer | C |
| Rive | 2D core + texture projection | A |
| NanoVG | 无原生 3D, 用户自行集成 | A |

### 5.2 通用架构模式

**模式 1 — 离屏合成**：Android Skia 渲染到 GraphicBuffer，OpenGL ES 渲染到另一 buffer，SurfaceFlinger 合成。ThorVG 的 `target()` 已支持外部纹理输入，方案 A 直接利用。

**模式 2 — 独立 Pass 叠加**：Godot 的 `SubViewport` — 2D/3D 各自渲染，父 Viewport 中叠加。对应方案 B。

**模式 3 — Unity SRP RenderGraph**：声明式 Pass 依赖图。对 ThorVG 过于重量级。

### 5.3 Pathfinder 3 的借鉴意义

Pathfinder 将矢量图形三角剖分后携带深度信息，使用统一深度缓冲做遮挡计算。Compute shader 算 coverage → 结果作为 texture 在 3D pass 中采样。这个 compute-then-composite 模式可作为方案 C 的参考实现。

---

## 6. 推荐路径与分阶段实施

### 6.1 阶段 1: 最小可行 3D — 方案 A（立即）

**零改动现有代码**。创建 `tvgVk3dHelper` 封装离屏 3D 渲染，通过 `renderImage()` 接入 2D 管线。

适用场景：Lottie 3D 图层、视差效果、3D 图标叠加。

### 6.2 阶段 2: 中等 3D — 方案 B（短期，验证需求后）

修改 `preRender()` 流程支持双 RenderPass，新增 3D mesh pipeline 和对应数据结构。

适用场景：需要避免纹理拷贝、同帧 2D+3D 混合。

### 6.3 阶段 3: 完整深度 — 方案 C 有限版（中期，需明确需求）

统一 color+depth RenderPass，vertex shader 升级为 float3。2D 形状默认 Z=0 且 `depthWrite=false`，3D 对象启用深度测试。

适用场景：需要 2D/3D 正确遮挡的高级 UI。

### 6.4 何时不推进 3D

如果你的项目需要完整 3D 场景（PBR、骨骼动画、阴影、物理），直接使用 Godot/Unity/Filament 等专用 3D 引擎。ThorVG 的 3D 支持应限制在"增强 2D 表现力"范围内。

---

## 7. 结论

**核心判断**：ThorVG VK 后端在 GPU 抽象层已预留了深度格式、深度状态、3D 顶点格式等几乎所有扩展点，但管线实现层面仍严格绑定 2D。从方案 A（纹理烘焙）起步是最务实的选择——零改动、零风险、可验证需求成熟度。

| 阶段 | 方案 | 工作量 | 适用场景 |
|------|------|--------|---------|
| 立即 | A | 3-5 天 | 所有 3D 叠加效果 |
| 短期 | B | 10-15 天 | 无纹理拷贝的高性能场景 |
| 中期 | C（有限） | 20-30 天 | 2D/3D 深度遮挡 |
| 不做 | D | — | 超出 ThorVG 范围 |

**关键风险控制**：方案 C 中 painter's algorithm 与 depth test 冲突，建议采用"2D 穿透 (ALWAYS+depthWrite=false) + 3D 深度测试"策略规避问题。

---

## 参考文献

1. ThorVG Vk 渲染器源码: tvgVkRenderer.cpp/h, tvgVkDevice.cpp/h, tvgGpuDevice.h, tvgGpuRenderPass.h, tvgRender.h
2. Android Skia + SurfaceFlinger 合成架构 — Android Graphics 文档
3. Godot Viewport & SubViewport 2D-in-3D — Godot 引擎文档
4. Pathfinder 3 GPU 矢量渲染架构 — GitHub pcwalton/pathfinder
5. Rive Renderer 跨平台 GPU 渲染 — rive.app 官方文档
6. Vulkan Specification — VK_KHR_dynamic_rendering, depth/stencil state, vertex input
