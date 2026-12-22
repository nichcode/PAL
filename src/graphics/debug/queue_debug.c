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
#include <string.h>

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalBool isQueueTypeSupported(
    const PalAdapterCapabilities* caps,
    PalQueueType type)
{
    switch (type) {
    case PAL_QUEUE_TYPE_GRAPHICS:
        return caps->maxGraphicsQueues > 0;
    case PAL_QUEUE_TYPE_COMPUTE:
        return caps->maxComputeQueues > 0;
    case PAL_QUEUE_TYPE_COPY:
        return caps->maxCopyQueues > 0;
    default:
        return PAL_FALSE;
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createQueueDebug(
    PalDevice* device,
    PalQueueType type,
    PalQueue** queue)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_QUEUE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;
    AdapterDebug* adapterDebug = deviceDebug->adapter;

    if (!isQueueTypeSupported(&adapterDebug->caps, type)) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_QUEUE_QUEUE_TYPE_NOT_SUPPORTED,
            "\n  [device=%p]\n  [queueType=%u]",
            (const void*)device,
            type);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    QueueDebug* queueDebug = palAllocate(g_Debug.allocator, sizeof(QueueDebug), 0);
    if (!queueDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(queueDebug, 0, sizeof(QueueDebug));

    PalQueue* tmpQueue = nullptr;
    PalResult result = inner->backend->vtbl1->createQueue(inner, type, &tmpQueue);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, queueDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpQueue->backend = inner->backend;
    queueDebug->base.backend = deviceDebug->base.backend;
    queueDebug->base.device = deviceDebug;
    queueDebug->base.inner = tmpQueue;
    queueDebug->base.type = PAL_NATIVE_HANDLE_TYPE_QUEUE;

    queueDebug->type = type;

    incrementCounter(&deviceDebug->childObjectCount);
    *queue = (PalQueue*)queueDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyQueueDebug(PalQueue* queue)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    PalQueue* inner = queueDebug->base.inner;
    DeviceDebug* deviceDebug = queueDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_QUEUE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyQueue(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, queueDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

PalBool PAL_CALL canQueuePresentDebug(
    PalQueue* queue,
    PalSurface* surface)
{
    CHECK_MAIN_THREAD(
        DEBUG_VUID_CAN_QUEUE_PRESENT_NOT_MAIN_THREAD,
        "\n  [queue=%p]\n  [surface=%p]",
        (const void*)queue,
        (const void*)surface);

    QueueDebug* queueDebug = (QueueDebug*)queue;
    PalQueue* inner = queueDebug->base.inner;
    SurfaceDebug* surfaceDebug = (SurfaceDebug*)surface;
    return inner->backend->vtbl1->canQueuePresent(inner, surfaceDebug->base.inner);
}

PalBool PAL_CALL canQueueShareOwnershipDebug(
    PalQueue* a,
    PalQueue* b)
{
    QueueDebug* queueA = (QueueDebug*)a;
    PalQueue* inner = queueA->base.inner;
    QueueDebug* queueB = (QueueDebug*)b;
    AdapterDebug* adapterDebug = queueA->base.device->adapter;

    if (adapterDebug->info.vtableVersion < PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CAN_QUEUE_SHARE_OWNERSHIP_VTABLE_VERSION_UNSUPPORTED,
            "\n  [a=%p]\n  [b=%p]\n  [vtableVersion=%u]",
            (const void*)a,
            (const void*)b,
            adapterDebug->info.vtableVersion);
        return PAL_FALSE;
    }

    return inner->backend->vtbl2->canQueueShareOwnership(inner, queueB->base.inner);
}

PalBool PAL_CALL canQueueUseUsageStateDebug(
    PalQueue* queue,
    PalUsageState state)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    PalQueue* inner = queueDebug->base.inner;
    AdapterDebug* adapterDebug = queueDebug->base.device->adapter;

    if (adapterDebug->info.vtableVersion < PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CAN_QUEUE_USE_USAGE_STATE_VTABLE_VERSION_UNSUPPORTED,
            "\n  [queue=%p]\n  [vtableVersion=%u]",
            (const void*)queue,
            adapterDebug->info.vtableVersion);
        return PAL_FALSE;
    }

    return inner->backend->vtbl2->canQueueUseUsageState(inner, state);
}

PalBool PAL_CALL canQueueUsePipelineStagesDebug(
    PalQueue* queue,
    PalPipelineStages stages)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    PalQueue* inner = queueDebug->base.inner;
    AdapterDebug* adapterDebug = queueDebug->base.device->adapter;

    if (adapterDebug->info.vtableVersion < PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CAN_QUEUE_USE_PIPELINE_STAGES_VTABLE_VERSION_UNSUPPORTED,
            "\n  [queue=%p]\n  [vtableVersion=%u]",
            (const void*)queue,
            adapterDebug->info.vtableVersion);
        return PAL_FALSE;
    }

    return inner->backend->vtbl2->canQueueUsePipelineStages(inner, stages);
}

PalResult PAL_CALL waitQueueDebug(PalQueue* queue)
{
    QueueDebug* queueDebug = (QueueDebug*)queue;
    ENTER_DEBUG_OBJECT(queueDebug, DEBUG_VUID_WAIT_QUEUE_QUEUE_CONCURRENT_ACCESS, "\n  [queue=%p]", (const void*)queue);

    PalQueue* inner = queueDebug->base.inner;
    PalResult result = inner->backend->vtbl1->waitQueue(inner);
    LEAVE_DEBUG_OBJECT(queueDebug);
    return result;
}