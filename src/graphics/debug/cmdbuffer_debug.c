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

PalResult PAL_CALL createCommandPoolDebug(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** pool)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    QueueDebug* queueDebug = (QueueDebug*)queue;

    CommandPoolDebug* poolDebug = palAllocate(g_Debug.allocator, sizeof(CommandPoolDebug), 0);
    if (!poolDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalCommandPool* basePool = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createCommandPool(
        deviceDebug->base,
        queueDebug->base,
        &basePool);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, poolDebug);
        return result;
    }

    poolDebug->backend = &g_DebugBackend;
    poolDebug->adapter = deviceDebug->adapter;
    poolDebug->base = basePool;
    poolDebug->device = deviceDebug;
    poolDebug->queue = queueDebug;
    poolDebug->unfreedBufferCount = 0;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *pool = (PalCommandPool*)poolDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyCommandPoolDebug(PalCommandPool* pool)
{
    CommandPoolDebug* poolDebug = (CommandPoolDebug*)pool;
    DeviceDebug* deviceDebug = poolDebug->device;

    if (poolDebug->unfreedBufferCount > 0) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_DESTROY_COMMAND_POOL_UNFREED_BUFFERS,
            (void*)pool,
            poolDebug->unfreedBufferCount);
    }

    deviceDebug->base->backend->vtbl1->destroyCommandPool(poolDebug->base);

    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, poolDebug);
}

PalResult PAL_CALL allocateCommandBufferDebug(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** cmdBuffer)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    CommandPoolDebug* poolDebug = (CommandPoolDebug*)pool;

    CommandBufferDebug* cmdDebug = palAllocate(g_Debug.allocator, sizeof(CommandBufferDebug), 0);
    if (!cmdDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalCommandBuffer* baseCmd = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->allocateCommandBuffer(
        deviceDebug->base,
        poolDebug->base,
        type,
        &baseCmd);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, cmdDebug);
        return result;
    }

    cmdDebug->backend = &g_DebugBackend;
    cmdDebug->adapter = deviceDebug->adapter;
    cmdDebug->base = baseCmd;
    cmdDebug->device = deviceDebug;
    cmdDebug->pool = poolDebug;
    cmdDebug->type = type;

    cmdDebug->state = CMD_BUFFER_STATE_INITIAL;
    cmdDebug->inRenderPass = PAL_FALSE;
    cmdDebug->hasRenderPassInheritance = PAL_FALSE;
    cmdDebug->inheritedLayout = (PalRenderingLayoutInfo){0};
    cmdDebug->inheritedColorFormats = nullptr;
    cmdDebug->boundPipeline = nullptr;

    poolDebug->unfreedBufferCount++;
    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *cmdBuffer = (PalCommandBuffer*)cmdDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL freeCommandBufferDebug(PalCommandBuffer* cmdBuffer)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    CommandPoolDebug* poolDebug = cmdDebug->pool;
    DeviceDebug* deviceDebug = cmdDebug->device;

    deviceDebug->base->backend->vtbl1->freeCommandBuffer(cmdDebug->base);

    palFree(g_Debug.allocator, cmdDebug->activeRenderPassColorFormats);
    cmdDebug->activeRenderPassColorFormats = nullptr;
    cmdDebug->activeRenderPassLayout = (PalRenderingLayoutInfo){0};

    palFree(g_Debug.allocator, cmdDebug->inheritedColorFormats);
    poolDebug->unfreedBufferCount--;
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, cmdDebug);
}

PalResult PAL_CALL resetCommandBufferDebug(PalCommandBuffer* cmdBuffer)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;

    PalResult result = cmdDebug->device->base->backend->vtbl1->resetCommandBuffer(cmdDebug->base);
    if (result == PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, cmdDebug->inheritedColorFormats);
        cmdDebug->inheritedColorFormats = nullptr;
        cmdDebug->hasRenderPassInheritance = PAL_FALSE;
        cmdDebug->inheritedLayout = (PalRenderingLayoutInfo){0};
        cmdDebug->state = CMD_BUFFER_STATE_INITIAL;
        cmdDebug->inRenderPass = PAL_FALSE;
        cmdDebug->boundPipeline = nullptr;

        palFree(g_Debug.allocator, cmdDebug->activeRenderPassColorFormats);
        cmdDebug->activeRenderPassColorFormats = nullptr;
        cmdDebug->activeRenderPassLayout = (PalRenderingLayoutInfo){0};
    }

    return result;
}

PalResult PAL_CALL submitCommandBufferDebug(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)info->cmdBuffer;
    SemaphoreDebug* waitSemDebug = (SemaphoreDebug*)info->waitSemaphore;
    SemaphoreDebug* signalSemDebug = (SemaphoreDebug*)info->signalSemaphore;
    FenceDebug* fenceDebug = (FenceDebug*)info->fence;

    if (cmdDebug->state == CMD_BUFFER_STATE_RECORDING) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_SUBMIT_COMMAND_BUFFER_STILL_RECORDING, (void*)info->cmdBuffer);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalCommandBufferSubmitInfo unwrappedInfo = *info;
    unwrappedInfo.cmdBuffer = cmdDebug->base;
    unwrappedInfo.waitSemaphore = waitSemDebug ? waitSemDebug->base : nullptr;
    unwrappedInfo.signalSemaphore = signalSemDebug ? signalSemDebug->base : nullptr;
    unwrappedInfo.fence = fenceDebug ? fenceDebug->base : nullptr;

    PalResult result = queueDebug->base->backend->vtbl1->submitCommandBuffer(queueDebug->base, &unwrappedInfo);

    if (result == PAL_RESULT_SUCCESS) {
        cmdDebug->state = CMD_BUFFER_STATE_PENDING;
        if (waitSemDebug) {
            waitSemDebug->inUseCount++;
        }

        if (signalSemDebug) {
            signalSemDebug->inUseCount++;
        }

        if (fenceDebug) {
            fenceDebug->inUseCount++;
        }
    }

    return result;
}