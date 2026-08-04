# 调研报告 — ThorVG 是否适合 3D 游戏场景

**日期**：2026-08-01  
**状态**：✅ 已解决

## 核心结论

**ThorVG 不适合 3D 游戏场景的 3D 渲染。** 它是纯 2D 矢量图形引擎。但在 3D 游戏的 **2D 辅助场景**（UI/HUD/菜单/动画叠加层）中有极高价值。

## 证据

### P0 来源（官方一手）

1. **官方 About 页面**: 原语列表全部是 2D——矩形、圆形、路径、文字、模糊/阴影，无任何 3D 图元
2. **GitHub README**: 定位为 "vector graphics engine"，非 3D 引擎
3. **Godot 集成**: Godot 将 ThorVG 用作 "vector-based UI and assets"，3D 场景由 Vulkan/OpenGL 管线独立完成

### P1 来源（权威二手）

4. **第三方报道**: 多个来源一致确认 "2D矢量图形渲染引擎"

## ThorVG 在 3D 游戏中的实际可应用场景

| ✅ 极佳 | ❌ 不适合 |
|:---|:---|
| 2D UI/HUD 渲染 | 3D 角色/场景渲染 |
| Lottie 动画菜单/过场 | 3D 粒子特效 |
| 游戏内 2D 面板/对话框 | 3D 地形/物理 |

## 关键边界

- ThorVG 的部分渲染在"快节奏游戏"中收益很小
- Thor Janitor 证明可以跑 "数万 2D 对象 120+ FPS"（纯 2D）
- SVG Tiny 1.2 规范不含动画/交互能力

## 来源

- ThorVG 官方: https://www.thorvg.org/about
- ThorVG GitHub: https://github.com/thorvg/thorvg
- 本地项目: `E:\AI\highperformance\drawengine\thorvg-v2\README.md`
