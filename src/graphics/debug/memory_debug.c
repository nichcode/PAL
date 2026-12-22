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
#include "pal2/graphics/memory.h"
#include <string.h>

PalResult PAL_CALL allocateMemoryDebug(
    PalDevice* device,
    PalMemoryType type,
    uint64_t memoryMask,
    uint64_t size,
    PalMemory** memory)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_ALLOCATE_MEMORY_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;

    MemoryDebug* memoryDebug = palAllocate(g_Debug.allocator, sizeof(MemoryDebug), 0);
    if (!memoryDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(memoryDebug, 0, sizeof(MemoryDebug));

    PalMemory* tmpMemory = nullptr;
    PalResult result = inner->backend->vtbl1->allocateMemory(inner, type, memoryMask, size, &tmpMemory);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, memoryDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpMemory->backend = inner->backend;
    memoryDebug->base.backend = deviceDebug->base.backend;
    memoryDebug->base.device = deviceDebug;
    memoryDebug->base.inner = tmpMemory;
    memoryDebug->base.type = PAL_NATIVE_HANDLE_TYPE_MEMORY;

    memoryDebug->memoryMask = memoryMask;
    memoryDebug->size = size;
    memoryDebug->type = type;

    incrementCounter(&deviceDebug->childObjectCount);
    *memory = (PalMemory*)memoryDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL freeMemoryDebug(PalMemory* memory)
{
    MemoryDebug* memoryDebug = (MemoryDebug*)memory;
    PalMemory* inner = memoryDebug->base.inner;
    DeviceDebug* deviceDebug = memoryDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_FREE_MEMORY_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->freeMemory(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, memoryDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}