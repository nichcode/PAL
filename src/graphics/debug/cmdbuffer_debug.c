/**
 * Copyright (C) 2025-2026 Nicholas Agbo <agbonicholas04@gmail.com>
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include "debug_helper.h"
#include "pal2/graphics/cmdbuffer.h"
#include <string.h>

PalResult PAL_CALL createCommandPoolDebug(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** pool)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_COMMAND_POOL_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;
    QueueDebug* queueDebug = (QueueDebug*)queue;

    CommandPoolDebug* poolDebug = palAllocate(g_Debug.allocator, sizeof(CommandPoolDebug), 0);
    if (!poolDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(poolDebug, 0, sizeof(CommandPoolDebug));

    PalCommandPool* tmpPool = nullptr;
    PalResult result = inner->backend->vtbl1->createCommandPool(inner, queueDebug->base.inner, &tmpPool);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, poolDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpPool->backend = inner->backend;
    poolDebug->base.backend = deviceDebug->base.backend;
    poolDebug->base.device = deviceDebug;
    poolDebug->base.inner = tmpPool;
    poolDebug->base.type = PAL_NATIVE_HANDLE_TYPE_COMMAND_POOL;

    incrementCounter(&deviceDebug->childObjectCount);
    *pool = (PalCommandPool*)poolDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyCommandPoolDebug(PalCommandPool* pool)
{
    CommandPoolDebug* poolDebug = (CommandPoolDebug*)pool;
    PalCommandPool* inner = poolDebug->base.inner;
    DeviceDebug* deviceDebug = poolDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_COMMAND_POOL_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    if (poolDebug->allocatedBufferCount > 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_DESTROY_COMMAND_POOL_COMMAND_POOL_BUFFERS_NOT_FREED,
            "\n  [pool=%p]\n  [allocatedBufferCount=%u]",
            (const void*)pool,
            poolDebug->allocatedBufferCount);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return;
    }

    inner->backend->vtbl1->destroyCommandPool(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, poolDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

PalResult PAL_CALL allocateCommandBufferDebug(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** cmdBuffer)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    CommandPoolDebug* poolDebug = (CommandPoolDebug*)pool;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_ALLOCATE_COMMAND_BUFFER_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    ENTER_DEBUG_OBJECT(
        poolDebug,
        DEBUG_VUID_ALLOCATE_COMMAND_BUFFER_COMMAND_POOL_CONCURRENT_ACCESS,
        "\n  [pool=%p]",
        (const void*)pool);

    PalDevice* inner = deviceDebug->base.inner;

    CommandBufferDebug* cmdBufferDebug = palAllocate(g_Debug.allocator, sizeof(CommandBufferDebug), 0);
    if (!cmdBufferDebug) {
        LEAVE_DEBUG_OBJECT(poolDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(cmdBufferDebug, 0, sizeof(CommandBufferDebug));

    PalCommandBuffer* tmpCmdBuffer = nullptr;
    PalResult result = inner->backend->vtbl1->allocateCommandBuffer(inner, poolDebug->base.inner, type, &tmpCmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, cmdBufferDebug);
        LEAVE_DEBUG_OBJECT(poolDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpCmdBuffer->backend = inner->backend;
    cmdBufferDebug->base.backend = deviceDebug->base.backend;
    cmdBufferDebug->base.device = deviceDebug;
    cmdBufferDebug->base.inner = tmpCmdBuffer;
    cmdBufferDebug->base.type = PAL_NATIVE_HANDLE_TYPE_COMMAND_BUFFER;

    cmdBufferDebug->pool = poolDebug;
    cmdBufferDebug->type = type;
    cmdBufferDebug->state = COMMAND_BUFFER_STATE_INITIAL;

    poolDebug->allocatedBufferCount++;
    *cmdBuffer = (PalCommandBuffer*)cmdBufferDebug;
    LEAVE_DEBUG_OBJECT(poolDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL freeCommandBufferDebug(PalCommandBuffer* cmdBuffer)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    CommandPoolDebug* poolDebug = cmdBufferDebug->pool;

    ENTER_DEBUG_OBJECT(
        poolDebug,
        DEBUG_VUID_FREE_COMMAND_BUFFER_COMMAND_POOL_CONCURRENT_ACCESS,
        "\n  [pool=%p]",
        (const void*)poolDebug);

    if (cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat) {
        palFree(g_Debug.allocator, cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat);
    }

    if (cmdBufferDebug->secondaryRenderingInfo.colorAttachmentsFormat) {
        palFree(g_Debug.allocator, cmdBufferDebug->secondaryRenderingInfo.colorAttachmentsFormat);
    }

    inner->backend->vtbl1->freeCommandBuffer(inner);
    poolDebug->allocatedBufferCount--;
    palFree(g_Debug.allocator, cmdBufferDebug);
    LEAVE_DEBUG_OBJECT(poolDebug);
}

PalResult PAL_CALL resetCommandBufferDebug(PalCommandBuffer* cmdBuffer)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_RESET_COMMAND_BUFFER_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;

    PalResult result = inner->backend->vtbl1->resetCommandBuffer(inner);
    if (result == PAL_RESULT_SUCCESS) {
        cmdBufferDebug->state = COMMAND_BUFFER_STATE_RESET;
        cmdBufferDebug->boundGraphicsPipeline = nullptr;
        cmdBufferDebug->boundComputePipeline = nullptr;
        cmdBufferDebug->boundRayTracingPipeline = nullptr;
        cmdBufferDebug->isInsideRenderingPass = PAL_FALSE;
        cmdBufferDebug->hasSecondaryRenderingInfo = PAL_FALSE;

        if (cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat) {
            palFree(g_Debug.allocator, cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat);
            memset(&cmdBufferDebug->activeRenderingInfo, 0, sizeof(PalRenderingLayoutInfo));
        }

        if (cmdBufferDebug->secondaryRenderingInfo.colorAttachmentsFormat) {
            palFree(g_Debug.allocator, cmdBufferDebug->secondaryRenderingInfo.colorAttachmentsFormat);
            memset(&cmdBufferDebug->secondaryRenderingInfo, 0, sizeof(PalRenderingLayoutInfo));
        }
    }

    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
    return result;
}

PalResult PAL_CALL submitCommandBufferDebug(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)info->cmdBuffer;
    QueueDebug* queueDebug = (QueueDebug*)queue;

    ENTER_DEBUG_OBJECT(
        queueDebug,
        DEBUG_VUID_SUBMIT_COMMAND_BUFFER_QUEUE_CONCURRENT_ACCESS,
        "\n  [queue=%p]",
        (const void*)queue);

    PalQueue* inner = queueDebug->base.inner;

    PalSemaphore* waitSemaphoreInner = nullptr;
    PalSemaphore* signalSemaphoreInner = nullptr;
    PalFence* fenceInner = nullptr;

    if (cmdBufferDebug->state == COMMAND_BUFFER_STATE_RECORDING) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_SUBMIT_COMMAND_BUFFER_CMDBUFFER_RECORDING,
            "\n  [queue=%p]\n  [cmdBuffer=%p]",
            (const void*)queue,
            (const void*)info->cmdBuffer);
        LEAVE_DEBUG_OBJECT(queueDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->fence) {
        FenceDebug* tmp = (FenceDebug*)info->fence;
        fenceInner = tmp->base.inner;
    }

    if (info->waitSemaphore) {
        SemaphoreDebug* tmp = (SemaphoreDebug*)info->waitSemaphore;
        waitSemaphoreInner = tmp->base.inner;
    }

    if (info->signalSemaphore) {
        SemaphoreDebug* tmp = (SemaphoreDebug*)info->signalSemaphore;
        signalSemaphoreInner = tmp->base.inner;
    }

    PalCommandBufferSubmitInfo innerSubmitInfo = {0};
    innerSubmitInfo.waitValue = info->waitValue;
    innerSubmitInfo.signalValue = info->signalValue;
    innerSubmitInfo.cmdBuffer = cmdBufferDebug->base.inner;
    innerSubmitInfo.waitSemaphore = waitSemaphoreInner;
    innerSubmitInfo.signalSemaphore = signalSemaphoreInner;
    innerSubmitInfo.fence = fenceInner;
    innerSubmitInfo.waitStages = info->waitStages;
    innerSubmitInfo.signalStages = info->signalStages;

    PalResult result = inner->backend->vtbl1->submitCommandBuffer(inner, &innerSubmitInfo);
    LEAVE_DEBUG_OBJECT(queueDebug);
    return result;
}