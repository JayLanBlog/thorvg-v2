# 抽象层接口草稿（头文件原型）

标签: `wayfinder:prototype` `status:resolved`

父级: [GPU 抽象层与 Vulkan 后端架构设计](map-gpu-abstraction-layer.md)

阻塞于: [抽象层接口范围与边界](002-abstraction-layer-scope.md)

## Resolution

产出物: [prototypes/tvgGpuDevice.h](prototypes/tvgGpuDevice.h)

### 接口清单

| 类别 | 类型/方法 | 数量 |
|------|-----------|------|
| **Opaque Handle** | GpuBuffer, GpuTexture, GpuSampler, GpuShaderModule, GpuRenderPipeline, GpuComputePipeline, GpuBindGroup, GpuRenderPass, GpuComputePass | 9 |
| **Enum** | GpuBackend, GpuBufferUsage, GpuTextureFormat, GpuTextureUsage, GpuFilterMode, GpuAddressMode, GpuShaderStage, GpuShaderLanguage, GpuVertexFormat, GpuBlendFactor, GpuBlendOp, GpuCompareOp, GpuStencilOp, GpuPrimitiveTopology, GpuIndexFormat, GpuBindingType | 16 |
| **Descriptor 结构体** | GpuBufferDesc, GpuTextureDesc, GpuSamplerDesc, GpuShaderModuleDesc, GpuRenderPipelineDesc, GpuComputePipelineDesc, GpuBindGroupEntry, GpuBindGroupDesc, GpuRenderPassColorAttachment, GpuRenderPassDepthStencilAttachment, GpuRenderPassDesc | 11 |
| **GpuContext** | `create()`, `createDevice()`, `release()` | 3 |
| **GpuDevice 纯虚方法** | Buffer(5), Texture(3), Sampler(2), Shader(2), Pipeline(4), BindGroup(2), RenderPass(2), ComputePass(2), Sync(2) | 24 |
| **GpuRenderPass 方法** | viewport, scissor, pipeline, bindGroup, vertexBuffer, indexBuffer, stencilRef, draw, drawIndexed | 9 |
| **GpuComputePass 方法** | pipeline, bindGroup, dispatch | 3 |
| **总计** | | ~86 个名目 |

### 设计决策记录

1. **RenderPass 与 ComputePass 分开**（而非合并在单个 Pass 中）。Dawn 和 Vulkan 都不允许在同一个 Pass 中混用 Graphics 和 Compute，因此分开是正确建模。
2. **BlendState 数组 [4]（而非 vector）**。ThorVG 最多 4 个 color attachment（场景合成），编译时固定上界简化内存管理。
3. **Stencil 引用动态设置**（`setStencilReference` 而非 Pipeline 创建时固定）。ThorVG 的 stencil 标记管线每帧需要不同的 reference 值。
4. **GpuContext::create() 是静态工厂**，同 ThorVG 现有 `Initializer::init()` 模式。内部根据 `GpuContextDesc::backend` 选择 `DawnContext` 或 `VulkanContext` 实现。
5. **`mapBuffer` 返回裸指针而非 span**。与现有 `WgStageBuffer` 的 `map/unmap` 用法一致。
6. **Buffer 的 `usage` 用 flags 组合**而非枚举类型。ThorVG 经常需要 `Vertex|CopyDst` 等组合。
