# 调研报告 — 3D 轻量级渲染库对标

**日期**：2026-08-01  
**状态**：✅ 已完成

## 结论

和 ThorVG 精神最接近的 3D 框架：
- **bgfx**（首选）— 同一 OpenGL 上下文集成，Thor Janitor 已验证
- **sokol**（最轻）— STB 风格 C 库，哲学双胞胎
- **Google Filament**（完整 3D）— PBR 管线开箱即用
- **DiligentEngine**（中期升级备选）— 原生 Metal + 统一 HLSL

## 四候选对比

| | bgfx | sokol | Filament | DiligentEngine |
|:---|:---:|:---:|:---:|:---:|
| 语言/许可 | C++/BSD-2 | C/Zlib | C++17/Apache 2.0 | C++/Apache 2.0 |
| 后端 | D3D11/12, Metal, Vulkan, GL/GLES, WebGL, WebGPU, GNM(PS4) | GL3.3, GLES3, Metal, D3D11, WebGPU | OpenGL, Vulkan, Metal, WebGL | D3D11/12, Vulkan, Metal(native), GL/GLES, WebGPU |
| 和 ThorVG 同上下文 | ✅ OpenGL | ✅ OpenGL | FBO 纹理共享 | ✅ Vulkan/Metal |
| 生产验证 | 商业游戏 | Steam 游戏 | Google 内部+外部 | 多个商业产品 |
| ThorVG 精神匹配 | ⭐⭐⭐⭐ | ⭐⭐⭐⭐⭐ | ⭐⭐⭐ | ⭐⭐⭐⭐ |

## 推荐排名

1. **bgfx** — ThorVG GlEngine 同一 GL 上下文，零胶水代码
2. **sokol** — 最轻量，但缺少 Shader 编译器
3. **DiligentEngine** — Phase 2 备选（原生 Metal 性能）
4. **Filament** — 需完整 PBR 时考虑

## 关键发现

- bgfx 有完整 Vulkan 后端（一等公民）
- ThorVG 没有 VkRenderer，Vulkan 路径需要通过 WebGPU 间接
- DiligentEngine Metal 原生后端在 Apple 平台性能优于 MoltenVK
- sokol 和 ThorVG 共享同样的 "Bring Your Own Engine" 哲学
