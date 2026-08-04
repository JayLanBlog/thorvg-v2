# wayfinder:research — 可视化Shader编辑器生态调研

**Parent**: [图文设计即开发平台可行性研究](../map.md)
**Labels**: `wayfinder:research`
**Status**: closed
**Assignee**: agent
**Resolution**: [调研结论](../research/research-002-summary.md)

## Question

现有的可视化Shader编辑器和节点式材质编辑器有哪些成熟方案？各自的设计模式、优缺点、是否适合作为ThorVG平台的技术参考？具体需要回答：

1. 主流节点式Shader编辑器调研：Unity Shader Graph、Unreal Material Editor、Blender Shader Nodes、Godot VisualShader、Material Maker、NodeBox等
2. 每个方案的节点系统设计模式（类型系统、连接验证、类型推导、实时预览机制）
3. 开源Shader编辑器方案（如Material Maker、ArmorPaint的节点系统）的技术架构和可复用性
4. 节点编辑器→GLSL/WGSL代码生成的现有方案和最佳实践
5. 适合嵌入C++应用的轻量级节点编辑器UI框架
6. 各方案与ThorVG的Shader体系（GLSL+WGSL双后端）的兼容性评估