# 调研报告 — 绘制画板引擎创意设计概念

**日期**：2026-08-01  
**状态**：✅ 已完成

## 一、主流绘制画板引擎

### 两大流派

| 流派 | 代表 | 核心技术 |
|:---|:---|:---|
| **手绘风 (Sketchy)** | Excalidraw | Rough.js 渲染引擎，随机扰动模拟手工绘制 |
| **精准矢量风** | tldraw, Fabric.js, Konva.js | 精确几何体，可缩放矢量图形 |

### 核心引擎对比

| 引擎 | 风格 | 布局 | 渲染层 | GitHub Stars | 适用场景 |
|:---|:---|:---|:---|:---:|:---|
| Excalidraw | 手绘 | 顶部工具栏+无限画布 | Canvas (Rough.js) | 93k+ | 白板协作/线框图 |
| tldraw | 现代扁平 | 浮动工具栏+可折叠侧边栏 | DOM + Canvas | 49k+ | 嵌入式 SDK |
| Fabric.js | 精准矢量 | 无预设 UI | Canvas (WebGL/2D) | 29k+ | 图形编辑器 |
| Konva.js | 精准 2D | Stage→Layer→Group | Canvas 2D | 11k+ | 交互式图形 |
| Rough.js | 纯手绘 | 无 UI | Canvas/SVG | 20k+ | 风格化渲染底层 |

### 布局模式总结

| 模式 | 代表 | 适用 |
|:---|:---|:---|
| 顶部工具栏 + 无限画布 | Excalidraw, diagrams.net | 最经典，适合白板 |
| 浮动工具栏 + 可折叠侧边栏 | tldraw, Miro | 现代协作工具 |
| 右侧属性面板 + 左侧图层面板 | draw.io, Figma | 专业编辑器 |
| 无预设 UI（纯引擎） | Fabric.js, Konva.js, Rough.js | 二次开发 |

## 二、关键设计概念

### Infinite Canvas（无限画布）
- 所有现代白板引擎的标配
- 支持平移缩放，画布大小无限制

### Hand-Drawn Style（手绘风格）
- Rough.js 提供 8 种填充样式（hachure/solid/zigzag/cross-hatch/dots/sunburst/dashed/zigzag-line）
- `roughness` 参数控制线条抖动，`bowing` 控制弯曲度

### 通用设计要素
- 暗色模式（tldraw、Excalidraw）
- 工具栏折叠/精简
- 浮动元素（缩放控件、协作头像、迷你地图）
- 手势导航（鼠标滚轮/双指缩放、拖拽平移）

## 三、参考资源链接（均已验证）

### 官方资源
- Excalidraw: https://excalidraw.com/ ✅
- Excalidraw GitHub: https://github.com/excalidraw/excalidraw ✅
- tldraw: https://tldraw.dev/ ✅
- tldraw GitHub: https://github.com/tldraw/tldraw ✅
- Rough.js: https://roughjs.com/ ✅
- Fabric.js: http://fabricjs.com/ ✅
- Konva.js: https://konvajs.org/ ✅
- Diagrams.net: https://www.diagrams.net/ ✅

### 中文参考
- tldraw vs Excalidraw vs React Flow 横评: 头条文章
- Fabric.js vs Konva.js vs Meta2d.js: 头条文章
- Excalidraw 手绘工具: 小众软件
- 印象笔记画板功能: 搜狐文章
