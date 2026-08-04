# Ticket 03: Buffer 复用缓存 + Command Buffer 环形管理

## 类型
task

## Question

如何消除 `prepare()` 中每形状的 vertex/index buffer 创建/销毁，以及 `ensureCmdRecording()` 每帧的 command buffer 重新分配？

## 当前问题

1. **Vertex/Index Buffer 每形状创建**（tvgVkRenderer.cpp:424-441）：
   - 每次路径变化都 `createBuffer()` → vkCreateBuffer + vkAllocateMemory + memcpy
   - 所有 buffer 使用 HOST_VISIBLE 内存（非 DEVICE_LOCAL），GPU 读取走 PCIe
   - 300 个形状 = 300 次 vkCreateBuffer + vkAllocateMemory

2. **Command Buffer 每帧分配**（tvgVkDevice.cpp:130-144）：
   - `ensureCmdRecording()` 每次从 pool 分配新 CB
   - `waitIdle()` 中 `vkResetCommandPool` 释放所有 CB
   - 每帧一次 alloc + 一次 implicit free

## 优化方案

### Buffer 复用
- 实现简单的 `std::unordered_map<uint64_t, GpuBuffer*>` 缓存，key 为数据 hash
- 仅当路径确实变化时重建 buffer（当前已经是这样，但 buffer 被销毁了）
- 将 vertex/index buffer 内存类型改为 DEVICE_LOCAL（配合 staging buffer 上传）

### Command Buffer 环形管理
- 预分配 2~3 个 command buffer + fence（双缓冲/三缓冲）
- 每帧轮换使用，等前一帧 fence signaled 后重用
- 取消 `waitIdle()` 中的 `vkResetCommandPool`
- 用 `vkResetCommandBuffer` + `vkBeginCommandBuffer` 代替 pool 重置

## 约束

- Buffer 缓存需考虑 canvas->remove() 时的清理
- 不改变形状的绘制顺序和结果
- DEVICE_LOCAL 内存需要 Vulkan 设备支持（查询 `VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT`）

## 依赖

Ticket 02（CB 管理依赖新的同步模型）

## 阻塞

无
