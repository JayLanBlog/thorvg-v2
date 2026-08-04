# wayfinder:research — ThorVG GPU渲染管线与Shader扩展点分析

**Parent**: [图文设计即开发平台可行性研究](../map.md)
**Labels**: `wayfinder:research`
**Status**: closed
**Assignee**: agent
**Resolution**: [调研结论](../research/research-001-summary.md)

## Question

ThorVG现有的GPU渲染管线（OpenGL/GLES + WebGPU）的Shader体系架构是怎样的？存在哪些扩展点可以注入自定义Shader？性能边界在哪里？具体需要回答：

1. ThorVG的GL和WG Shader编译/链接/管理流程（`GlProgram`、`GlShader`、`WgPipelines`）的完整链路
2. 现有Shader变体的分类体系（混合模式、遮罩、后处理效果）和注册机制
3. 如果要新增一个自定义后处理效果Shader，需要修改哪些代码路径？最小侵入方案是什么？
4. GPU渲染的性能瓶颈分析——哪个环节最耗时？Tessellation还是Shader执行？
5. ThorVG的Scene效果链（GaussianBlur→DropShadow→Fill→Tint→Tritone）的实现机制和扩展点
6. WebGPU后端的成熟度——是否可以用于生产？与GL后端的差距在哪里？