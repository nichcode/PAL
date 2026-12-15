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
#include "pal2/graphics/queue.h"

#include "debug_helper.h"
#include "pal2/graphics/queue.h"

PalResult PAL_CALL createQueueDebug(
    PalDevice* device,
    PalQueueType type,
    PalQueue** queue)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    const PalAdapterCapabilities* caps = &deviceDebug->adapter->caps;

    uint32_t maxQueues = 0;
    if (type == PAL_QUEUE_TYPE_GRAPHICS) {
        maxQueues = caps->maxGraphicsQueues;
    } else if (type == PAL_QUEUE_TYPE_COMPUTE) {
        maxQueues = caps->maxComputeQueues;
    } else if (type == PAL_QUEUE_TYPE_COPY) {
        maxQueues = caps->maxCopyQueues;
    }

    if (deviceDebug->queueCounts[type] >= maxQueues) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_QUEUE_EXCEEDS_LIMIT, (uint32_t)type, (void*)device, maxQueues);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    QueueDebug* queueDebug = palAllocate(g_Debug.allocator, sizeof(QueueDebug), 0);
    if (!queueDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalQueue* baseQueue = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createQueue(deviceDebug->base, type, &baseQueue);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, queueDebug);
        return result;
    }

    queueDebug->backend = &g_DebugBackend;
    queueDebug->adapter = deviceDebug->adapter;
    queueDebug->base = baseQueue;
    queueDebug->device = deviceDebug;
    queueDebug->type = type;

    deviceDebug->queueCounts[type]++;
    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *queue = (PalQueue*)queueDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyQueueDebug(PalQueue* queue)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    DeviceDebug* deviceDebug = queueDebug->device;

    deviceDebug->base->backend->vtbl1->destroyQueue(queueDebug->base);

    deviceDebug->queueCounts[queueDebug->type]--;
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, queueDebug);
}

PalBool PAL_CALL canQueuePresentDebug(
    PalQueue* queue,
    PalSurface* surface)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    SurfaceDebug* surfaceDebug = (SurfaceDebug*)surface;
    return queueDebug->base->backend->vtbl1->canQueuePresent(queueDebug->base, surfaceDebug->base);
}

PalBool PAL_CALL canQueueShareOwnershipDebug(
    PalQueue* a,
    PalQueue* b)
{
    QueueDebug* queueA = (QueueDebug*)a;
    QueueDebug* queueB = (QueueDebug*)b;
    const GraphicsBackend* realBackend = queueA->base->backend;

    if (!realBackend->vtbl2) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUEUE_VTABLE2_REQUIRED, (void*)a);
        return PAL_FALSE;
    }

    return realBackend->vtbl2->canQueueShareOwnership(queueA->base, queueB->base);
}

PalBool PAL_CALL canQueueUseUsageStateDebug(
    PalQueue* queue,
    PalUsageState state)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    const GraphicsBackend* realBackend = queueDebug->base->backend;

    if (!realBackend->vtbl2) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUEUE_VTABLE2_REQUIRED, (void*)queue);
        return PAL_FALSE;
    }

    return realBackend->vtbl2->canQueueUseUsageState(queueDebug->base, state);
}

PalBool PAL_CALL canQueueUsePipelineStagesDebug(
    PalQueue* queue,
    PalPipelineStages stages)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    const GraphicsBackend* realBackend = queueDebug->base->backend;

    if (!realBackend->vtbl2) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUEUE_VTABLE2_REQUIRED, (void*)queue);
        return PAL_FALSE;
    }

    return realBackend->vtbl2->canQueueUsePipelineStages(queueDebug->base, stages);
}

PalResult PAL_CALL waitQueueDebug(PalQueue* queue)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    return queueDebug->base->backend->vtbl1->waitQueue(queueDebug->base);
}