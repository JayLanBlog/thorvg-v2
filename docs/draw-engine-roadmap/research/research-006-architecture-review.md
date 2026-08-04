# 方案审查报告 — ThorVG + bgfx + GPU Compute 混合架构

**日期**：2026-08-01  
**状态**：✅ 已完成  
**审查范围**：极-致单路径、GPU Resident 场景、替代 3D 库、VkRenderer 规避、Apple 统一、WebGPU 对比、先例

## 一、现有方案评分：B+

"ThorVG + bgfx + GPU Compute 一一映射" 方案在工程上是正确的平衡点。

## 二、关键发现

### 发现一：VkRenderer 可能不需要写

| 规避方案 | 可行性 | 推荐度 |
|:---|:---:|:---:|
| **放弃 VkRenderer，全平台走 ThorVG WebGPU 后端** | ✅ | ⭐⭐⭐⭐⭐ |
| ANGLE (GLES→Vulkan 翻译) | ⚠️ | ⭐⭐ |
| Zink (GL→Vulkan) | ❌ (50MB+ Mesa) | ⭐ |

ThorVG 已有基于 Dawn 的 WebGPU 后端。Dawn→Vulkan 在 Windows/Linux，Dawn→Metal 在 macOS。

### 发现二：DiligentEngine 作为 bgfx 升级路径

- 原生 Metal 后端（Apple 平台无 MoltenVK 性能损失）
- 统一 HLSL → SPIR-V/MSL 编译
- 内置 PBR、SSR、SSAO、Bloom、TAA
- Metal 后端在 macOS/iOS 需**商业许可**

### 发现三：Apple 平台长期风险

- MoltenVK macOS 最高 Vulkan 1.1（非 1.3）
- iOS storage buffer 限制更严
- 长期需 Metal 原生路径

### 发现四：最接近的生产级参考

Godot 引擎架构和方案几乎一致：
- Godot 3D 管线（Vulkan/GL）
- ThorVG 集成做 2D 矢量 UI
- GPUParticles2D/3D（Compute Shader）
- 效果器和 UI 层通过纹理合成

### 发现五：VkRenderer 可降到 8000-10000 行

- 以 WgRenderer 为模板（WebGPU 和 Vulkan 概念最近）
- 用 Vulkan-HPP 减少 ~30% 样板
- 复用 SwRenderer tessellation

## 三、修正后的路线图

| 阶段 | 时间 | 行动 |
|:---|:---|:---|
| **Phase 1** | 0-6 月 | ThorVG GlEngine + bgfx GL/Vulkan，GL Compute 粒子 |
| **Phase 2** | 6-18 月 | ThorVG→WebGPU(Dawn)，全平台统一 |
| **Phase 3** | 18+ 月 | DiligentEngine Metal 原生，GPU-Resident 形状 |

## 四、关键风险

| 风险 | 缓解 |
|:---|:---|
| ThorVG WgEngine 成熟度不足 | Phase 1 保留 GlEngine fallback |
| bgfx WebGPU 后端不稳定 | 直接 WebGPU Dawn API |
| Apple MoltenVK 限制 | Phase 2 验证 Dawn→Metal，Phase 3 考虑 DiligentEngine |
| 百万粒子低端 GPU | LOD 分级：点精灵→密度场 |

## 五、来源

- ThorVG: https://github.com/thorvg/thorvg
- bgfx: https://github.com/bkaradzic/bgfx
- DiligentEngine: https://github.com/DiligentGraphics/DiligentEngine
- sokol: https://github.com/floooh/sokol
- Filament: https://github.com/google/filament
- Dawn: https://dawn.googlesource.com/dawn
- MoltenVK: https://github.com/KhronosGroup/MoltenVK
- Godot: https://godotengine.org/
