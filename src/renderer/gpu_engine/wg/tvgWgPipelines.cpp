/*
 * Copyright (c) 2023 - 2026 ThorVG project. All rights reserved.

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "tvgWgShaderSrc.h"
#include "tvgWgPipelines.h"
#include <cstring>
#include <cassert>

namespace tvg {

// ========================================================================
//  Helpers
// ========================================================================

GpuShaderModule* WgPipelines::createShaderModule(GpuDevice* device, const char* label, const char* code,
                                                   GpuShaderStage stage, const char* entryPoint)
{
    GpuShaderModuleDesc desc{
        .source = code,
        .sourceLength = strlen(code),
        .language = GpuShaderLanguage::WGSL,
        .stage = stage,
        .entryPoint = entryPoint
    };
    return device->createShaderModule(desc);
}


GpuRenderPipeline* WgPipelines::createRenderPipeline(
    GpuDevice* device, const char* pipelineLabel,
    GpuShaderModule* vertexShader, GpuShaderModule* fragmentShader,
    const GpuVertexBufferLayout* vertexBufferLayouts, uint32_t vertexBufferLayoutsCount,
    GpuColorWriteMask writeMask, GpuTextureFormat colorTargetFormat, GpuBlendState blendState,
    GpuDepthStencilState depthStencilState, uint32_t sampleCount)
{
    GpuTextureFormat colorTargetFormats[] = { colorTargetFormat };
    GpuRenderPipelineDesc desc{
        .vertexShader = vertexShader,
        .fragmentShader = fragmentShader,
        .vertexBufferLayoutCount = vertexBufferLayoutsCount,
        .vertexBufferLayouts = vertexBufferLayouts,
        .colorTargetCount = 1,
        .colorTargetFormats = colorTargetFormats,
        .depthStencilFormat = GpuTextureFormat::Depth24Stencil8,
        .blendStates = { blendState },
        .topology = GpuPrimitiveTopology::TriangleList,
        .depthStencil = depthStencilState,
        .sampleCount = sampleCount,
        .colorWriteMask = writeMask
    };
    return device->createRenderPipeline(desc);
}


GpuComputePipeline* WgPipelines::createComputePipeline(
    GpuDevice* device, const char* pipelineLabel,
    GpuShaderModule* computeShader)
{
    GpuComputePipelineDesc desc{
        .computeShader = computeShader
    };
    return device->createComputePipeline(desc);
}


GpuDepthStencilState WgPipelines::makeDepthStencilState(
    GpuCompareOp depthCompare, bool depthWriteEnabled,
    GpuCompareOp stencilFunction, GpuStencilOp stencilOperation)
{
    return makeDepthStencilState(depthCompare, depthWriteEnabled,
                                 stencilFunction, stencilOperation,
                                 stencilFunction, stencilOperation);
}


GpuDepthStencilState WgPipelines::makeDepthStencilState(
    GpuCompareOp depthCompare, bool depthWriteEnabled,
    GpuCompareOp stencilFunctionFrnt, GpuStencilOp stencilOperationFrnt,
    GpuCompareOp stencilFunctionBack, GpuStencilOp stencilOperationBack)
{
    GpuDepthStencilState depthStencilState{
        .depthWriteEnabled = depthWriteEnabled,
        .depthCompare = depthCompare,
        .stencilEnabled = true,
        .stencilReadMask = 0xFF,
        .stencilWriteMask = 0xFF,
        .stencilFront = { .compare = stencilFunctionFrnt, .failOp = stencilOperationFrnt,
                          .depthFailOp = GpuStencilOp::Zero, .passOp = stencilOperationFrnt },
        .stencilBack  = { .compare = stencilFunctionBack,  .failOp = stencilOperationBack,
                          .depthFailOp = GpuStencilOp::Zero, .passOp = stencilOperationBack }
    };
    return depthStencilState;
}


// ========================================================================
//  initialize()
// ========================================================================

void WgPipelines::initialize(GpuDevice* device)
{
    // common pipeline settings
    const GpuVertexAttribute vertexAttributePos   { .format = GpuVertexFormat::Float32x2, .offset = 0, .shaderLocation = 0 };
    const GpuVertexAttribute vertexAttributeColor { .format = GpuVertexFormat::Float32x4, .offset = 0, .shaderLocation = 1 };
    const GpuVertexAttribute vertexAttributeTex   { .format = GpuVertexFormat::Float32x2, .offset = 0, .shaderLocation = 1 };
    const GpuVertexAttribute vertexAttributesPos[]   { vertexAttributePos };
    const GpuVertexAttribute vertexAttributesColor[] { vertexAttributeColor };
    const GpuVertexAttribute vertexAttributesTex[]   { vertexAttributeTex };
    const GpuVertexBufferLayout vertexBufferLayoutPos   { .arrayStride = 8,  .stepMode = GpuVertexStepMode::Vertex,   .attributeCount = 1, .attributes = vertexAttributesPos };
    const GpuVertexBufferLayout vertexBufferLayoutColor { .arrayStride = 16, .stepMode = GpuVertexStepMode::Instance, .attributeCount = 1, .attributes = vertexAttributesColor };
    const GpuVertexBufferLayout vertexBufferLayoutTex   { .arrayStride = 8,  .stepMode = GpuVertexStepMode::Vertex,   .attributeCount = 1, .attributes = vertexAttributesTex };
    const GpuVertexBufferLayout vertexBufferLayoutsSolid[] { vertexBufferLayoutPos, vertexBufferLayoutColor };
    const GpuVertexBufferLayout vertexBufferLayoutsShape[] { vertexBufferLayoutPos };
    const GpuVertexBufferLayout vertexBufferLayoutsImage[] { vertexBufferLayoutPos, vertexBufferLayoutTex };
    const GpuTextureFormat offscreenTargetFormat = GpuTextureFormat::RGBA8Unorm;

    // blend states
    const GpuBlendState blendStateSrc { .enable = true, .srcColorFactor = GpuBlendFactor::One, .dstColorFactor = GpuBlendFactor::Zero,
                                         .colorOp = GpuBlendOp::Add, .srcAlphaFactor = GpuBlendFactor::One, .dstAlphaFactor = GpuBlendFactor::Zero, .alphaOp = GpuBlendOp::Add };
    const GpuBlendState blendStateNrm { .enable = true, .srcColorFactor = GpuBlendFactor::One, .dstColorFactor = GpuBlendFactor::OneMinusSrcAlpha,
                                         .colorOp = GpuBlendOp::Add, .srcAlphaFactor = GpuBlendFactor::One, .dstAlphaFactor = GpuBlendFactor::OneMinusSrcAlpha, .alphaOp = GpuBlendOp::Add };

    // depth stencil state markup
    const GpuDepthStencilState depthStencilStateNonZero = makeDepthStencilState(GpuCompareOp::Always, false, GpuCompareOp::Always, GpuStencilOp::IncrementWrap, GpuCompareOp::Always, GpuStencilOp::DecrementWrap);
    const GpuDepthStencilState depthStencilStateEvenOdd = makeDepthStencilState(GpuCompareOp::Always, false, GpuCompareOp::Always, GpuStencilOp::Invert);
    const GpuDepthStencilState depthStencilStateDirect  = makeDepthStencilState(GpuCompareOp::Always, false, GpuCompareOp::Always, GpuStencilOp::Replace);
    // depth stencil state clip path
    const GpuDepthStencilState depthStencilStateCopyStencilToDepth    = makeDepthStencilState(GpuCompareOp::Always,  true,  GpuCompareOp::NotEqual, GpuStencilOp::Zero);
    const GpuDepthStencilState depthStencilStateCopyStencilToDepthInt = makeDepthStencilState(GpuCompareOp::Greater, true,  GpuCompareOp::NotEqual, GpuStencilOp::Zero);
    const GpuDepthStencilState depthStencilStateCopyDepthToStencil    = makeDepthStencilState(GpuCompareOp::Equal,   false, GpuCompareOp::Always,   GpuStencilOp::Replace);
    const GpuDepthStencilState depthStencilStateMergeDepthStencil     = makeDepthStencilState(GpuCompareOp::Equal,   true,  GpuCompareOp::Always,   GpuStencilOp::Keep);
    const GpuDepthStencilState depthStencilStateClearDepth            = makeDepthStencilState(GpuCompareOp::Always,  true,  GpuCompareOp::Always,   GpuStencilOp::Keep);
    // depth stencil state blend, compose and blit
    const GpuDepthStencilState depthStencilStateShape = makeDepthStencilState(GpuCompareOp::Always, false, GpuCompareOp::NotEqual, GpuStencilOp::Zero);
    const GpuDepthStencilState depthStencilStateScene = makeDepthStencilState(GpuCompareOp::Always, false, GpuCompareOp::Always,   GpuStencilOp::Zero);

    // -------- shader modules --------

    char shaderSourceBuff[16384]{};

    // stencil / depth
    shader_stencil_vs = createShaderModule(device, "The shader stencil VS", cShaderSrc_Stencil, GpuShaderStage::Vertex, "vs_main");
    shader_stencil_fs = createShaderModule(device, "The shader stencil FS", cShaderSrc_Stencil, GpuShaderStage::Fragment, "fs_main");
    shader_depth_vs   = createShaderModule(device, "The shader depth VS",   cShaderSrc_Depth,   GpuShaderStage::Vertex, "vs_main");
    shader_depth_fs   = createShaderModule(device, "The shader depth FS",   cShaderSrc_Depth,   GpuShaderStage::Fragment, "fs_main");

    // normal blend
    shader_solid_vs  = createShaderModule(device, "The shader solid VS",  cShaderSrc_Solid,  GpuShaderStage::Vertex,   "vs_main");
    shader_solid_fs  = createShaderModule(device, "The shader solid FS",  cShaderSrc_Solid,  GpuShaderStage::Fragment, "fs_main");
    shader_radial_vs = createShaderModule(device, "The shader radial VS", cShaderSrc_Radial, GpuShaderStage::Vertex,   "vs_main");
    shader_radial_fs = createShaderModule(device, "The shader radial FS", cShaderSrc_Radial, GpuShaderStage::Fragment, "fs_main");
    shader_linear_vs = createShaderModule(device, "The shader linear VS", cShaderSrc_Linear, GpuShaderStage::Vertex,   "vs_main");
    shader_linear_fs = createShaderModule(device, "The shader linear FS", cShaderSrc_Linear, GpuShaderStage::Fragment, "fs_main");
    shader_image_vs  = createShaderModule(device, "The shader image VS",  cShaderSrc_Image,  GpuShaderStage::Vertex,   "vs_main");
    shader_image_fs  = createShaderModule(device, "The shader image FS",  cShaderSrc_Image,  GpuShaderStage::Fragment, "fs_main");
    shader_scene_vs  = createShaderModule(device, "The shader scene VS",  cShaderSrc_Scene,  GpuShaderStage::Vertex,   "vs_main");
    shader_scene_fs  = createShaderModule(device, "The shader scene FS",  cShaderSrc_Scene,  GpuShaderStage::Fragment, "fs_main");

    // custom blend
    shader_solid_blend_vs  = createShaderModule(device, "The shader blend solid VS",  strcat(strcpy(shaderSourceBuff, cShaderSrc_Solid_Blend),  cShaderSrc_BlendFuncs), GpuShaderStage::Vertex, "vs_main");
    shader_radial_blend_vs = createShaderModule(device, "The shader blend radial VS", strcat(strcpy(shaderSourceBuff, cShaderSrc_Radial_Blend), cShaderSrc_BlendFuncs), GpuShaderStage::Vertex, "vs_main");
    shader_linear_blend_vs = createShaderModule(device, "The shader blend linear VS", strcat(strcpy(shaderSourceBuff, cShaderSrc_Linear_Blend), cShaderSrc_BlendFuncs), GpuShaderStage::Vertex, "vs_main");
    shader_image_blend_vs  = createShaderModule(device, "The shader blend image VS",  strcat(strcpy(shaderSourceBuff, cShaderSrc_Image_Blend),  cShaderSrc_BlendFuncs), GpuShaderStage::Vertex, "vs_main");
    shader_scene_blend_vs  = createShaderModule(device, "The shader blend scene VS",  strcat(strcpy(shaderSourceBuff, cShaderSrc_Scene_Blend),  cShaderSrc_BlendFuncs), GpuShaderStage::Vertex, "vs_main");

    const char* shaderBlendNames[] {
        "fs_main_Normal", "fs_main_Multiply", "fs_main_Screen", "fs_main_Overlay",
        "fs_main_Darken", "fs_main_Lighten", "fs_main_ColorDodge", "fs_main_ColorBurn",
        "fs_main_HardLight", "fs_main_SoftLight", "fs_main_Difference", "fs_main_Exclusion",
        "fs_main_Hue", "fs_main_Saturation", "fs_main_Color", "fs_main_Luminosity",
        "fs_main_Add", "fs_main_Normal" // padding for reserved Hardmix
    };
    for (uint32_t i = 0; i < 18; i++) {
        shader_solid_blend_fs[i]  = createShaderModule(device, "The shader FS blend solid",  strcat(strcpy(shaderSourceBuff, cShaderSrc_Solid_Blend),  cShaderSrc_BlendFuncs), GpuShaderStage::Fragment, shaderBlendNames[i]);
        shader_radial_blend_fs[i] = createShaderModule(device, "The shader FS blend radial", strcat(strcpy(shaderSourceBuff, cShaderSrc_Radial_Blend), cShaderSrc_BlendFuncs), GpuShaderStage::Fragment, shaderBlendNames[i]);
        shader_linear_blend_fs[i] = createShaderModule(device, "The shader FS blend linear", strcat(strcpy(shaderSourceBuff, cShaderSrc_Linear_Blend), cShaderSrc_BlendFuncs), GpuShaderStage::Fragment, shaderBlendNames[i]);
        shader_image_blend_fs[i]  = createShaderModule(device, "The shader FS blend image",  strcat(strcpy(shaderSourceBuff, cShaderSrc_Image_Blend),  cShaderSrc_BlendFuncs), GpuShaderStage::Fragment, shaderBlendNames[i]);
        shader_scene_blend_fs[i]  = createShaderModule(device, "The shader FS blend scene",  strcat(strcpy(shaderSourceBuff, cShaderSrc_Scene_Blend),  cShaderSrc_BlendFuncs), GpuShaderStage::Fragment, shaderBlendNames[i]);
    }

    // compose
    shader_scene_compose_vs = createShaderModule(device, "The shader scene composition VS", cShaderSrc_Scene_Compose, GpuShaderStage::Vertex, "vs_main");
    const char* shaderComposeNames[] {
        "fs_main_None", "fs_main_AlphaMask", "fs_main_InvAlphaMask",
        "fs_main_LumaMask", "fs_main_InvLumaMask", "fs_main_AddMask",
        "fs_main_SubtractMask", "fs_main_IntersectMask", "fs_main_DifferenceMask",
        "fs_main_LightenMask", "fs_main_DarkenMask"
    };
    for (uint32_t i = 0; i < 11; i++) {
        shader_scene_compose_fs[i] = createShaderModule(device, "The shader FS scene composition", cShaderSrc_Scene_Compose, GpuShaderStage::Fragment, shaderComposeNames[i]);
    }

    // blit
    shader_blit_vs = createShaderModule(device, "The shader blit VS", cShaderSrc_Blit, GpuShaderStage::Vertex,   "vs_main");
    shader_blit_fs = createShaderModule(device, "The shader blit FS", cShaderSrc_Blit, GpuShaderStage::Fragment, "fs_main");
    shader_blit_fs_unpremultiplied = createShaderModule(device, "The shader blit FS unpremultiplied", cShaderSrc_Blit, GpuShaderStage::Fragment, "fs_main_unpremultiplied");

    // effects
    shader_shadow_vs  = createShaderModule(device, "The shader effects VS", cShaderSrc_Shadow,  GpuShaderStage::Vertex,   "vs_main");
    shader_shadow_fs  = createShaderModule(device, "The shader effects FS", cShaderSrc_Shadow,  GpuShaderStage::Fragment, "fs_main_shadow");
    shader_effects_vs = createShaderModule(device, "The shader effects VS", cShaderSrc_Effects, GpuShaderStage::Vertex,   "vs_main");
    shader_effects_fs = createShaderModule(device, "The shader effects FS", cShaderSrc_Effects, GpuShaderStage::Fragment, "fs_main_vert");

    // ========================================================================
    //  Render Pipelines
    // ========================================================================

    // render pipeline nonzero
    nonzero = createRenderPipeline(
        device, "The render pipeline nonzero",
        shader_stencil_vs, shader_stencil_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::None, offscreenTargetFormat, blendStateSrc,
        depthStencilStateNonZero, 4);

    // render pipeline even-odd
    evenodd = createRenderPipeline(
        device, "The render pipeline even-odd",
        shader_stencil_vs, shader_stencil_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::None, offscreenTargetFormat, blendStateSrc,
        depthStencilStateEvenOdd, 4);

    // render pipeline direct
    direct = createRenderPipeline(
        device, "The render pipeline direct",
        shader_stencil_vs, shader_stencil_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::None, offscreenTargetFormat, blendStateSrc,
        depthStencilStateDirect, 4);

    // render pipeline copy stencil to depth (front)
    copy_stencil_to_depth = createRenderPipeline(
        device, "The render pipeline copy stencil to depth front",
        shader_depth_vs, shader_depth_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::None, offscreenTargetFormat, blendStateSrc,
        depthStencilStateCopyStencilToDepth, 4);

    // render pipeline copy stencil to depth (intermediate)
    copy_stencil_to_depth_interm = createRenderPipeline(
        device, "The render pipeline copy stencil to depth intermediate",
        shader_depth_vs, shader_depth_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::None, offscreenTargetFormat, blendStateSrc,
        depthStencilStateCopyStencilToDepthInt, 4);

    // render pipeline depth to stencil
    copy_depth_to_stencil = createRenderPipeline(
        device, "The render pipeline depth to stencil",
        shader_depth_vs, shader_depth_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::None, offscreenTargetFormat, blendStateSrc,
        depthStencilStateCopyDepthToStencil, 4);

    // render pipeline merge depth with stencil
    merge_depth_stencil = createRenderPipeline(
        device, "The render pipeline merge depth with stencil",
        shader_depth_vs, shader_depth_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::None, offscreenTargetFormat, blendStateSrc,
        depthStencilStateMergeDepthStencil, 4);

    // render pipeline clear depth
    clear_depth = createRenderPipeline(
        device, "The render pipeline clear depth",
        shader_depth_vs, shader_depth_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::None, offscreenTargetFormat, blendStateSrc,
        depthStencilStateClearDepth, 4);

    // render pipeline solid
    solid = createRenderPipeline(
        device, "The render pipeline solid",
        shader_solid_vs, shader_solid_fs,
        vertexBufferLayoutsSolid, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateNrm,
        depthStencilStateShape, 4);

    // render pipeline radial
    radial = createRenderPipeline(
        device, "The render pipeline radial",
        shader_radial_vs, shader_radial_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateNrm,
        depthStencilStateShape, 4);

    // render pipeline linear
    linear = createRenderPipeline(
        device, "The render pipeline linear",
        shader_linear_vs, shader_linear_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateNrm,
        depthStencilStateShape, 4);

    // render pipeline solid (no stencil)
    solid_conv = createRenderPipeline(
        device, "The render pipeline solid conv",
        shader_solid_vs, shader_solid_fs,
        vertexBufferLayoutsSolid, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateNrm,
        depthStencilStateScene, 4);

    // render pipeline radial (no stencil)
    radial_conv = createRenderPipeline(
        device, "The render pipeline radial conv",
        shader_radial_vs, shader_radial_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateNrm,
        depthStencilStateScene, 4);

    // render pipeline linear (no stencil)
    linear_conv = createRenderPipeline(
        device, "The render pipeline linear conv",
        shader_linear_vs, shader_linear_fs,
        vertexBufferLayoutsShape, 1,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateNrm,
        depthStencilStateScene, 4);

    // render pipeline image
    image = createRenderPipeline(
        device, "The render pipeline image",
        shader_image_vs, shader_image_fs,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateNrm,
        depthStencilStateShape, 4);

    // render pipeline scene
    scene = createRenderPipeline(
        device, "The render pipeline scene",
        shader_scene_vs, shader_scene_fs,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateNrm,
        depthStencilStateScene, 4);

    // -------- custom blend pipelines --------

    for (uint32_t i = 0; i < 18; i++) {
        // blend solid
        solid_blend[i] = createRenderPipeline(
            device, "The render pipeline solid blend",
            shader_solid_blend_vs, shader_solid_blend_fs[i],
            vertexBufferLayoutsSolid, 2,
            GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
            depthStencilStateShape, 4);
        // blend radial
        radial_blend[i] = createRenderPipeline(
            device, "The render pipeline radial blend",
            shader_radial_blend_vs, shader_radial_blend_fs[i],
            vertexBufferLayoutsShape, 1,
            GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
            depthStencilStateShape, 4);
        // blend linear
        linear_blend[i] = createRenderPipeline(
            device, "The render pipeline linear blend",
            shader_linear_blend_vs, shader_linear_blend_fs[i],
            vertexBufferLayoutsShape, 1,
            GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
            depthStencilStateShape, 4);
        // blend image
        image_blend[i] = createRenderPipeline(
            device, "The render pipeline image blend",
            shader_image_blend_vs, shader_image_blend_fs[i],
            vertexBufferLayoutsImage, 2,
            GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
            depthStencilStateShape, 4);
        // blend scene
        scene_blend[i] = createRenderPipeline(
            device, "The render pipeline scene blend",
            shader_scene_blend_vs, shader_scene_blend_fs[i],
            vertexBufferLayoutsImage, 2,
            GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
            depthStencilStateScene, 4);
    }

    // -------- compose --------
    const GpuBlendState composeBlends[] {
        blendStateNrm, // None
        blendStateNrm, // AlphaMask
        blendStateNrm, // InvAlphaMask
        blendStateNrm, // LumaMask
        blendStateNrm, // InvLumaMask
        blendStateSrc, // AddMask
        blendStateSrc, // SubtractMask
        blendStateSrc, // IntersectMask
        blendStateSrc, // DifferenceMask
        blendStateSrc, // LightenMask
        blendStateSrc  // DarkenMask
    };

    for (uint32_t i = 0; i < 11; i++) {
        scene_compose[i] = createRenderPipeline(
            device, "The render pipeline scene composition",
            shader_scene_compose_vs, shader_scene_compose_fs[i],
            vertexBufferLayoutsImage, 2,
            GpuColorWriteMask::All, offscreenTargetFormat, composeBlends[i],
            depthStencilStateScene, 4);
    }

    // -------- blit --------
    blit = createRenderPipeline(
        device, "The render pipeline blit",
        shader_blit_vs, shader_blit_fs,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, GpuTextureFormat::BGRA8Unorm, blendStateSrc,
        depthStencilStateScene, 1);

    blit_unpremultiplied = createRenderPipeline(
        device, "The render pipeline blit unpremultiplied",
        shader_blit_vs, shader_blit_fs_unpremultiplied,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, GpuTextureFormat::BGRA8Unorm, blendStateSrc,
        depthStencilStateScene, 1);

    // -------- effects --------
    dropshadow = createRenderPipeline(
        device, "The render pipeline drop shadow",
        shader_shadow_vs, shader_shadow_fs,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
        depthStencilStateScene, 1);

    gaussian_vert = createRenderPipeline(
        device, "The render pipeline gaussian vert",
        shader_effects_vs, shader_effects_fs,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
        depthStencilStateScene, 1);

    shader_effects_fs_gaussian_horz = createShaderModule(device, "The shader effects FS horz", cShaderSrc_Effects, GpuShaderStage::Fragment, "fs_main_horz");
    gaussian_horz = createRenderPipeline(
        device, "The render pipeline gaussian horz",
        shader_effects_vs, shader_effects_fs_gaussian_horz,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
        depthStencilStateScene, 1);

    shader_effects_fs_fill = createShaderModule(device, "The shader effects FS fill", cShaderSrc_Effects, GpuShaderStage::Fragment, "fs_main_fill");
    fill_effect = createRenderPipeline(
        device, "The render pipeline fill effect",
        shader_effects_vs, shader_effects_fs_fill,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
        depthStencilStateScene, 1);

    shader_effects_fs_tint = createShaderModule(device, "The shader effects FS tint", cShaderSrc_Effects, GpuShaderStage::Fragment, "fs_main_tint");
    tint_effect = createRenderPipeline(
        device, "The render pipeline tint effect",
        shader_effects_vs, shader_effects_fs_tint,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
        depthStencilStateScene, 1);

    shader_effects_fs_tritone = createShaderModule(device, "The shader effects FS tritone", cShaderSrc_Effects, GpuShaderStage::Fragment, "fs_main_tritone");
    tritone_effect = createRenderPipeline(
        device, "The render pipeline tritone effect",
        shader_effects_vs, shader_effects_fs_tritone,
        vertexBufferLayoutsImage, 2,
        GpuColorWriteMask::All, offscreenTargetFormat, blendStateSrc,
        depthStencilStateScene, 1);
}


// ========================================================================
//  releaseGraphicHandles()
// ========================================================================

void WgPipelines::releaseGraphicHandles(GpuDevice* device)
{
    auto releaseRender = [&](GpuRenderPipeline*& p) { if (p) { device->destroyPipeline(p); p = nullptr; } };
    auto releaseShader = [&](GpuShaderModule*& s) { if (s) { device->destroyShaderModule(s); s = nullptr; } };

    // pipeline effects
    releaseRender(tritone_effect);
    releaseRender(tint_effect);
    releaseRender(fill_effect);
    releaseRender(gaussian_horz);
    releaseRender(gaussian_vert);
    releaseRender(dropshadow);
    // pipeline blit
    releaseRender(blit_unpremultiplied);
    releaseRender(blit);
    // pipelines compose
    for (uint32_t i = 0; i < 11; i++)
        releaseRender(scene_compose[i]);
    // pipelines custom blend
    for (uint32_t i = 0; i < 18; i++) {
        releaseRender(scene_blend[i]);
        releaseRender(image_blend[i]);
        releaseRender(linear_blend[i]);
        releaseRender(radial_blend[i]);
        releaseRender(solid_blend[i]);
    }
    // pipelines normal blend
    releaseRender(scene);
    releaseRender(image);
    releaseRender(linear_conv);
    releaseRender(radial_conv);
    releaseRender(solid_conv);
    releaseRender(linear);
    releaseRender(radial);
    releaseRender(solid);
    // pipelines clip path markup
    releaseRender(clear_depth);
    releaseRender(merge_depth_stencil);
    releaseRender(copy_depth_to_stencil);
    releaseRender(copy_stencil_to_depth_interm);
    releaseRender(copy_stencil_to_depth);
    // pipelines stencil markup
    releaseRender(direct);
    releaseRender(evenodd);
    releaseRender(nonzero);

    // fragment shaders
    releaseShader(shader_effects_fs_tritone);
    releaseShader(shader_effects_fs_tint);
    releaseShader(shader_effects_fs_fill);
    releaseShader(shader_effects_fs_gaussian_horz);
    releaseShader(shader_effects_fs);
    releaseShader(shader_shadow_fs);
    releaseShader(shader_blit_fs_unpremultiplied);
    releaseShader(shader_blit_fs);
    for (uint32_t i = 0; i < 11; i++)
        releaseShader(shader_scene_compose_fs[i]);
    for (uint32_t i = 0; i < 18; i++) {
        releaseShader(shader_scene_blend_fs[i]);
        releaseShader(shader_image_blend_fs[i]);
        releaseShader(shader_linear_blend_fs[i]);
        releaseShader(shader_radial_blend_fs[i]);
        releaseShader(shader_solid_blend_fs[i]);
    }
    releaseShader(shader_scene_fs);
    releaseShader(shader_image_fs);
    releaseShader(shader_linear_fs);
    releaseShader(shader_radial_fs);
    releaseShader(shader_solid_fs);
    releaseShader(shader_depth_fs);
    releaseShader(shader_stencil_fs);

    // vertex shaders
    releaseShader(shader_effects_vs);
    releaseShader(shader_shadow_vs);
    releaseShader(shader_blit_vs);
    releaseShader(shader_scene_compose_vs);
    releaseShader(shader_scene_blend_vs);
    releaseShader(shader_image_blend_vs);
    releaseShader(shader_linear_blend_vs);
    releaseShader(shader_radial_blend_vs);
    releaseShader(shader_solid_blend_vs);
    releaseShader(shader_scene_vs);
    releaseShader(shader_image_vs);
    releaseShader(shader_linear_vs);
    releaseShader(shader_radial_vs);
    releaseShader(shader_solid_vs);
    releaseShader(shader_depth_vs);
    releaseShader(shader_stencil_vs);
}


// ========================================================================
//  release()
// ========================================================================

void WgPipelines::release(GpuDevice* device)
{
    releaseGraphicHandles(device);
}

} // namespace tvg
