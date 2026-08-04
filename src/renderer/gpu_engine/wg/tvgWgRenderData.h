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

#ifndef _TVG_WG_RENDER_DATA_H_
#define _TVG_WG_RENDER_DATA_H_

#include "tvgWgPipelines.h"
#include "tvgWgGeometry.h"
#include "tvgWgShaderTypes.h"
#include "tvgWgBindGroups.h"
#include "../dawn/tvgDawnDevice.h"

struct WgTextureMgr;

struct WgImageData {
    tvg::GpuTexture* texture{};
    tvg::GpuTexture* textureView{};
    tvg::GpuBindGroup* bindGroup{};

    void update(tvg::GpuDevice* device, const RenderSurface* surface, FilterMethod filter);
    void update(tvg::GpuDevice* device, const Fill* fill);
    void release(tvg::GpuDevice* device);
};

enum class WgRenderSettingsType { None = 0, Solid = 1, Linear = 2, Radial = 3 };
enum class WgRenderRasterType { Solid = 0, Gradient, Image };

struct WgRenderSettings
{
    uint32_t bindGroupInd{};
    // Solid path: per-draw index into the instance-rate vec4 color stream.
    uint32_t solidColorInd{};
    WgShaderTypePaintSettings settings;
    WgShaderTypeVec4f solidColor;
    WgImageData gradientData;
    WgRenderSettingsType fillType{};
    WgRenderRasterType rasterType{};
    float opacityMultiplier = 1.0f;
    float opacity = 1.0f;
    bool skip{};

    void bakeSolidColor();
    void update(tvg::GpuDevice* device, tvg::ColorSpace cs, uint8_t opacity);
    void update(tvg::GpuDevice* device, const Fill* fill, const Matrix* modelTransform, bool updateColorRamp);
    void update(tvg::GpuDevice* device, const RenderColor& c);
    void release(tvg::GpuDevice* device);
};

struct WgRenderDataPaint
{
    BBox aabb{{},{}};
    RenderRegion viewport{};
    Array<WgRenderDataPaint*> clips;
    Matrix transform;

    virtual ~WgRenderDataPaint() {};
    virtual void release(tvg::GpuDevice* device);
    virtual Type type() { return Type::Undefined; };

    void updateClips(const Array<RenderData>& clips);
};

struct WgRenderDataShape: public WgRenderDataPaint
{
    WgRenderSettings renderSettingsShape{};
    WgRenderSettings renderSettingsStroke{};
    WgMeshData meshBBox{};
    WgMeshData meshShape{};
    WgMeshData meshShapeBBox{};
    WgMeshData meshStrokes{};
    WgMeshData meshStrokesBBox{};
    bool strokeFirst{};
    FillRule fillRule{};
    bool convex{};
    BBox bbox;
    uint32_t strokeViewMatInd{};

    void updateBBox(BBox bb);
    void updateAABB() { aabb = bbox; }
    void updateVisibility(const RenderShape& rshape, uint8_t opacity);
    void updateMeshes(const RenderShape& rshape, RenderUpdateFlag flag, const Matrix& matrix);
    void releaseMeshes();
    void release(tvg::GpuDevice* device) override;
    Type type() override { return Type::Shape; };
};

class WgRenderDataShapePool {
private:
    Array<WgRenderDataShape*> mPool;
    Array<WgRenderDataShape*> mList;
public:
    WgRenderDataShape* allocate(tvg::GpuDevice* device);
    void free(tvg::GpuDevice* device, WgRenderDataShape* renderData);
    void release(tvg::GpuDevice* device);
};

struct WgRenderDataPicture: public WgRenderDataPaint
{
    WgRenderSettings renderSettings{};
    tvg::GpuTexture* imageTexture{};
    tvg::GpuBindGroup* imageBindGroup{};
    const RenderSurface* imageSource = nullptr;
    FilterMethod imageFilter = FilterMethod::Bilinear;
    uint16_t imageStamp = 0;
    WgMeshData meshData{};

    void updateSurface(const RenderSurface* surface, const Matrix& transform);
    void setImage(tvg::GpuTexture* texture, tvg::GpuBindGroup* bindGroup, const RenderSurface* surface, FilterMethod filter, uint16_t stamp);
    void releaseTexture(WgTextureMgr& textures, tvg::GpuDevice* device);
    void clearImage();
    void release(tvg::GpuDevice* device) override;
    Type type() override { return Type::Picture; };
};

class WgRenderDataPicturePool {
private:
    Array<WgRenderDataPicture*> mPool;
    Array<WgRenderDataPicture*> mList;
public:
    WgRenderDataPicture* allocate(tvg::GpuDevice* device);
    void free(tvg::GpuDevice* device, WgRenderDataPicture* dataPicture);
    void release(tvg::GpuDevice* device);
};

// gaussian blur, drop shadow, fill, tint, tritone
#define WG_GAUSSIAN_MAX_LEVEL 3
struct WgRenderDataEffectParams
{
    tvg::GpuBindGroup* bindGroupParams{};
    tvg::GpuBuffer* bufferParams{};
    uint32_t extend{};
    Point offset{};

    void update(tvg::GpuDevice* device, WgShaderTypeEffectParams& effectParams);
    void update(tvg::GpuDevice* device, RenderEffectGaussianBlur* gaussian, const Matrix& transform);
    void update(tvg::GpuDevice* device, RenderEffectDropShadow* dropShadow, const Matrix& transform);
    void update(tvg::GpuDevice* device, RenderEffectFill* fill);
    void update(tvg::GpuDevice* device, RenderEffectTint* tint);
    void update(tvg::GpuDevice* device, RenderEffectTritone* tritone);
    void release(tvg::GpuDevice* device);
};

// effect params pool
class WgRenderDataEffectParamsPool {
private:
    // pool contains all created but unused render data for params
    Array<WgRenderDataEffectParams*> mPool;
    // list contains all created render data for params
    // to ensure that all created instances will be released
    Array<WgRenderDataEffectParams*> mList;
public:
    WgRenderDataEffectParams* allocate(tvg::GpuDevice* device);
    void free(tvg::GpuDevice* device, WgRenderDataEffectParams* renderData);
    void release(tvg::GpuDevice* device);
};

class WgStageBufferGeometry {
private:
    Array<uint8_t> vbuffer;
    Array<uint8_t> ibuffer;
public:
    tvg::GpuBuffer* vbuffer_gpu{};
    tvg::GpuBuffer* ibuffer_gpu{};

    void append(WgMeshData* meshData);
    void append(WgRenderDataShape* renderDataShape);
    void append(WgRenderDataPicture* renderDataPicture);
    void initialize(tvg::GpuDevice* device){};
    void release(tvg::GpuDevice* device);
    void clear();
    void flush(tvg::GpuDevice* device);
};

class WgStageBufferSolidColor {
private:
    Array<WgShaderTypeVec4f> vbuffer;
public:
    tvg::GpuBuffer* vbuffer_gpu{};

    uint32_t append(const WgShaderTypeVec4f& value) {
        vbuffer.push(value);
        return vbuffer.count - 1;
    }

    void release(tvg::GpuDevice* device);
    void clear();
    void flush(tvg::GpuDevice* device);
};

// typed uniform stage buffer with related bind groups handling
template<typename T>
class WgStageBufferUniform {
private:
    Array<T> ubuffer;
    tvg::GpuBuffer* ubuffer_gpu{};
    Array<tvg::GpuBindGroup*> bbuffer;
public:
    // append uniform data to cpu staged buffer and return related bind group index
    uint32_t append(const T& value) {
        ubuffer.push(value);
        return ubuffer.count - 1;
    }

    void flush(tvg::GpuDevice* device) {
        // flush data to gpu buffer from cpu memory including reserved data to prevent future gpu buffer reallocations
        auto size = ubuffer.reserved * sizeof(T);
        bool bufferChanged;
        if (!ubuffer_gpu) {
            GpuBufferDesc desc{ .size = size, .usage = GpuBufferUsage::Uniform, .initialData = (void*)ubuffer.data };
            ubuffer_gpu = device->createBuffer(desc);
            bufferChanged = true;
        } else {
            device->writeBuffer(ubuffer_gpu, 0, (void*)ubuffer.data, size);
            bufferChanged = false;
        }
        // if gpu buffer handle was changed we must to remove all created binding groups
        if (bufferChanged) releaseBindGroups(device);
        // allocate bind groups for all new data items
        for (uint32_t i = bbuffer.count; i < ubuffer.count; i++)
            bbuffer.push(WgBindGroupLayouts{}.createBindGroupBuffer1Un(device, ubuffer_gpu, i*sizeof(T), sizeof(T)));
        assert(bbuffer.count >= ubuffer.count);
    }

    // please, use index that was returned from append method
    tvg::GpuBindGroup* operator[](const uint32_t index) const {
        return bbuffer[index];
    }

    void clear() {
        ubuffer.clear();
    }

    void release(tvg::GpuDevice* device) {
        device->destroyBuffer(ubuffer_gpu);
        ubuffer_gpu = nullptr;
        releaseBindGroups(device);
    }

    void releaseBindGroups(tvg::GpuDevice* device) {
        ARRAY_FOREACH(p, bbuffer)
            device->destroyBindGroup(*p);
        bbuffer.clear();
    }
};


struct WgIntersector
{
    bool isPointInTriangle(const Point& p, const Point& a, const Point& b, const Point& c);
    bool isPointInTris(const Point& p, const WgMeshData& mesh);
    bool isPointInMesh(const Point& p, const WgMeshData& mesh);
    bool intersectClips(const Point& pt, const Array<WgRenderDataPaint*>& clips);
    bool intersectShape(const RenderRegion region, const WgRenderDataShape* shape);
    bool intersectImage(const RenderRegion region, const WgRenderDataPicture* image);
};

#endif // _TVG_WG_RENDER_DATA_H_
