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
#include "pal2/graphics/sync.h"
#include <string.h>

PalResult PAL_CALL createFenceDebug(
    PalDevice* device,
    PalBool signaled,
    PalFence** fence)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    InnerObject* inner = deviceDebug->base.inner;

    FenceDebug* fenceDebug = palAllocate(g_Debug.allocator, sizeof(FenceDebug), 0);
    if (!fenceDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(fenceDebug, 0, sizeof(FenceDebug));

    PalFence* tmpFence = nullptr;
    PalResult result = inner->backend->vtbl1->createFence(inner, signaled, &tmpFence);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, fenceDebug);
        return result;
    }

    fenceDebug->base.backend = deviceDebug->base.backend;
    fenceDebug->base.device = deviceDebug;
    fenceDebug->base.inner = tmpFence;
    fenceDebug->base.type = PAL_NATIVE_HANDLE_TYPE_FENCE;

    deviceDebug->childObjectCount++;
    *fence = (PalFence*)fenceDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyFenceDebug(PalFence* fence)
{
    FenceDebug* fenceDebug = (FenceDebug*)fence;
    InnerObject* inner = fenceDebug->base.inner;
    DeviceDebug* deviceDebug = fenceDebug->base.device;

    inner->backend->vtbl1->destroyFence(inner);
    deviceDebug->childObjectCount--;
    palFree(g_Debug.allocator, fenceDebug);
}

PalResult PAL_CALL waitFenceDebug(
    PalFence* fence,
    uint64_t timeout)
{
    FenceDebug* fenceDebug = (FenceDebug*)fence;
    InnerObject* inner = fenceDebug->base.inner;
    return inner->backend->vtbl1->waitFence(inner, timeout);
}

PalResult PAL_CALL resetFenceDebug(PalFence* fence)
{
    FenceDebug* fenceDebug = (FenceDebug*)fence;
    InnerObject* inner = fenceDebug->base.inner;
    DeviceDebug* deviceDebug = fenceDebug->base.device;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_FENCE_RESET) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_RESET_FENCE_FENCE_RESET_NOT_ENABLED,
            "\n  [fence=%p]\n  [device=%p]",
            (const void*)fence,
            (const void*)deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    return inner->backend->vtbl1->resetFence(inner);
}

PalBool PAL_CALL isFenceSignaledDebug(PalFence* fence)
{
    FenceDebug* fenceDebug = (FenceDebug*)fence;
    InnerObject* inner = fenceDebug->base.inner;
    return inner->backend->vtbl1->isFenceSignaled(inner);
}

PalResult PAL_CALL createSemaphoreDebug(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** semaphore)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    InnerObject* inner = deviceDebug->base.inner;

    if (enableTimeline == PAL_TRUE && (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_SEMAPHORE_TIMELINE_SEMAPHORE_NOT_ENABLED,
            "\n  [device=%p]\n  [enableTimeline=PAL_TRUE]",
            (const void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    SemaphoreDebug* semaphoreDebug = palAllocate(g_Debug.allocator, sizeof(SemaphoreDebug), 0);
    if (!semaphoreDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(semaphoreDebug, 0, sizeof(SemaphoreDebug));

    PalSemaphore* tmpSemaphore = nullptr;
    PalResult result = inner->backend->vtbl1->createSemaphore(inner, enableTimeline, &tmpSemaphore);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, semaphoreDebug);
        return result;
    }

    semaphoreDebug->base.backend = deviceDebug->base.backend;
    semaphoreDebug->base.device = deviceDebug;
    semaphoreDebug->base.inner = tmpSemaphore;
    semaphoreDebug->base.type = PAL_NATIVE_HANDLE_TYPE_SEMAPHORE;

    semaphoreDebug->isTimeline = enableTimeline;

    deviceDebug->childObjectCount++;
    *semaphore = (PalSemaphore*)semaphoreDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySemaphoreDebug(PalSemaphore* semaphore)
{
    SemaphoreDebug* semaphoreDebug = (SemaphoreDebug*)semaphore;
    InnerObject* inner = semaphoreDebug->base.inner;
    DeviceDebug* deviceDebug = semaphoreDebug->base.device;

    inner->backend->vtbl1->destroySemaphore(inner);
    deviceDebug->childObjectCount--;
    palFree(g_Debug.allocator, semaphoreDebug);
}

PalResult PAL_CALL waitSemaphoreDebug(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout)
{
    SemaphoreDebug* semaphoreDebug = (SemaphoreDebug*)semaphore;
    InnerObject* inner = semaphoreDebug->base.inner;

    if (!semaphoreDebug->isTimeline) {
        DEBUG_LOG_ERROR(DEBUG_VUID_WAIT_SEMAPHORE_SEMAPHORE_NOT_TIMELINE, "\n  [semaphore=%p]", (const void*)semaphore);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    return inner->backend->vtbl1->waitSemaphore(inner, value, timeout);
}

PalResult PAL_CALL signalSemaphoreDebug(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value)
{
    SemaphoreDebug* semaphoreDebug = (SemaphoreDebug*)semaphore;
    InnerObject* inner = semaphoreDebug->base.inner;
    InnerObject* queueInner = nullptr;

    if (!semaphoreDebug->isTimeline) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_SIGNAL_SEMAPHORE_SEMAPHORE_NOT_TIMELINE,
            "\n  [semaphore=%p]",
            (const void*)semaphore);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (queue) {
        QueueDebug* queueDebug = (QueueDebug*)queue;
        queueInner = queueDebug->base.inner;

        if (queueDebug->base.device != semaphoreDebug->base.device) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_SIGNAL_SEMAPHORE_SEMAPHORE_QUEUE_DEVICE_MISMATCH,
                "\n  [semaphore=%p]\n  [semaphoreDevice=%p]\n  [queue=%p]\n  [queueDevice=%p]",
                (const void*)semaphore,
                (const void*)semaphoreDebug->base.device,
                (const void*)queue,
                (const void*)queueDebug->base.device);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    return inner->backend->vtbl1->signalSemaphore(inner, queueInner, value);
}

PalResult PAL_CALL getSemaphoreValueDebug(
    PalSemaphore* semaphore,
    uint64_t* value)
{
    SemaphoreDebug* semaphoreDebug = (SemaphoreDebug*)semaphore;
    InnerObject* inner = semaphoreDebug->base.inner;

    if (!semaphoreDebug->isTimeline) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_SEMAPHORE_VALUE_SEMAPHORE_NOT_TIMELINE,
            "\n  [semaphore=%p]",
            (const void*)semaphore);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    return inner->backend->vtbl1->getSemaphoreValue(inner, value);
}