/*
 * Copyright (c) 2026 the ThorVG project. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef _TVG_GPU_DEVICE_H_
#define _TVG_GPU_DEVICE_H_

#include <cstdint>

namespace tvg {

// ============================================================================
//  Opaque Handle Types — 前向声明，内部由各后端实现
//  公有层只持有指针，不感知 Dawn/Vulkan 的具体类型
// ============================================================================

struct GpuBuffer;
struct GpuTexture;
struct GpuSampler;
struct GpuShaderModule;
struct GpuRenderPipeline;
struct GpuComputePipeline;
struct GpuBindGroup;
struct GpuRenderPass;
struct GpuComputePass;

// ============================================================================
//  Backend Types — 编译时选定的后端实现
// ============================================================================

enum class GpuBackend {
    Dawn,           // wgpu-native / Dawn C API
    Vulkan,         // Vulkan 1.1+
};

// ============================================================================
//  Buffer
// ============================================================================

enum class GpuBufferUsage : uint32_t {
    None       = 0,
    Vertex     = 1 << 0,   // 顶点缓冲区
    Index      = 1 << 1,   // 索引缓冲区
    Uniform    = 1 << 2,   // Uniform 缓冲区
    Storage    = 1 << 3,   // Storage 缓冲区 (Compute Shader 读写)
    MapRead    = 1 << 4,   // CPU 可读 (staging read-back)
    MapWrite   = 1 << 5,   // CPU 可写 (staging upload)
    CopySrc    = 1 << 6,   // 可作为拷贝源
    CopyDst    = 1 << 7,   // 可作为拷贝目标
};

inline GpuBufferUsage operator|(GpuBufferUsage a, GpuBufferUsage b)
{
    return static_cast<GpuBufferUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

inline bool operator&(GpuBufferUsage a, GpuBufferUsage b)
{
    return (static_cast<uint32_t>(a) & static_cast<uint32_t>(b)) != 0;
}

struct GpuBufferDesc {
    uint64_t        size;            // 字节数
    GpuBufferUsage  usage;           // 用途组合
    const void*     initialData;     // 可选: 创建时初始数据, 为 nullptr 则不初始化
};

// ============================================================================
//  Texture
// ============================================================================

enum class GpuTextureFormat {
    RGBA8Unorm,         // 标准 RGBA 颜色纹理
    BGRA8Unorm,         // BGRA 颜色纹理 (部分平台 native 格式)
    Depth32Float,       // 32-bit 深度
    Depth24Stencil8,    // 24-bit 深度 + 8-bit 模板
};

enum class GpuTextureUsage : uint32_t {
    None               = 0,
    CopySrc            = 1 << 0,
    CopyDst            = 1 << 1,
    TextureBinding     = 1 << 2,  // 可作为 sampled texture
    StorageBinding     = 1 << 3,  // 可作为 storage texture (compute 读写)
    RenderAttachment   = 1 << 4,  // 可作为 RenderPass 的 attachment
};

inline GpuTextureUsage operator|(GpuTextureUsage a, GpuTextureUsage b)
{
    return static_cast<GpuTextureUsage>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b));
}

struct GpuTextureDesc {
    uint32_t            width;
    uint32_t            height;
    GpuTextureFormat    format;
    GpuTextureUsage     usage;
    uint32_t            sampleCount = 1;   // MSAA, 1 = 无
};

// ============================================================================
//  Sampler — 独立对象，Device 级 GetOrCreate 去重
// ============================================================================

enum class GpuFilterMode {
    Nearest,
    Linear,
};

enum class GpuAddressMode {
    ClampToEdge,
    Repeat,
    MirrorRepeat,
};

struct GpuSamplerDesc {
    GpuFilterMode    magFilter    = GpuFilterMode::Linear;
    GpuFilterMode    minFilter    = GpuFilterMode::Linear;
    GpuFilterMode    mipmapFilter = GpuFilterMode::Nearest;  // ThorVG 不用 mipmap
    GpuAddressMode   addressModeU = GpuAddressMode::ClampToEdge;
    GpuAddressMode   addressModeV = GpuAddressMode::ClampToEdge;
};

// ============================================================================
//  ShaderModule
// ============================================================================

enum class GpuShaderStage {
    Vertex,
    Fragment,
    Compute,
};

enum class GpuShaderLanguage {
    WGSL,        // Dawn native
    SPIRV,       // Vulkan native
    GLSL,        // 保留扩展
};

struct GpuShaderModuleDesc {
    const void*         source;         // 源码字节
    uint64_t            sourceLength;   // 源码字节长度
    GpuShaderLanguage   language;       // 源码语言
    GpuShaderStage      stage;          // Shader 阶段
    const char*         entryPoint = "main";   // 入口函数名
};

// ============================================================================
//  Pipeline
// ============================================================================

// --- Vertex Buffer Layout ---
enum class GpuVertexFormat {
    Float32x2,
    Float32x3,
    Float32x4,
    Uint32,
    Uint32x2,
    Uint32x4,
};

struct GpuVertexAttribute {
    GpuVertexFormat     format;
    uint64_t            offset;         // 在 stride 内的偏移
    uint32_t            shaderLocation; // shader 中 @location(N)
};

struct GpuVertexBufferLayout {
    uint64_t                    arrayStride;    // 每个顶点的字节跨度
    uint32_t                    attributeCount;
    const GpuVertexAttribute*   attributes;
};

// --- Blend State ---
enum class GpuBlendFactor {
    Zero,
    One,
    Src,               // source color
    OneMinusSrc,       // 1 - source color
    SrcAlpha,
    OneMinusSrcAlpha,
    Dst,               // destination color
    OneMinusDst,
    DstAlpha,
    OneMinusDstAlpha,
};

enum class GpuBlendOp {
    Add,
    Subtract,
    ReverseSubtract,
    Min,
    Max,
};

struct GpuBlendState {
    bool                enable = false;
    GpuBlendFactor      srcColorFactor  = GpuBlendFactor::One;
    GpuBlendFactor      dstColorFactor  = GpuBlendFactor::Zero;
    GpuBlendOp          colorOp         = GpuBlendOp::Add;
    GpuBlendFactor      srcAlphaFactor  = GpuBlendFactor::One;
    GpuBlendFactor      dstAlphaFactor  = GpuBlendFactor::Zero;
    GpuBlendOp          alphaOp         = GpuBlendOp::Add;
};

// --- Depth/Stencil State ---
enum class GpuCompareOp {
    Never,
    Less,
    Equal,
    LessEqual,
    Greater,
    NotEqual,
    GreaterEqual,
    Always,
};

enum class GpuStencilOp {
    Keep,
    Zero,
    Replace,
    IncrementClamp,
    DecrementClamp,
    Invert,
    IncrementWrap,
    DecrementWrap,
};

struct GpuStencilFaceState {
    GpuCompareOp    compare    = GpuCompareOp::Always;
    GpuStencilOp    failOp     = GpuStencilOp::Keep;
    GpuStencilOp    depthFailOp = GpuStencilOp::Keep;
    GpuStencilOp    passOp     = GpuStencilOp::Replace;
};

struct GpuDepthStencilState {
    bool                    depthWriteEnabled = false;
    GpuCompareOp            depthCompare      = GpuCompareOp::Less;
    bool                    stencilEnabled    = false;
    uint8_t                 stencilReadMask   = 0xFF;
    uint8_t                 stencilWriteMask  = 0xFF;
    GpuStencilFaceState     stencilFront;
    GpuStencilFaceState     stencilBack;
};

// --- Primitive State ---
enum class GpuPrimitiveTopology {
    TriangleList,
    TriangleStrip,
    PointList,
    LineList,
};

enum class GpuIndexFormat {
    Uint16,
    Uint32,
};

// --- Pipeline Descriptors ---
struct GpuRenderPipelineDesc {
    GpuShaderModule*            vertexShader;
    GpuShaderModule*            fragmentShader;
    uint32_t                    vertexBufferLayoutCount;
    const GpuVertexBufferLayout* vertexBufferLayouts;
    uint32_t                    colorTargetCount;
    const GpuTextureFormat*     colorTargetFormats;     // 颜色附件格式
    GpuTextureFormat            depthStencilFormat = GpuTextureFormat::RGBA8Unorm; // 无效值表示无深度
    GpuBlendState               blendStates[4];         // 每个 color target 独立 blend
    GpuPrimitiveTopology        topology = GpuPrimitiveTopology::TriangleList;
    GpuDepthStencilState        depthStencil;
};

struct GpuComputePipelineDesc {
    GpuShaderModule*    computeShader;
};

// ============================================================================
//  BindGroup — Layout 隐式推导，Device 内部缓存
// ============================================================================

enum class GpuBindingType {
    UniformBuffer,      // uniform buffer (uniform binding)
    StorageBuffer,      // storage buffer (storage binding)
    SampledTexture,     // sampled texture + sampler
    StorageTexture,     // storage texture (compute 读写)
    Sampler,            // 独立 sampler
};

struct GpuBindGroupEntry {
    uint32_t        binding;        // shader 中的 @group(X) @binding(Y) 的 Y
    GpuBindingType  type;

    // 根据 type 选择填入对应 handle
    union {
        GpuBuffer*      buffer;     // UniformBuffer / StorageBuffer
        GpuTexture*     texture;    // SampledTexture / StorageTexture
        GpuSampler*     sampler;    // Sampler
    };

    uint64_t        bufferOffset;   // Buffer 绑定的偏移 (Uniform/Storage)
    uint64_t        bufferSize;     // Buffer 绑定的范围, 0 = 整个 buffer
};

struct GpuBindGroupDesc {
    uint32_t                entryCount;
    const GpuBindGroupEntry* entries;
};

// ============================================================================
//  RenderPass / ComputePass
// ============================================================================

struct GpuRenderPassColorAttachment {
    GpuTexture*         texture;        // 颜色渲染目标
    GpuTexture*         resolveTexture; // 可选: MSAA resolve 目标
    float               clearColor[4];  // clear 值 {r, g, b, a}
    bool                load = false;   // true = Load, false = Clear
    bool                store = true;   // true = Store, false = 丢弃
};

struct GpuRenderPassDepthStencilAttachment {
    GpuTexture*         texture;
    float               clearDepth = 1.0f;
    uint8_t             clearStencil = 0;
    bool                load = false;
    bool                store = true;
};

struct GpuRenderPassDesc {
    uint32_t                                colorAttachmentCount;
    const GpuRenderPassColorAttachment*     colorAttachments;
    const GpuRenderPassDepthStencilAttachment* depthStencilAttachment;  // 可选
};

// ============================================================================
//  GpuDevice — 纯虚基类, 资源工厂 + 命令执行
// ============================================================================

struct GpuDevice {
    virtual ~GpuDevice() = default;

    // -- Buffer --
    virtual GpuBuffer* createBuffer(const GpuBufferDesc& desc) = 0;
    virtual void writeBuffer(GpuBuffer* buffer, uint64_t offset, const void* data, uint64_t size) = 0;
    virtual void* mapBuffer(GpuBuffer* buffer, uint64_t offset, uint64_t size) = 0;
    virtual void unmapBuffer(GpuBuffer* buffer) = 0;
    virtual void destroyBuffer(GpuBuffer* buffer) = 0;

    // -- Texture --
    virtual GpuTexture* createTexture2D(const GpuTextureDesc& desc) = 0;
    virtual void writeTexture(GpuTexture* texture, uint32_t x, uint32_t y,
                              uint32_t width, uint32_t height,
                              const void* data, uint32_t bytesPerRow) = 0;
    virtual void destroyTexture(GpuTexture* texture) = 0;

    // -- Sampler (内部 GetOrCreate 去重) --
    virtual GpuSampler* createSampler(const GpuSamplerDesc& desc) = 0;
    virtual void destroySampler(GpuSampler* sampler) = 0;

    // -- ShaderModule --
    virtual GpuShaderModule* createShaderModule(const GpuShaderModuleDesc& desc) = 0;
    virtual void destroyShaderModule(GpuShaderModule* shaderModule) = 0;

    // -- Pipeline --
    virtual GpuRenderPipeline* createRenderPipeline(const GpuRenderPipelineDesc& desc) = 0;
    virtual GpuComputePipeline* createComputePipeline(const GpuComputePipelineDesc& desc) = 0;
    virtual void destroyPipeline(GpuRenderPipeline* pipeline) = 0;
    virtual void destroyPipeline(GpuComputePipeline* pipeline) = 0;

    // -- BindGroup (Layout 隐式, Device 内部按 entries hash 去重) --
    virtual GpuBindGroup* createBindGroup(const GpuBindGroupDesc& desc) = 0;
    virtual void destroyBindGroup(GpuBindGroup* bindGroup) = 0;

    // -- RenderPass --
    virtual GpuRenderPass* beginRenderPass(const GpuRenderPassDesc& desc) = 0;
    virtual void endRenderPass(GpuRenderPass* renderPass) = 0;

    // -- ComputePass --
    virtual GpuComputePass* beginComputePass() = 0;
    virtual void endComputePass(GpuComputePass* computePass) = 0;

    // -- 同步 --
    virtual void submit() = 0;      // 提交所有已录制的 Pass 到 GPU
    virtual bool waitIdle() = 0;    // 等待 GPU 完成所有提交, 返回是否成功
};

// ============================================================================
//  GpuRenderPass — 绘制命令录制 (由 beginRenderPass 创建)
// ============================================================================

struct GpuRenderPass {
    virtual ~GpuRenderPass() = default;

    virtual void setViewport(float x, float y, float width, float height) = 0;
    virtual void setScissor(uint32_t x, uint32_t y, uint32_t width, uint32_t height) = 0;
    virtual void setRenderPipeline(GpuRenderPipeline* pipeline) = 0;
    virtual void setBindGroup(uint32_t index, GpuBindGroup* bindGroup) = 0;
    virtual void setVertexBuffer(uint32_t slot, GpuBuffer* buffer, uint64_t offset = 0) = 0;
    virtual void setIndexBuffer(GpuBuffer* buffer, GpuIndexFormat format, uint64_t offset = 0) = 0;
    virtual void setStencilReference(uint32_t reference) = 0;  // stencil pipeline 需要

    // 非索引绘制
    virtual void draw(uint32_t vertexCount, uint32_t instanceCount = 1,
                      uint32_t firstVertex = 0, uint32_t firstInstance = 0) = 0;
    // 索引绘制
    virtual void drawIndexed(uint32_t indexCount, uint32_t instanceCount = 1,
                             uint32_t firstIndex = 0, int32_t baseVertex = 0,
                             uint32_t firstInstance = 0) = 0;
};

// ============================================================================
//  GpuComputePass — 计算命令录制 (由 beginComputePass 创建)
// ============================================================================

struct GpuComputePass {
    virtual ~GpuComputePass() = default;

    virtual void setComputePipeline(GpuComputePipeline* pipeline) = 0;
    virtual void setBindGroup(uint32_t index, GpuBindGroup* bindGroup) = 0;
    virtual void dispatch(uint32_t groupCountX, uint32_t groupCountY = 1,
                          uint32_t groupCountZ = 1) = 0;
};

// ============================================================================
//  GpuContext — 后端发现 + 设备创建
// ============================================================================

struct GpuContextDesc {
    GpuBackend  backend;            // 目标后端
    bool        enableValidation = false;  // 调试: 启用 validation layer
};

struct GpuContext {
    virtual ~GpuContext() = default;

    // 创建 Context, 选择后端并初始化
    static GpuContext* create(const GpuContextDesc& desc);

    // 创建设备, 可选指定首选 GPU (name = nullptr 时选默认)
    virtual GpuDevice* createDevice(const char* gpuName = nullptr) = 0;

    // 释放 Context (会级联释放其创建的所有 Device)
    virtual void release() = 0;
};

} // namespace tvg

#endif // _TVG_GPU_DEVICE_H_
