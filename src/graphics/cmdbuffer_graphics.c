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

#include "pal2/graphics/cmdbuffer.h"
#include "backend_graphics.h"

PalResult PAL_CALL palCreateCommandPool(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** pool)
{
    if (!device || !queue || !pool) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalCommandPool* backendPool = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    result = device->backend->vtbl1->createCommandPool(device, queue, &backendPool);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendPool->backend = device->backend;
    *pool = backendPool;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyCommandPool(PalCommandPool* pool)
{
    if (!pool) {
        return;
    }

    pool->backend->vtbl1->destroyCommandPool(pool);
}

PalResult PAL_CALL palAllocateCommandBuffer(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** cmdBuffer)
{
    if (!device || !pool || !cmdBuffer || type >= PAL_COMMAND_BUFFER_TYPE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalCommandBuffer* backendCmdBuffer = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    result = device->backend->vtbl1->allocateCommandBuffer(device, pool, type, &backendCmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendCmdBuffer->backend = device->backend;
    *cmdBuffer = backendCmdBuffer;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palFreeCommandBuffer(PalCommandBuffer* cmdBuffer)
{
    if (!cmdBuffer) {
        return;
    }

    cmdBuffer->backend->vtbl1->freeCommandBuffer(cmdBuffer);
}

PalResult PAL_CALL palResetCommandBuffer(PalCommandBuffer* cmdBuffer)
{
    if (!cmdBuffer) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return cmdBuffer->backend->vtbl1->resetCommandBuffer(cmdBuffer);
}

PalResult PAL_CALL palSubmitCommandBuffer(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info)
{
    if (!queue || !info || !info->cmdBuffer) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return queue->backend->vtbl1->submitCommandBuffer(queue, info);
}