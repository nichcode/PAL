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

#include "pal2/core/memory.h"
#include "shared.h"
#include <stdlib.h>

void* PAL_CALL palAllocate(
    const PalAllocator* allocator,
    size_t size,
    size_t alignment)
{
    if (alignment != 0 && (alignment & (alignment - 1)) != 0) {
        return nullptr;
    }

    if (allocator) {
        if (!allocator->allocate) {
            return nullptr;
        }
        return allocator->allocate(allocator->userData, size, alignment);
    }

    size_t align = alignment;
    if (align == 0) {
        /** The implementation-defined default for the default allocator. */
        align = 16;
    }

    if (size == 0) {
        size = 1;
    }

    if (align < sizeof(void*)) {
        align = sizeof(void*);
    }

    size_t overhead = (align - 1) + sizeof(void*);
    if (size > SIZE_MAX - overhead) {
        return nullptr;
    }

    size_t totalSize = size + overhead;
    void* block = malloc(totalSize);
    if (!block) {
        return nullptr;
    }

    uintptr_t address = (uintptr_t)block + sizeof(void*);
    uintptr_t aligned = alignUp(address, align);

    ((void**)aligned)[-1] = block;
    return (void*)aligned;
}

void PAL_CALL palFree(
    const PalAllocator* allocator,
    void* ptr)
{
    /** Explicit behavior: the free function does not expect nullptr memory pointers. */
    if (ptr == nullptr) {
        return;
    }

    if (allocator) {
        if (!allocator->free) {
            return;
        }

        allocator->free(allocator->userData, ptr);
    } else {
        free(((void**)ptr)[-1]);
    }
}