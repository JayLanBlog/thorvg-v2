# 调研结论 — 可视化Shader编辑器生态调研

**状态**：✅ 已解决

## 核心发现

### 方案对比
| 方案 | 集成可行性 | 核心可借鉴点 |
|------|-----------|-------------|
| Unity Shader Graph | 不可行 | 拓扑排序+模板注入 |
| UE Material Editor | 不可行 | Compile()虚函数+后序遍历 |
| Blender Shader Nodes | 低 | Socket类型系统+节点组 |
| Godot VisualShader | 中 | generate_code()+节点分类 |
| Material Maker | 低 | 端口类型+实时预览 |
| SHADERed | 中 | glslang/SPIRV-Cross工具链 |

### UI框架推荐
| 框架 | 代码量 | 推荐度 | 理由 |
|------|--------|--------|------|
| **imgui-node-editor** | 中等 | ⭐⭐⭐ | 蓝图级功能，UE4风格，Canvas系统 |
| imnodes | 极小 | ⭐⭐ | 轻量快速原型 |
| QtNodes | 较大 | ⭐ | 需Qt依赖 |

### 推荐技术路线
采用**自研轻量级节点编辑器**：
```
imgui-node-editor (UI) → ShaderNode体系 (逻辑) → GLSL/WGSL双后端生成器 (代码) → ThorVG运行时
```

### 代码生成策略
**推荐混合方案**：Compile()虚函数 + 内联函数调用，每个节点生成GLSL/WGSL代码片段，最终注入Shader模板

### 分阶段工作量估算
| 阶段 | 内容 | 预计 |
|------|------|------|
| Phase 1 | 集成imgui-node-editor | 1-2周 |
| Phase 2 | ShaderNode基类+基础节点 | 2-3周 |
| Phase 3 | GLSL代码生成+实时预览 | 2-3周 |
| Phase 4 | WGSL代码生成+双后端 | 1-2周 |
| Phase 5 | 高级节点+优化 | 2-3周 |

完整报告见同级目录下的 `research-002-shader-editor-ecosystem.md`