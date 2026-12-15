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

PalResult PAL_CALL allocateMemoryDebug(
    PalDevice* device,
    PalMemoryType type,
    uint64_t memoryMask,
    uint64_t size,
    PalMemory** memory)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    
    MemoryDebug* memoryDebug = palAllocate(g_Debug.allocator, sizeof(MemoryDebug), 0);
    if (!memoryDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalMemory* baseMemory = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->allocateMemory(
        deviceDebug->base,
        type,
        memoryMask,
        size,
        &baseMemory);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, memoryDebug);
        return result;
    }

    memoryDebug->backend = &g_DebugBackend;
    memoryDebug->adapter = deviceDebug->adapter;
    memoryDebug->base = baseMemory;
    memoryDebug->device = deviceDebug;
    memoryDebug->type = type;
    memoryDebug->memoryMask = memoryMask;
    memoryDebug->size = size;
    memoryDebug->isBound = PAL_FALSE;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *memory = (PalMemory*)memoryDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL freeMemoryDebug(PalMemory* memory)
{
    if (!memory) {
        return;
    }

    MemoryDebug* memoryDebug = (MemoryDebug*)memory;
    DeviceDebug* deviceDebug = memoryDebug->device;

    deviceDebug->base->backend->vtbl1->freeMemory(memoryDebug->base);

    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, memoryDebug);
}