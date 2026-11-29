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

#include "d3d12_helper.h"
#include "pal2/graphics/queue.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL createQueueD3D12(
    PalDevice* device,
    PalQueueType type,
    PalQueue** outQueue)
{
    (void)device;
    (void)type;
    (void)outQueue;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

void PAL_CALL destroyQueueD3D12(PalQueue* queue)
{
    (void)queue;
}

PalBool PAL_CALL canQueuePresentD3D12(
    PalQueue* queue,
    PalSurface* surface)
{
    (void)queue;
    (void)surface;
    return PAL_FALSE;
}

PalBool PAL_CALL canQueueShareOwnershipD3D12(
    PalQueue* a,
    PalQueue* b)
{
    (void)a;
    (void)b;
    return PAL_FALSE;
}

PalBool PAL_CALL canQueueUseUsageStateD3D12(
    PalQueue* queue,
    PalUsageState state)
{
    (void)queue;
    (void)state;
    return PAL_FALSE;
}

PalBool PAL_CALL canQueueUsePipelineStagesD3D12(
    PalQueue* queue,
    PalPipelineStages stages)
{
    (void)queue;
    (void)stages;
    return PAL_FALSE;
}

PalResult PAL_CALL waitQueueD3D12(PalQueue* queue)
{
    (void)queue;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

#endif // PAL_HAS_D3D12_BACKEND