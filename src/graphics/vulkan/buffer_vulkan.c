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

#include "vulkan_helper.h"
#include "pal2/graphics/buffer.h"

#if PAL_HAS_VULKAN_BACKEND

PalResult PAL_CALL createBufferVk(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** outBuffer)
{
    (void)device;
    (void)info;
    (void)outBuffer;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

void PAL_CALL destroyBufferVk(PalBuffer* buffer)
{
    (void)buffer;
}

void PAL_CALL getBufferMemoryRequirementsVk(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements)
{
    (void)buffer;
    (void)requirements;
}

PalResult PAL_CALL bindBufferMemoryVk(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset)
{
    (void)buffer;
    (void)memory;
    (void)offset;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

PalResult PAL_CALL mapBufferVk(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr)
{
    (void)buffer;
    (void)offset;
    (void)size;
    (void)ptr;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

void PAL_CALL unmapBufferVk(PalBuffer* buffer)
{
    (void)buffer;
}

PalDeviceAddress PAL_CALL getBufferDeviceAddressVk(PalBuffer* buffer)
{
    (void)buffer;
    return 0;
}

#endif // PAL_HAS_VULKAN_BACKEND