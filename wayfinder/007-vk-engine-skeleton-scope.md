# vk_engine 骨架范围 —— 最小可验证功能集

标签: `wayfinder:grilling` `status:resolved`

父级: [GPU 抽象层与 Vulkan 后端架构设计](map-gpu-abstraction-layer.md)

阻塞于: [抽象层接口范围与边界](002-abstraction-layer-scope.md), [抽象层接口草稿](005-abstraction-layer-draft.md)

## Resolution

### 1. RenderMethod 最小实现

**必须实现 (8个)**: `preUpdate`, `prepare(RenderShape)`, `postUpdate`, `preRender`, `renderShape`, `postRender`, `clear`, `sync`

**延后**: `prepare(surface)`, `renderImage`, `blend`, `target/beginComposite/endComposite`, `prepare/render/dispose(effect)`, `region/bounds`, `intersectsShape/intersectsImage`, `damage/partial`, `colorSpace`

预估 `VkRenderer` 骨架 ~200 行。

### 2. VulkanDevice 最小实现

**必须实现 (~16个)**: `createBuffer`, `writeBuffer`, `mapBuffer`, `unmapBuffer`, `createTexture2D`, `createSampler`, `createShaderModule`, `createRenderPipeline`, `createBindGroup`, `beginRenderPass`, `endRenderPass`, `submit`, `waitIdle` + 全部 `GpuRenderPass` 的 9 个方法

**延后**: `writeTexture`, `createComputePipeline`, `beginComputePass`, `endComputePass`

预估 `VulkanDevice` 骨架 ~600-800 行。

### 3. Shader 策略

**WGSL → SPIR-V 离线编译（通过 naga CLI）**。

骨架阶段 ~4 个 Shader（vertex_common, fragment_solid, fragment_radial, fragment_linear）。SPIR-V 二进制嵌入 `tvgVkShaderSrc.h` 为 `const uint32_t[]`。优点：单一源码源（与 Dawn 共享 WGSL）、naga 是 wgpu 生态工具。未来如遇复杂 Compute Shader 问题，可按 Shader 粒度回退手写 GLSL。

### 4. Pipeline 映射

**一次性预构建**（5 个 Pipeline：solid/linear/radial fill + blit）。与 `wg_engine` 的 `initializePipelines()` 策略一致。

- `GpuRenderPipelineDesc` → `VkGraphicsPipelineCreateInfo`（shader stages + vertex input + blend + dynamic viewport/scissor）
- `VkRenderPass` 按 `(attachmentCount, formats[], sampleCount)` 缓存
- `VkFramebuffer` 每次 beginRenderPass 时按 attachment textures 创建/缓存

### 5. 同步策略

**单 Fence + CommandPool 每帧重置**。

```
submit():   vkEndCommandBuffer → vkQueueSubmit(1 cmd, 1 fence)
waitIdle(): vkWaitForFences → vkResetCommandPool
```

### 6. 验证标准

**独立测试程序 `test_vk_skeleton`**：
- 构造矩形路径 + 线性渐变（红→蓝），2×2 viewport
- 走完整 `preUpdate → prepare → postUpdate → preRender → renderShape → postRender → sync`
- `vkMapMemory` 读回像素，采样 ≥10 个位置
- 验收：渐变从左到右颜色趋势正确（R 递减/B 递增），α 非零，边界外为清屏色
- 不要求与 Dawn 输出像素级精确对比（Shader 精度/光栅化差异容忍）
