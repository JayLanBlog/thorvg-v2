# Ticket 02: 修复 sync() 双轮 submit+waitIdle — 合并布局转换到单次 submit

## 类型
task

## Question

如何消除 `sync()` 中两次 `submit()+waitIdle()` 造成的 CPU-GPU 完全串行化？

## 当前问题（tvgVkRenderer.cpp:745-776）

```cpp
bool VkRenderer::sync() {
    mDevice->submit();       // End CB → vkQueueSubmit → fence
    mDevice->waitIdle();     // vkWaitForFences(INFINITE) → vkResetCommandPool

    // Swapchain 路径再来一轮独立的 submit+waitIdle
    if (mExternalTexture) {
        vkDev->ensureCmdRecording();  // 再分配新 CB
        // ... 布局转换 COLOR_ATTACHMENT → PRESENT_SRC ...
        mDevice->submit();
        mDevice->waitIdle();
    }
    return true;
}
```

两个问题：
1. 两次 `waitIdle(INFINITE)` 使 CPU 空等 GPU，无帧间重叠
2. 布局转换在独立 CB 中执行，完全可以合入渲染 CB

## 优化方案

1. 布局转换 barrier 移到 `postRender()` 中，在 `vkCmdEndRenderingKHR` 之后、`vkEndCommandBuffer` 之前
2. `sync()` 只做一次 submit（不 waitIdle），用 fence 检查完成状态
3. waitIdle 中的 command pool 重置改为仅重置单个 CB（`vkFreeCommandBuffers`），不重置整个 pool

## 约束

- 不改变渲染结果（布局语义保持不变）
- 验证 swapchain 路径和非 swapchain 路径都正确
- 内部纹理路径（benchmark 用例）必须覆盖

## 依赖

Ticket 01 (需要插桩工具验证优化效果)

## 阻塞

Ticket 03（CB 管理依赖同步模型的改变）
