# wayfinder:research — 热插拔组件架构模式调研

**Parent**: [图文设计即开发平台可行性研究](../map.md)
**Labels**: `wayfinder:research`
**Status**: closed
**Assignee**: agent
**Resolution**: [调研结论](../research/research-004-summary.md)

## Question

如何从ThorVG现有的编译时静态模块化架构，演进到支持运行时热插拔的组件系统？有哪些成熟的插件架构模式可以参考？具体需要回答：

1. 主流插件架构模式对比：微内核+插件、事件总线、依赖注入、消息队列、COM组件模型
2. 动态库加载方案：各平台（Windows DLL、Linux .so、macOS .dylib）的符号导出和版本管理
3. C++中实现类型安全的插件接口的最佳实践（虚接口、类型擦除、std::function等）
4. 组件间通信方案：事件总线 vs 信号槽 vs RPC vs 共享内存，各自的延迟和吞吐量
5. 组件依赖管理：如何声明和解析组件间依赖？如何避免循环依赖？
6. 组件热加载/卸载的生命周期管理：如何安全地替换运行中的组件？
7. 最小依赖原则下的组件隔离方案：每个组件如何做到自包含？如何避免头文件污染？
8. 现有C++图形/游戏引擎的插件系统参考：Unreal的Module系统、Qt的Plugin系统、OSP Ray的插件架构