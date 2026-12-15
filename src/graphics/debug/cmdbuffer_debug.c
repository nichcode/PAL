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
#include "pal2/graphics/cmdbuffer.h"

PalResult PAL_CALL createCommandPoolDebug(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** pool)
{
    (void)device;
    (void)queue;
    (void)pool;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyCommandPoolDebug(PalCommandPool* pool)
{
    (void)pool;
}

PalResult PAL_CALL allocateCommandBufferDebug(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** cmdBuffer)
{
    (void)device;
    (void)pool;
    (void)type;
    (void)cmdBuffer;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL freeCommandBufferDebug(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
}

PalResult PAL_CALL resetCommandBufferDebug(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL submitCommandBufferDebug(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info)
{
    (void)queue;
    (void)info;
    return PAL_RESULT_SUCCESS;
}