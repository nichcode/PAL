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

#include "pal2/graphics/buffer.h"
#include "platform.h"

PalResult PAL_CALL palCreateBuffer(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** buffer)
{
    if (!device || !info || !buffer) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->size == 0 || info->usages == 0 || info->memoryUsage >= PAL_BUFFER_MEMORY_USAGE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalBuffer* backendBuffer = nullptr;
    result = device->backend->vtbl1->createBuffer(device, info, &backendBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendBuffer->backend = device->backend;
    *buffer = backendBuffer;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyBuffer(PalBuffer* buffer)
{
    if (!buffer) {
        return;
    }

    buffer->backend->vtbl1->destroyBuffer(buffer);
}

void PAL_CALL palGetBufferMemoryRequirements(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements)
{
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");
    ASSERT(requirements != nullptr, "requirements parameter is nullptr");

    buffer->backend->vtbl1->getBufferMemoryRequirements(buffer, requirements);
}

PalResult PAL_CALL palBindBufferMemory(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset)
{
    if (!buffer || !memory) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return buffer->backend->vtbl1->bindBufferMemory(buffer, memory, offset);
}

PalResult PAL_CALL palMapBuffer(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr)
{
    if (!buffer || !ptr) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return buffer->backend->vtbl1->mapBuffer(buffer, offset, size, ptr);
}

void PAL_CALL palUnmapBuffer(PalBuffer* buffer)
{
    if (!buffer) {
        return;
    }

    buffer->backend->vtbl1->unmapBuffer(buffer);
}

PalDeviceAddress PAL_CALL palGetBufferDeviceAddress(PalBuffer* buffer)
{
    if (buffer && buffer->backend->vtbl1->getBufferDeviceAddress) {
        return buffer->backend->vtbl1->getBufferDeviceAddress(buffer);
    }

    return 0;
}