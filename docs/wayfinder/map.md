# wayfinder:map — 图文设计即开发平台可行性研究

## Destination

一份基于ThorVG的"图文设计即开发"可视化平台**可行性研究报告**。全面覆盖：拖拽式可视化编辑、GPU着色器可视化编程、热插拔组件架构、AI与TRAE深度融合（自动化获取用户操作并反馈）。面向个人技术探索，输出详细技术方案对比、优缺点分析、工作量估算和技术难点。

## Notes

- **领域**：矢量图形引擎、GPU着色器编程、可视化编辑器、插件架构、AI辅助开发
- **技能**：每会话应加载 `research-guide`、`domain-modeling`
- **当前项目**：ThorVG v1.0.0，C++14，Meson构建，支持OpenGL/WebGPU渲染，已有100+ Shader变体
- **AI深度方向**：TRAE平台集成，读取用户操作上下文，自动化获取并提供反馈
- **报告语言**：中文

## Decisions so far

- [ThorVG GPU渲染管线与Shader扩展点分析](tickets/001-thorvg-gpu-shader-analysis.md) — ThorVG有108个Shader变体，扩展点清晰但GL/WG双后端需独立维护，无运行时热重载，多Pass效果扩展侵入性高，推荐自研轻量Shader编译器层
- [可视化Shader编辑器生态调研](tickets/002-shader-editor-ecosystem.md) — 现有方案均深度绑定各自引擎，推荐自研方案；UI框架推荐imgui-node-editor（蓝图级功能）；代码生成采用Compile()虚函数+双后端生成器；Shader编辑器核心开发5阶段约8-13周
- [TRAE平台扩展能力与AI集成调研](tickets/003-trae-ai-integration.md) — TRAE提供Skills+MCP+Plugins+Memory四层扩展；推荐创建项目Skill+自定义MCP Server实现"操作→理解→建议"闭环；MCP仅支持stdio；AI幻觉风险需通过MCP提供真实数据源缓解
- [热插拔组件架构模式调研](tickets/004-hotplug-architecture.md) — 推荐虚接口+工厂模式+轻量EventBus；与ThorVG现有Loader体系一致，最小改动；跨平台动态加载抽象~150行；完整PluginManager~1750行；关键风险是ABI兼容性
- [拖拽式可视化编辑器框架调研](tickets/005-dragdrop-editor-framework.md) — 推荐imgui-node-editor+ThorVG原生集成；ImGui主导渲染管线，ThorVG输出到GPU纹理；需修改ThorVG 4处（部分更新、纹理导出、FBO支持）；分5阶段约6-11周；不推荐Web混合方案
- [平台核心工作流定义](tickets/006-core-workflow-definition.md) — 双模式切换（画布+节点图，数据互通）；三种拖拽（拼装+属性绑定+拖拽触发）；三种输出（图片/视频+代码+组件包）；热插拔=代码即组件（元数据注释+GLSL/JSON混合格式）；四种典型场景（海报设计/Shader编写/自定义组件/搭建管线）
- [AI交互模式与TRAE深度融合设计](tickets/007-ai-interaction-design.md) — 全场景介入（选中提示+序列预测+错误诊断+自然语言+对话）；混合反馈（轻量浮层+对话面板）；三级介入深度可配置（顾问/半自动/全自动）；TRAE集成通过本地MCP Server暴露平台上下文API

## Not yet specified

- **原型验证方案**：依赖所有调研结论汇总后的综合评估

## Out of scope

<!-- 空——暂无被排除的工作 -->