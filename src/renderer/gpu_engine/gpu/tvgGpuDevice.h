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
//  Opaque Handle Types — 最小基类定义
// ============================================================================

struct GpuBuffer       { virtual ~GpuBuffer() = default; };
struct GpuTexture      { virtual ~GpuTexture() = default; };
struct GpuSampler      { virtual ~GpuSampler() = default; };
struct GpuShaderModule { virtual ~GpuShaderModule() = default; };
struct GpuRenderPipeline   { virtual ~GpuRenderPipeline() = default; };
struct GpuComputePipeline  { virtual ~GpuComputePipeline() = default; };
struct GpuBindGroup    { virtual ~GpuBindGroup() = default; };
struct GpuRenderPass;
struct GpuComputePass;

// ============================================================================
//  Backend Types
// ============================================================================

enum class GpuBackend {
    Dawn,
    Vulkan,
};

// ============================================================================
//  Buffer
// ============================================================================

enum class GpuBufferUsage : uint32_t {
    None       = 0,
    Vertex     = 1 << 0,
    Index      = 1 << 1,
    Uniform    = 1 << 2,
    Storage    = 1 << 3,
    MapRead    = 1 << 4,
    MapWrite   = 1 << 5,
    CopySrc    = 1 << 6,
    CopyDst    = 1 << 7,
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
    uint64_t        size;
    GpuBufferUsage  usage;
    const void*     initialData;
};

// ============================================================================
//  Texture
// ============================================================================

enum class GpuTextureFormat {
    RGBA8Unorm,
    BGRA8Unorm,
    Depth32Float,
    Depth24Stencil8,
};

enum class GpuTextureUsage : uint32_t {
    None               = 0,
    CopySrc            = 1 << 0,
    CopyDst            = 1 << 1,
    TextureBinding     = 1 << 2,
    StorageBinding     = 1 << 3,
    RenderAttachment   = 1 << 4,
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
    uint32_t            sampleCount = 1;
};

// ============================================================================
//  Sampler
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
    GpuFilterMode    mipmapFilter = GpuFilterMode::Nearest;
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
    Both,
};

enum class GpuShaderLanguage {
    WGSL,
    SPIRV,
    GLSL,
};

struct GpuShaderModuleDesc {
    const void*         source;
    uint64_t            sourceLength;
    GpuShaderLanguage   language;
    GpuShaderStage      stage;
    const char*         entryPoint = "main";
};

// ============================================================================
//  Pipeline
// ============================================================================

enum class GpuVertexStepMode {
    Vertex,
    Instance,
};

enum class GpuVertexFormat {
    Float32,
    Float32x2,
    Float32x3,
    Float32x4,
    Uint32,
    Uint32x2,
    Uint32x4,
};

struct GpuVertexAttribute {
    GpuVertexFormat     format;
    uint64_t            offset;
    uint32_t            shaderLocation;
};

struct GpuVertexBufferLayout {
    uint64_t                    arrayStride;
    GpuVertexStepMode           stepMode = GpuVertexStepMode::Vertex;
    uint32_t                    attributeCount;
    const GpuVertexAttribute*   attributes;
};

enum class GpuColorWriteMask : uint8_t {
    None  = 0x0,
    All   = 0xF,
};

enum class GpuBlendFactor {
    Zero,
    One,
    Src,
    OneMinusSrc,
    SrcAlpha,
    OneMinusSrcAlpha,
    Dst,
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

enum class GpuCompareOp {
    Never, Less, Equal, LessEqual,
    Greater, NotEqual, GreaterEqual, Always,
};

enum class GpuStencilOp {
    Keep, Zero, Replace,
    IncrementClamp, DecrementClamp,
    Invert, IncrementWrap, DecrementWrap,
};

struct GpuStencilFaceState {
    GpuCompareOp    compare      = GpuCompareOp::Always;
    GpuStencilOp    failOp       = GpuStencilOp::Keep;
    GpuStencilOp    depthFailOp  = GpuStencilOp::Keep;
    GpuStencilOp    passOp       = GpuStencilOp::Replace;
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

// Forward declarations
struct GpuBindGroupLayoutEntry;
struct GpuBindGroupLayoutDesc;

struct GpuRenderPipelineDesc {
    GpuShaderModule*            vertexShader;
    GpuShaderModule*            fragmentShader;
    uint32_t                    vertexBufferLayoutCount;
    const GpuVertexBufferLayout* vertexBufferLayouts;
    uint32_t                    colorTargetCount;
    const GpuTextureFormat*     colorTargetFormats;
    uint32_t                    bindGroupLayoutCount = 0;
    const GpuBindGroupLayoutDesc* bindGroupLayouts = nullptr;
    GpuTextureFormat            depthStencilFormat = GpuTextureFormat::RGBA8Unorm;
    GpuBlendState               blendStates[4];
    GpuPrimitiveTopology        topology = GpuPrimitiveTopology::TriangleList;
    GpuDepthStencilState        depthStencil;
    uint32_t                    sampleCount = 1;
    GpuColorWriteMask           colorWriteMask = GpuColorWriteMask::All;
};

struct GpuComputePipelineDesc {
    GpuShaderModule*    computeShader;
};

// ============================================================================
//  BindGroup
// ============================================================================

enum class GpuBindingType {
    UniformBuffer,
    StorageBuffer,
    SampledTexture,
    StorageTexture,
    Sampler,
};

// BindGroup Layout descriptors (used in pipeline creation)
struct GpuBindGroupLayoutEntry {
    uint32_t        binding;
    GpuBindingType  type;
    GpuShaderStage  visibility = GpuShaderStage::Fragment;
};
struct GpuBindGroupLayoutDesc {
    uint32_t                      entryCount;
    const GpuBindGroupLayoutEntry* entries;
};

struct GpuBindGroupEntry {
    uint32_t        binding;
    GpuBindingType  type;
    union {
        GpuBuffer*      buffer;
        GpuTexture*     texture;
        GpuSampler*     sampler;
    };
    uint64_t        bufferOffset;
    uint64_t        bufferSize;
};

struct GpuBindGroupDesc {
    uint32_t                entryCount;
    const GpuBindGroupEntry* entries;
};

// ============================================================================
//  RenderPass / ComputePass Descriptors
// ============================================================================

struct GpuRenderPassColorAttachment {
    GpuTexture*         texture;
    GpuTexture*         resolveTexture;
    float               clearColor[4];
    bool                load = false;
    bool                store = true;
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
    const GpuRenderPassDepthStencilAttachment* depthStencilAttachment;
};

// ============================================================================
//  GpuDevice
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
    virtual GpuTexture* createTexStorage(uint32_t width, uint32_t height, uint32_t textureFormat) { return nullptr; }
    virtual bool allocateTexture(GpuTexture*& texture, uint32_t width, uint32_t height, uint32_t textureFormat, const void* data, uint32_t bytesPerRow, uint64_t dataSize) { return false; }
    virtual void writeTexture(GpuTexture* texture, uint32_t x, uint32_t y,
                              uint32_t width, uint32_t height,
                              const void* data, uint32_t bytesPerRow) = 0;
    virtual void destroyTexture(GpuTexture* texture) = 0;

    // -- Sampler --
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

    // -- BindGroup --
    virtual GpuBindGroup* createBindGroup(const GpuBindGroupDesc& desc) = 0;
    virtual void destroyBindGroup(GpuBindGroup* bindGroup) = 0;

    // -- RenderPass --
    virtual GpuRenderPass* beginRenderPass(const GpuRenderPassDesc& desc) = 0;
    virtual void endRenderPass(GpuRenderPass* renderPass) = 0;

    // -- ComputePass --
    virtual GpuComputePass* beginComputePass() = 0;
    virtual void endComputePass(GpuComputePass* computePass) = 0;

    // -- Sync --
    virtual void submit() = 0;
    virtual bool waitIdle() = 0;
};

// ============================================================================
//  GpuRenderPass
// ============================================================================

struct GpuRenderPass {
    virtual ~GpuRenderPass() = default;

    virtual void setViewport(float x, float y, float width, float height) = 0;
    virtual void setScissor(uint32_t x, uint32_t y, uint32_t width, uint32_t height) = 0;
    virtual void setRenderPipeline(GpuRenderPipeline* pipeline) = 0;
    virtual void setBindGroup(uint32_t index, GpuBindGroup* bindGroup) = 0;
    virtual void setVertexBuffer(uint32_t slot, GpuBuffer* buffer, uint64_t offset = 0) = 0;
    virtual void setIndexBuffer(GpuBuffer* buffer, GpuIndexFormat format, uint64_t offset = 0) = 0;
    virtual void setStencilReference(uint32_t reference) = 0;

    virtual void draw(uint32_t vertexCount, uint32_t instanceCount = 1,
                      uint32_t firstVertex = 0, uint32_t firstInstance = 0) = 0;
    virtual void drawIndexed(uint32_t indexCount, uint32_t instanceCount = 1,
                             uint32_t firstIndex = 0, int32_t baseVertex = 0,
                             uint32_t firstInstance = 0) = 0;
};

// ============================================================================
//  GpuComputePass
// ============================================================================

struct GpuComputePass {
    virtual ~GpuComputePass() = default;

    virtual void setComputePipeline(GpuComputePipeline* pipeline) = 0;
    virtual void setBindGroup(uint32_t index, GpuBindGroup* bindGroup) = 0;
    virtual void dispatch(uint32_t groupCountX, uint32_t groupCountY = 1,
                          uint32_t groupCountZ = 1) = 0;
};

// ============================================================================
//  GpuContext
// ============================================================================

struct GpuContextDesc {
    GpuBackend  backend;
    bool        enableValidation = false;
};

struct GpuContext {
    virtual ~GpuContext() = default;

    static GpuContext* create(const GpuContextDesc& desc);
    virtual GpuDevice* createDevice(const char* gpuName = nullptr) = 0;
    virtual void release() = 0;
};

} // namespace tvg

#endif // _TVG_GPU_DEVICE_H_
