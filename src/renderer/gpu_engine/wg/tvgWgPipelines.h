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

#ifndef _TVG_WG_PIPELINES_H_
#define _TVG_WG_PIPELINES_H_

#include "../dawn/tvgDawnDevice.h"
#include "../gpu/tvgGpuDevice.h"

namespace tvg {

class WgPipelines {
private:
    // vertex shaders
    GpuShaderModule* shader_stencil_vs{};
    GpuShaderModule* shader_depth_vs{};
    GpuShaderModule* shader_solid_vs{};
    GpuShaderModule* shader_radial_vs{};
    GpuShaderModule* shader_linear_vs{};
    GpuShaderModule* shader_image_vs{};
    GpuShaderModule* shader_scene_vs{};
    GpuShaderModule* shader_solid_blend_vs{};
    GpuShaderModule* shader_radial_blend_vs{};
    GpuShaderModule* shader_linear_blend_vs{};
    GpuShaderModule* shader_image_blend_vs{};
    GpuShaderModule* shader_scene_blend_vs{};
    GpuShaderModule* shader_scene_compose_vs{};
    GpuShaderModule* shader_blit_vs{};
    GpuShaderModule* shader_shadow_vs{};
    GpuShaderModule* shader_effects_vs{};
    // fragment shaders
    GpuShaderModule* shader_stencil_fs{};
    GpuShaderModule* shader_depth_fs{};
    GpuShaderModule* shader_solid_fs{};
    GpuShaderModule* shader_radial_fs{};
    GpuShaderModule* shader_linear_fs{};
    GpuShaderModule* shader_image_fs{};
    GpuShaderModule* shader_scene_fs{};
    GpuShaderModule* shader_solid_blend_fs[18]{};
    GpuShaderModule* shader_radial_blend_fs[18]{};
    GpuShaderModule* shader_linear_blend_fs[18]{};
    GpuShaderModule* shader_image_blend_fs[18]{};
    GpuShaderModule* shader_scene_blend_fs[18]{};
    GpuShaderModule* shader_scene_compose_fs[11]{};
    GpuShaderModule* shader_blit_fs{};
    GpuShaderModule* shader_blit_fs_unpremultiplied{};
    GpuShaderModule* shader_shadow_fs{};
    GpuShaderModule* shader_effects_fs{};
    GpuShaderModule* shader_effects_fs_gaussian_horz{};
    GpuShaderModule* shader_effects_fs_fill{};
    GpuShaderModule* shader_effects_fs_tint{};
    GpuShaderModule* shader_effects_fs_tritone{};

public:
    // pipelines stencil markup
    GpuRenderPipeline* nonzero{};
    GpuRenderPipeline* evenodd{};
    GpuRenderPipeline* direct{};
    // pipelines clip path markup
    GpuRenderPipeline* copy_stencil_to_depth{};        // depth 0.50, clear stencil
    GpuRenderPipeline* copy_stencil_to_depth_interm{}; // depth 0.75, clear stencil
    GpuRenderPipeline* copy_depth_to_stencil{};        // depth 0.50 and 0.75, update stencil
    GpuRenderPipeline* merge_depth_stencil{};          // depth 0.75, update stencil
    GpuRenderPipeline* clear_depth{};                  // depth 1.00, clear stencil
    // pipelines normal blend
    GpuRenderPipeline* solid{};
    GpuRenderPipeline* radial{};
    GpuRenderPipeline* linear{};
    GpuRenderPipeline* solid_conv{};  // convex geometry (no stencil)
    GpuRenderPipeline* radial_conv{}; // convex geometry (no stencil)
    GpuRenderPipeline* linear_conv{}; // convex geometry (no stencil)
    GpuRenderPipeline* image{};
    GpuRenderPipeline* scene{};
    // pipelines custom blend
    GpuRenderPipeline* solid_blend[18]{};
    GpuRenderPipeline* radial_blend[18]{};
    GpuRenderPipeline* linear_blend[18]{};
    GpuRenderPipeline* image_blend[18]{};
    GpuRenderPipeline* scene_blend[18]{};
    // pipelines compose
    GpuRenderPipeline* scene_compose[11]{};
    // pipeline blit
    GpuRenderPipeline* blit{};
    GpuRenderPipeline* blit_unpremultiplied{};
    // effects
    GpuRenderPipeline* gaussian_vert{};
    GpuRenderPipeline* gaussian_horz{};
    GpuRenderPipeline* dropshadow{};
    GpuRenderPipeline* fill_effect{};
    GpuRenderPipeline* tint_effect{};
    GpuRenderPipeline* tritone_effect{};

private:
    void releaseGraphicHandles(GpuDevice* device);
    GpuShaderModule* createShaderModule(GpuDevice* device, const char* label, const char* code,
                                         GpuShaderStage stage, const char* entryPoint);
    GpuRenderPipeline* createRenderPipeline(
        GpuDevice* device, const char* pipelineLabel,
        GpuShaderModule* vertexShader, GpuShaderModule* fragmentShader,
        const GpuVertexBufferLayout* vertexBufferLayouts, uint32_t vertexBufferLayoutsCount,
        GpuColorWriteMask writeMask, GpuTextureFormat colorTargetFormat, GpuBlendState blendState,
        GpuDepthStencilState depthStencilState, uint32_t sampleCount);
    GpuComputePipeline* createComputePipeline(
        GpuDevice* device, const char* pipelineLabel,
        GpuShaderModule* computeShader);

    GpuDepthStencilState makeDepthStencilState(
        GpuCompareOp depthCompare, bool depthWriteEnabled,
        GpuCompareOp stencilFunction, GpuStencilOp stencilOperation);
    GpuDepthStencilState makeDepthStencilState(
        GpuCompareOp depthCompare, bool depthWriteEnabled,
        GpuCompareOp stencilFunctionFrnt, GpuStencilOp stencilOperationFrnt,
        GpuCompareOp stencilFunctionBack, GpuStencilOp stencilOperationBack);
public:
    void initialize(GpuDevice* device);
    void release(GpuDevice* device);
};

} // namespace tvg

#endif // _TVG_WG_PIPELINES_H_
