# Dawn 的 Vulkan 后端能力与成熟度

标签: `wayfinder:research` `status:resolved`

父级: [GPU 抽象层与 Vulkan 后端架构设计](map-gpu-abstraction-layer.md)

## Question

调研 Dawn 作为 Vulkan 后端的实际可用性和成熟度。

## Resolution

### 1. 各平台成熟度

| 平台 | 状态 | 结论 |
|------|------|------|
| **Linux** | Supported（首发，CTS 通过率高） | ThorVG 桌面 Linux 可用 |
| **ChromeOS** | Supported（首发） | |
| **Android** | **Work in progress** | 关键风险点，受驱动碎片化制约 |
| **Windows** | Best effort（D3D12 首发） | 不建议 Vulkan 为主 |
| **macOS** | Best effort（需 MoltenVK） | 不建议 Vulkan 为主 |

### 2. CTS 通过率

- Linux/ChromeOS: 与 D3D12/Metal 同级别，高通过率
- Android: Vulkan 后端相关的抑制项占 CTS `expectations.txt` 中的显著比例；Adreno/Mali 驱动 bug 导致广泛抑制项
- Chromium WebView 模式下 Android CTS 测试需 4 小时以上，覆盖深度良好

### 3. Android GPU 兼容性

- **Adreno (Qualcomm)**: 驱动质量相对最好（游戏适配驱动），但有已知 bug（DEF CON 32 披露 9+ 漏洞）
- **Mali (ARM)**: 碎片化最严重，驱动问题多，修复慢
- **Pixel (Google Tensor)**: 最好，Google 自家芯片+驱动优化，Vulkan 1.4 已推送
- Google 已将 Vulkan 确立为 Android 官方图形 API（2025 GDC），Android 16 强制要求 Vulkan 1.4

### 4. 2D 矢量渲染性能

- Vulkan PSO 机制提供近乎零开销的 Draw Call（数万/帧）
- Compute Shader 在 Vulkan 上有原生且稳定的支持
- Dawn 的抽象层引入验证和状态跟踪开销，但在合理范围
- **推荐**: 纹素化放 Compute Shader + Render Bundle 批量录制

### 5. 最低要求与设备覆盖率

- Vulkan 最低版本: 1.1
- 必需特性: `depthBiasClamp`, `fragmentStoresAndAtomics`, `fullDrawIndexUint32`, `imageCubeArray`, `independentBlend`, `sampleRateShading`
- Android 设备覆盖率: API 层面 ~90%（Android 9.0+），但**驱动质量是真正瓶颈**

### 对 ADR 的关键影响

1. **Android Vulkan WIP 状态是最大风险** → ADR 必须包含 GLES 回退策略
2. **Dawn Vulkan 后端在 Linux 上已生产可用** → 桌面端优先级高
3. Android 16 强制 Vulkan 1.4 将逐步改善驱动质量 → 长期利好
4. 抽象层设计需兼容 Vulkan 1.1 作为最低要求，不应假设 1.3/1.4 特性
