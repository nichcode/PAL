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

#ifndef GRAPHICS_LINEAR_ALLOCATOR_H
#define GRAPHICS_LINEAR_ALLOCATOR_H

#include "pal2/core/memory.h"
#include "shared.h"
#include <string.h>

typedef struct PalLinearAllocator {
    uint8_t* memory;
    size_t size;
    size_t offset;
} PalLinearAllocator;

static inline void* palLinearAlloc(
    PalLinearAllocator* allocator,
    size_t size,
    size_t alignment)
{
    ASSERT(allocator != nullptr, "allocator parameter is nullptr");

    size_t align = alignment;
    if (align == 0) {
        align = 16;
    }

    size_t offset = (size_t)alignUp((uintptr_t)allocator->offset, (uintptr_t)align);
    size_t required = offset + size;
    if (required > allocator->size) {
        size_t newSize = allocator->size > 0 ? allocator->size * 2 : 1024;
        if (newSize < required) {
            newSize = required;
        }

        size_t blockAlign = align > 16 ? align : 16;
        void* block = palAllocate(nullptr, newSize, blockAlign);
        if (!block) {
            return nullptr;
        }

        if (allocator->memory && allocator->offset > 0) {
            memcpy(block, allocator->memory, allocator->offset);
        }

        palFree(nullptr, allocator->memory);
        allocator->memory = (uint8_t*)block;
        allocator->size = newSize;
    }

    void* ptr = allocator->memory + offset;
    allocator->offset = required;

    return ptr;
}

static inline void palLinearReset(PalLinearAllocator* allocator)
{
    ASSERT(allocator != nullptr, "allocator parameter is nullptr");

    allocator->offset = 0;
}

static inline void palLinearDestroy(PalLinearAllocator* allocator)
{
    ASSERT(allocator != nullptr, "allocator parameter is nullptr");

    palFree(nullptr, allocator->memory);
    allocator->memory = nullptr;
    allocator->size = 0;
    allocator->offset = 0;
}

#endif // GRAPHICS_LINEAR_ALLOCATOR_H