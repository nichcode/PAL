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

#include "pal2/graphics/sync.h"
#include "platform.h"

PalResult PAL_CALL palCreateFence(
    PalDevice* device,
    PalBool signaled,
    PalFence** fence)
{
    if (!device || !fence) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalFence* backendFence = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    result = device->backend->vtbl1->createFence(device, signaled, &backendFence);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendFence->backend = device->backend;
    *fence = backendFence;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyFence(PalFence* fence)
{
    if (!fence) {
        return;
    }

    fence->backend->vtbl1->destroyFence(fence);
}

PalResult PAL_CALL palWaitFence(
    PalFence* fence,
    uint64_t timeout)
{
    if (!fence) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return fence->backend->vtbl1->waitFence(fence, timeout);
}

PalResult PAL_CALL palResetFence(PalFence* fence)
{
    if (!fence) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return fence->backend->vtbl1->resetFence(fence);
}

PalBool PAL_CALL palIsFenceSignaled(PalFence* fence)
{
    ASSERT(fence != nullptr, "fence parameter is nullptr");

    return fence->backend->vtbl1->isFenceSignaled(fence);
}

PalResult PAL_CALL palCreateSemaphore(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** semaphore)
{
    if (!device || !semaphore) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalSemaphore* backendSemaphore = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    result = device->backend->vtbl1->createSemaphore(device, enableTimeline, &backendSemaphore);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendSemaphore->backend = device->backend;
    *semaphore = backendSemaphore;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroySemaphore(PalSemaphore* semaphore)
{
    if (!semaphore) {
        return;
    }

    semaphore->backend->vtbl1->destroySemaphore(semaphore);
}

PalResult PAL_CALL palWaitSemaphore(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout)
{
    if (!semaphore) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return semaphore->backend->vtbl1->waitSemaphore(semaphore, value, timeout);
}

PalResult PAL_CALL palSignalSemaphore(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value)
{
    if (!semaphore) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (queue && semaphore->backend != queue->backend) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return semaphore->backend->vtbl1->signalSemaphore(semaphore, queue, value);
}

PalResult PAL_CALL palGetSemaphoreValue(
    PalSemaphore* semaphore,
    uint64_t* value)
{
    if (!semaphore || !value) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return semaphore->backend->vtbl1->getSemaphoreValue(semaphore, value);
}