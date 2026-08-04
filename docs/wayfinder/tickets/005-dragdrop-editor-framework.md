# wayfinder:research — 拖拽式可视化编辑器框架调研

**Parent**: [图文设计即开发平台可行性研究](../map.md)
**Labels**: `wayfinder:research`
**Status**: closed
**Assignee**: agent
**Resolution**: [调研结论](../research/research-005-summary.md)

## Question

要实现"拖拽组件→实时预览→生成代码"的可视化编辑体验，有哪些成熟的UI框架和技术方案？如何在ThorVG的渲染能力之上构建交互层？具体需要回答：

1. 适合C++的GUI框架对比：Dear ImGui、Qt、RmlUi、Nuklear、Ultralight、Sciter等的节点编辑器支持
2. 基于Web技术的混合方案：React Flow、Node-RED、Rete.js + 内嵌浏览器(CEF/WebView2)的方案
3. ImGui的节点编辑器生态（imnodes、ImGui Node Editor等）的成熟度和扩展性
4. 拖拽交互的实现方案：如何在ThorVG的Canvas上叠加交互层？hit-testing、选择、拖拽、连接线绘制
5. 实时预览的方案：如何将编辑操作实时反映到ThorVG的渲染结果？增量渲染 vs 全量重绘
6. 可视化编辑器的数据模型：节点图、属性面板、历史记录（Undo/Redo）、序列化/反序列化
7. 各方案与ThorVG的集成难度评估——需要修改ThorVG哪些部分？