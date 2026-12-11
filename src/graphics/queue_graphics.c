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

#include "pal2/graphics/queue.h"
#include "platform.h"

PalResult PAL_CALL palCreateQueue(
    PalDevice* device,
    PalQueueType type,
    PalQueue** queue)
{
    if (!device || !queue || type >= PAL_QUEUE_TYPE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalQueue* backendQueue = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    result = device->backend->vtbl1->createQueue(device, type, &backendQueue);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendQueue->backend = device->backend;
    *queue = backendQueue;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyQueue(PalQueue* queue)
{
    if (!queue) {
        return;
    }

    queue->backend->vtbl1->destroyQueue(queue);
}

PalBool PAL_CALL palCanQueuePresent(
    PalQueue* queue,
    PalSurface* surface)
{
    ASSERT(queue != nullptr, "queue parameter is nullptr");
    ASSERT(surface != nullptr, "surface parameter is nullptr");

    return queue->backend->vtbl1->canQueuePresent(queue, surface);
}

PalBool PAL_CALL palCanQueueShareOwnership(
    PalQueue* a,
    PalQueue* b)
{
    ASSERT(a != nullptr, "a parameter is nullptr");
    ASSERT(b != nullptr, "b parameter is nullptr");
    ASSERT(a->backend->vtbl2 != nullptr, "PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2 is not supported");

    return a->backend->vtbl2->canQueueShareOwnership(a, b);
}

PalBool PAL_CALL palCanQueueUseUsageState(
    PalQueue* queue,
    PalUsageState state)
{
    ASSERT(queue != nullptr, "queue parameter is nullptr");
    ASSERT(queue->backend->vtbl2 != nullptr, "PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2 is not supported");

    return queue->backend->vtbl2->canQueueUseUsageState(queue, state);
}

PalBool PAL_CALL palCanQueueUsePipelineStages(
    PalQueue* queue,
    PalPipelineStages stages)
{
    ASSERT(queue != nullptr, "queue parameter is nullptr");
    ASSERT(queue->backend->vtbl2 != nullptr, "PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2 is not supported");

    return queue->backend->vtbl2->canQueueUsePipelineStages(queue, stages);
}

PalResult PAL_CALL palWaitQueue(PalQueue* queue)
{
    if (!queue) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return queue->backend->vtbl1->waitQueue(queue);
}