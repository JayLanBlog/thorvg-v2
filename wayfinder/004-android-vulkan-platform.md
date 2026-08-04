# Android Vulkan 平台适配

标签: `wayfinder:research` `status:resolved`

父级: [GPU 抽象层与 Vulkan 后端架构设计](map-gpu-abstraction-layer.md)

## Question

调研在 Android 平台上使用 Dawn + Vulkan 的集成方案和注意事项。

## Resolution

### 1. 构建方式

- wgpu-native 提供 Android 预编译 `.so`（v29.0.1.1, ~15MB per arch）：aarch64, armv7, x86_64, i686
- ThorVG 当前 CI 使用 NDK r21e，API Level 21，推荐升级至 NDK r25c+
- 集成方式：meson `dependency('wgpu_native')` + pkg-config（无预装则手动指定 include/lib 路径）
- **ThorVG 当前 CI 不编译 wg engine**（`engines="cpu, gl"`），需额外下载 wgpu-native 预编译库

### 2. Surface 对接

- wgpu-native 提供 `WGPUSurfaceDescriptorFromAndroidNativeWindow`
- **需要薄层 JNI 桥接**：Java Surface → `ANativeWindow_fromSurface()` → `WGPUSurface`
- ThorVG 设计正确：`WgRenderer::surfaceConfigure()` 接收外部 `WGPUSurface`，不与平台绑定

### 3. 驱动生态

- Adreno (Qualcomm): 最优，市场主导
- Mali (ARM): 碎片化严重
- Xclipse (Samsung, AMD RDNA): 改善中
- Google Tensor (Pixel): 最佳，Vulkan 1.4

### 4. ThorVG 现有集成点

- `build_android.yml`: NDK r21e, API 21, `engines="cpu, gl"`，不含 wg
- `WgRenderer::surfaceConfigure()` 平台分支：Emscripten 用 `Fifo`，Windows/macOS 用 `Immediate`，Android 需新增分支 `Fifo` + `Premultiplied` alpha
- 测试框架中 `test_wgpu_dep = dependency('wgpu_native', required: false)` 已预留可选依赖

### 5. 回退策略

推荐三级运行时回退：
```
Vulkan (wgpu-native) → OpenGL ES (ThorVG GL engine) → CPU (ThorVG SW engine)
```

检测步骤：
1. `PackageManager.hasSystemFeature("android.hardware.vulkan.level") >= 1`
2. `vkEnumeratePhysicalDevices()` 枚举
3. `wgpu::RequestAdapter(backend=Vulkan)` 尝试初始化
4. 失败 → 回退 GLES → 回退 CPU

### 对 ADR 的关键影响

1. 抽象层的 SwapChain/Surface 接口应保持平台无关（ThorVG 当前设计正确，保持）
2. CI 流程需新增 wg engine 的 Android 构建验证
3. ADR 中需明确 Android 上的 VK→GL→SW 回退策略
4. NDK 版本升级和 API Level 调整应在 ADR 中记录
