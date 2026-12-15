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

#include "pal2/graphics/memory.h"
#include "backend_graphics.h"

PalResult PAL_CALL palAllocateMemory(
    PalDevice* device,
    PalMemoryType type,
    uint64_t memoryMask,
    uint64_t size,
    PalMemory** memory)
{
    if (!device || !memory || size == 0 || type >= PAL_MEMORY_TYPE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalMemory* backendMemory = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    result = device->backend->vtbl1->allocateMemory(device, type, memoryMask, size, &backendMemory);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendMemory->backend = device->backend;
    *memory = backendMemory;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palFreeMemory(PalMemory* memory)
{
    if (!memory) {
        return;
    }

    memory->backend->vtbl1->freeMemory(memory);
}