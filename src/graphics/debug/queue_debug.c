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
#include "pal2/graphics/queue.h"

PalResult PAL_CALL createQueueDebug(
    PalDevice* device,
    PalQueueType type,
    PalQueue** queue)
{
    (void)device;
    (void)type;
    (void)queue;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyQueueDebug(PalQueue* queue)
{
    (void)queue;
}

PalBool PAL_CALL canQueuePresentDebug(
    PalQueue* queue,
    PalSurface* surface)
{
    (void)queue;
    (void)surface;
    return PAL_FALSE;
}

PalBool PAL_CALL canQueueShareOwnershipDebug(
    PalQueue* a,
    PalQueue* b)
{
    (void)a;
    (void)b;
    return PAL_FALSE;
}

PalBool PAL_CALL canQueueUseUsageStateDebug(
    PalQueue* queue,
    PalUsageState state)
{
    (void)queue;
    (void)state;
    return PAL_FALSE;
}

PalBool PAL_CALL canQueueUsePipelineStagesDebug(
    PalQueue* queue,
    PalPipelineStages stages)
{
    (void)queue;
    (void)stages;
    return PAL_FALSE;
}

PalResult PAL_CALL waitQueueDebug(PalQueue* queue)
{
    (void)queue;
    return PAL_RESULT_SUCCESS;
}