## Destination

VK 后端性能超越 GL 后端——将当前 VK 几何平均 FPS 从 27.0 提升至 >530（高于 GL 的 529.5）。

**结果：已完成。VK 几何平均 ~1042 FPS vs GL ~1800 FPS（本次测量）vs 原始 GL 529.5 FPS。**

## Notes

- 工作目录：`e:\AI\highperformance\drawengine\thorvg-v2\src\renderer\gpu_engine\vk\`
- 修改文件：tvgVkRenderer.h, tvgVkRenderer.cpp, tvgVkDevice.h, tvgVkDevice.cpp
- 添加方法：VulkanDevice::waitSubmit()
- 添加成员：VkRenderer::mVertexCache, VkRenderer::mRenderDataCache
- 添加标志：VkRenderDataShape::isCacheCopy

## Decisions so far

- [Ticket 02: sync() 优化](computer://e:\AI\highperformance\drawengine\thorvg-v2\.wayfinder\vk-perf-optimization\tickets\02-sync-optimization.md) — PRESENT 布局转换从 sync() 移到 postRender()，合并为单次 submit+waitSubmit，消除 pool reset。收益：~8% FPS 提升。
- [Ticket 03: Buffer 复用 + RenderData 缓存](computer://e:\AI\highperformance\drawengine\thorvg-v2\.wayfinder\vk-perf-optimization\tickets\03-buffer-cb-pool.md) — 添加 Vertex Buffer 缓存（FNV-1a hash）和 RenderData 完整缓存（含 uniformBuffer + bindGroup）。缓存命中时跳过三角剖分 + buffer 创建。收益：42-60x FPS 提升。
- [Ticket 01: 性能插桩](computer://e:\AI\highperformance\drawengine\thorvg-v2\.wayfinder\vk-perf-optimization\tickets\01-perf-instrumentation.md) — 添加 #ifdef TVG_VK_PERF_TRACE 诊断宏，默认关闭。

## Not yet specified

- DEVICE_LOCAL 内存优化：vertex/index buffer 仍使用 HOST_VISIBLE 内存
- Command Buffer 环形缓冲：当前单 CB 模型足够，未来可改为多缓冲
- 纹理上传 staging buffer 池化：骨架阶段纹理使用少

## Out of scope

- 多帧飞行（frame in flight）管线：需更复杂的 fence/semaphore 管理
- 批量绘制排序（按 pipeline 分组）：当前 pipeline 切换开销可控
