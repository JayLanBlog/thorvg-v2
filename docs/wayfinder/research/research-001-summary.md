# 调研结论 — ThorVG GPU渲染管线与Shader扩展点分析

**状态**：✅ 已解决

## 核心发现

### Shader架构
- ThorVG有**108个Shader变体**（GL后端），采用三层架构：`GlShaderSrc`（GLSL源码）→ `GlShader`（编译）→ `GlProgram`（链接+Uniform管理）
- 混合Shader采用**懒初始化**——85个变体以nullptr占位，首次使用时动态拼接GLSL编译
- WebGPU后端采用WGSL，功能上与GL对等，但架构差异大（Pipeline预创建 vs 懒编译、1D纹理查梯度 vs UBO直传）

### 扩展点评级
| 扩展点 | 侵入性 | 涉及文件数 |
|--------|--------|-----------|
| 新增颜色变换效果 | 中 | ~6个 |
| 新增多Pass效果（如Bloom） | 高 | 需扩展RenderTarget管理 |
| 新增混合模式 | 低 | 仅需添加Shader函数 |
| 修改已有Shader参数 | 极低 | 仅改GLSL+Uniform结构体 |

### 关键瓶颈
- **GL/WG双后端Shader完全独立**，任何自定义效果需要双写GLSL+WGSL
- 所有Shader编译期确定，**无运行时热重载机制**
- 效果类型硬编码为枚举，**不支持运行时注册**
- 高斯模糊的内存带宽是主要性能瓶颈

### 与可视化Shader编辑器的匹配度
- 效果系统采用固定"输入纹理→输出纹理"模式，天然适合节点图表示：**高**
- 多Pass效果需要扩展：**中**
- 跨后端Shader：**低**（需要双写或转译层）
- Shader热重载：**低**（需要架构改造）

完整报告见同级目录下的 `research-001-thorvg-gpu-shader-analysis.md`