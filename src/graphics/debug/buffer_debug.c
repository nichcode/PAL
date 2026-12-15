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
#include "pal2/graphics/buffer.h"

PalResult PAL_CALL createBufferDebug(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** buffer)
{
    (void)device;
    (void)info;
    (void)buffer;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyBufferDebug(PalBuffer* buffer)
{
    (void)buffer;
}

void PAL_CALL getBufferMemoryRequirementsDebug(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements)
{
    (void)buffer;
    (void)requirements;
}

PalResult PAL_CALL bindBufferMemoryDebug(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset)
{
    (void)buffer;
    (void)memory;
    (void)offset;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL mapBufferDebug(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr)
{
    (void)buffer;
    (void)offset;
    (void)size;
    (void)ptr;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL unmapBufferDebug(PalBuffer* buffer)
{
    (void)buffer;
}

PalDeviceAddress PAL_CALL getBufferDeviceAddressDebug(PalBuffer* buffer)
{
    (void)buffer;
    return 0;
}