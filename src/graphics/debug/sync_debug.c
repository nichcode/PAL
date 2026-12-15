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

PalResult PAL_CALL createFenceDebug(
    PalDevice* device,
    PalBool signaled,
    PalFence** fence)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    FenceDebug* fenceDebug = palAllocate(g_Debug.allocator, sizeof(FenceDebug), 0);
    if (!fenceDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalFence* baseFence = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createFence(deviceDebug->base, signaled, &baseFence);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, fenceDebug);
        return result;
    }

    fenceDebug->backend = &g_DebugBackend;
    fenceDebug->adapter = deviceDebug->adapter;
    fenceDebug->base = baseFence;
    fenceDebug->device = deviceDebug;
    fenceDebug->inUseCount = 0;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *fence = (PalFence*)fenceDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyFenceDebug(PalFence* fence)
{
    FenceDebug* fenceDebug = (FenceDebug*)fence;
    DeviceDebug* deviceDebug = fenceDebug->device;

    if (fenceDebug->inUseCount > 0) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_DESTROY_SYNC_OBJECT_IN_USE, (void*)fence);
    }

    deviceDebug->base->backend->vtbl1->destroyFence(fenceDebug->base);

    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, fenceDebug);
}

PalResult PAL_CALL waitFenceDebug(
    PalFence* fence,
    uint64_t timeout)
{
    FenceDebug* fenceDebug = (FenceDebug*)fence;
    PalResult result = fenceDebug->base->backend->vtbl1->waitFence(fenceDebug->base, timeout);
    if (result == PAL_RESULT_SUCCESS) {
        fenceDebug->inUseCount = 0;
    }

    return result;
}

PalResult PAL_CALL resetFenceDebug(PalFence* fence)
{
    FenceDebug* fenceDebug = (FenceDebug*)fence;
    DeviceDebug* deviceDebug = fenceDebug->device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_FENCE_RESET)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_RESET_FENCE_FEATURE_REQUIRED, (void*)deviceDebug, (void*)fence);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = fenceDebug->base->backend->vtbl1->resetFence(fenceDebug->base);
    if (result == PAL_RESULT_SUCCESS) {
        fenceDebug->inUseCount = 0;
    }

    return result;
}

PalBool PAL_CALL isFenceSignaledDebug(PalFence* fence)
{
    FenceDebug* fenceDebug = (FenceDebug*)fence;
    PalBool signaled = fenceDebug->base->backend->vtbl1->isFenceSignaled(fenceDebug->base);
    if (signaled) {
        fenceDebug->inUseCount = 0;
    }

    return signaled;
}

PalResult PAL_CALL createSemaphoreDebug(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** semaphore)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (enableTimeline && !(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_SEMAPHORE_TIMELINE_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    SemaphoreDebug* semDebug = palAllocate(g_Debug.allocator, sizeof(SemaphoreDebug), 0);
    if (!semDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalSemaphore* baseSemaphore = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createSemaphore(
        deviceDebug->base,
        enableTimeline,
        &baseSemaphore);
        
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, semDebug);
        return result;
    }

    semDebug->backend = &g_DebugBackend;
    semDebug->adapter = deviceDebug->adapter;
    semDebug->base = baseSemaphore;
    semDebug->device = deviceDebug;
    semDebug->isTimeline = enableTimeline;
    semDebug->inUseCount = 0;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *semaphore = (PalSemaphore*)semDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySemaphoreDebug(PalSemaphore* semaphore)
{
    SemaphoreDebug* semDebug = (SemaphoreDebug*)semaphore;
    DeviceDebug* deviceDebug = semDebug->device;

    if (semDebug->inUseCount > 0) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_DESTROY_SYNC_OBJECT_IN_USE, (void*)semaphore);
    }

    deviceDebug->base->backend->vtbl1->destroySemaphore(semDebug->base);

    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, semDebug);
}

PalResult PAL_CALL waitSemaphoreDebug(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout)
{
    SemaphoreDebug* semDebug = (SemaphoreDebug*)semaphore;

    if (!semDebug->isTimeline) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_WAIT_SEMAPHORE_NOT_TIMELINE, (void*)semaphore);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    return semDebug->base->backend->vtbl1->waitSemaphore(semDebug->base, value, timeout);
}

PalResult PAL_CALL signalSemaphoreDebug(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value)
{
    SemaphoreDebug* semDebug = (SemaphoreDebug*)semaphore;
    QueueDebug* queueDebug = (QueueDebug*)queue;

    if (!semDebug->isTimeline) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_SIGNAL_SEMAPHORE_NOT_TIMELINE, (void*)semaphore);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    return semDebug->base->backend->vtbl1->signalSemaphore(
        semDebug->base,
        queueDebug ? queueDebug->base : nullptr,
        value);
}

PalResult PAL_CALL getSemaphoreValueDebug(
    PalSemaphore* semaphore,
    uint64_t* value)
{
    SemaphoreDebug* semDebug = (SemaphoreDebug*)semaphore;

    if (!semDebug->isTimeline) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_GET_SEMAPHORE_VALUE_NOT_TIMELINE, (void*)semaphore);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    return semDebug->base->backend->vtbl1->getSemaphoreValue(semDebug->base, value);
}