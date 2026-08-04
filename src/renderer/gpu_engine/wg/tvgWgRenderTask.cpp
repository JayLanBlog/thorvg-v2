/*
 * Copyright (c) 2026 ThorVG project. All rights reserved.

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

#include "tvgWgRenderTask.h"
#include <iostream>

//***********************************************************************
// WgPaintTask
//***********************************************************************

void WgPaintTask::run(GpuDevice* device, WgCompositor& compositor)
{
    if (renderData->type() == tvg::Type::Shape)
        compositor.renderShape(device, (WgRenderDataShape*)renderData, blendMethod);
    if (renderData->type() == tvg::Type::Picture)
        compositor.renderImage(device, (WgRenderDataPicture*)renderData, blendMethod);
    else assert(true);
}

//***********************************************************************
// WgSceneTask
//***********************************************************************

void WgSceneTask::run(GpuDevice* device, WgCompositor& compositor)
{
    // begin the render pass for the current scene and clear the target content
    compositor.beginRenderPassMS(device, renderTarget, true);
    // run all children (scenes and shapes)
    runChildren(device, compositor);
    // we must to end current render pass for current scene
    compositor.endRenderPass(device);
    // we must to apply effect for current scene
    if (effect)
        runEffect(device, compositor);
    // there's no point in continuing if the scene has no destination target (e.g., the root scene)
    if (!renderTargetDst) return;
    // apply scene blending
    if (compose->method == MaskMethod::None) {
        compositor.beginRenderPassMS(device, renderTargetDst, false);
        compositor.renderScene(device, renderTarget, compose);
    // apply scene composition (for scenes, that have a handle to mask)
    } else if (renderTargetMsk) {
        compositor.beginRenderPassMS(device, renderTargetDst, false);
        compositor.composeScene(device, renderTarget, renderTargetMsk, compose);
    }
}


void WgSceneTask::runChildren(GpuDevice* device, WgCompositor& compositor)
{
    ARRAY_FOREACH(task, children) {
        WgRenderTask* renderTask = *task;
        // we need to restore current render pass without clear
        compositor.beginRenderPassMS(device, renderTarget, false);
        // run children (shape or scene)
        renderTask->run(device, compositor);
    }
}


void WgSceneTask::runEffect(GpuDevice* device, WgCompositor& compositor)
{
    assert(effect);
    switch (effect->type) {
        case SceneEffect::GaussianBlur: compositor.gaussianBlur(device, renderTarget, (RenderEffectGaussianBlur*)effect, compose); break;
        case SceneEffect::DropShadow: compositor.dropShadow(device, renderTarget, (RenderEffectDropShadow*)effect, compose); break;
        case SceneEffect::Fill: compositor.fillEffect(device, renderTarget, (RenderEffectFill*)effect, compose); break;
        case SceneEffect::Tint: compositor.tintEffect(device, renderTarget, (RenderEffectTint*)effect, compose); break;
        case SceneEffect::Tritone : compositor.tritoneEffect(device, renderTarget, (RenderEffectTritone*)effect, compose); break;
        default: break;
    }
}
