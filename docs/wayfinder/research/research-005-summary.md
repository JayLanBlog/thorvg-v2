# 调研结论 — 拖拽式可视化编辑器框架调研

**状态**：✅ 已解决

## 核心发现

### 最终推荐：imgui-node-editor + ThorVG 原生集成

### UI框架推荐排名
| 方案 | 推荐度 | 理由 |
|------|--------|------|
| imgui-node-editor | ⭐⭐⭐⭐⭐ | 蓝图级功能，Canvas系统，与ThorVG GPU后端兼容 |
| imnodes | ⭐⭐⭐ | 轻量但需自建大量功能 |
| QtNodes | ⭐⭐ | Qt依赖过重，渲染管线冲突 |
| Web混合方案 | ⭐ | 体积大、延迟高、GPU纹理合成复杂 |

### 架构设计
```
节点列表 + 节点编辑器画布 + 属性面板
    ↓
ThorVG实时预览（Canvas→GPU纹理→ImGui::Image()）
    ↓
数据层：NodeGraph + Command模式Undo/Redo + JSON序列化
    ↓
渲染后端：OpenGL 4.3+ / WebGPU
```

### 需要修改ThorVG的部分
| 修改项 | 优先级 | 工作量 |
|--------|--------|--------|
| Canvas::update()支持部分更新 | 高 | 1-2天 |
| 暴露damage/partial接口 | 高 | 0.5天 |
| 渲染到ImGui纹理 | 中 | 2-3天 |
| 添加FBO/RT支持 | 中 | 1-2天 |

### 分阶段实施
| 阶段 | 预计 |
|------|------|
| Phase 1: imgui-node-editor集成+基础节点 | 1-2周 |
| Phase 2: 数据模型+Undo/Redo+序列化 | 1-2周 |
| Phase 3: ThorVG实时预览 | 2-3周 |
| Phase 4: 增量渲染优化 | 1-2周 |
| Phase 5: 属性面板+高级交互 | 1-2周 |
| **总计** | **6-11周** |

### 关键技术决策
1. UI：imgui-node-editor（已在票据002确认）
2. 数据模型：属性图 + Command模式Undo/Redo
3. 序列化：JSON为主
4. 渲染集成：ImGui主导管线，ThorVG输出到纹理
5. 不推荐Web混合方案

完整报告见同级目录下的 `research-005-dragdrop-editor-framework.md`