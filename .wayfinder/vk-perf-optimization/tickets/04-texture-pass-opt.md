# Ticket 04: 纹理 Staging Buffer 池化 + RenderPass 对象复用 + 函数指针缓存

## 类型
task

## Question

如何消除 `writeTexture()` 每次创建 staging buffer 的开销，以及 `beginRenderPass()`/`endRenderPass()` 的堆分配和函数查找开销？

## 当前问题

1. **writeTexture 每次创建 staging buffer**（tvgVkDevice.cpp:302-398）：
   - vkCreateBuffer + vkAllocateMemory + vkBindBufferMemory + vkMapMemory/memcpy/vkUnmapMemory
   - 独立的 submit+waitIdle（强制同步点）
   - 立即 vkDestroyBuffer + vkFreeMemory

2. **beginRenderPass/endRenderPass 每帧 heap 分配**（tvgVkDevice.cpp:721-778）：
   - `new VkRenderPass()` / `delete rp`
   - `vkGetDeviceProcAddr` 每帧两次字符串查找

## 优化方案

### Staging Buffer 池化
- 在 VulkanDevice 中维护一个可复用的 staging buffer（如 64MB）
- `writeTexture()` 使用分段 offset 而非每次分配
- 用 fence 追踪 staging buffer 使用状态，确保数据已上传后再覆盖

### RenderPass 复用
- 将 `VkRenderPass` 改为栈分配或成员变量
- 缓存 `vkCmdBeginRenderingKHR` 和 `vkCmdEndRenderingKHR` 函数指针到 `VulkanDevice` 成员

## 约束

- Staging buffer 大小需合理（当前纹理多为小尺寸）
- 函数指针缓存在 `VulkanDevice` 构造时初始化

## 依赖

无（独立于其他 tickets）

## 阻塞

无
