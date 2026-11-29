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
#include "pal2/graphics/sync.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL createFenceD3D12(
    PalDevice* device,
    PalBool signaled,
    PalFence** outFence)
{
    (void)device;
    (void)signaled;
    (void)outFence;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

void PAL_CALL destroyFenceD3D12(PalFence* fence)
{
    (void)fence;
}

PalResult PAL_CALL waitFenceD3D12(
    PalFence* fence,
    uint64_t timeout)
{
    (void)fence;
    (void)timeout;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

PalResult PAL_CALL resetFenceD3D12(PalFence* fence)
{
    (void)fence;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

PalBool PAL_CALL isFenceSignaledD3D12(PalFence* fence)
{
    (void)fence;
    return PAL_FALSE;
}

PalResult PAL_CALL createSemaphoreD3D12(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** outSemaphore)
{
    (void)device;
    (void)enableTimeline;
    (void)outSemaphore;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

void PAL_CALL destroySemaphoreD3D12(PalSemaphore* semaphore)
{
    (void)semaphore;
}

PalResult PAL_CALL waitSemaphoreD3D12(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout)
{
    (void)semaphore;
    (void)value;
    (void)timeout;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

PalResult PAL_CALL signalSemaphoreD3D12(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value)
{
    (void)semaphore;
    (void)queue;
    (void)value;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

PalResult PAL_CALL getSemaphoreValueD3D12(
    PalSemaphore* semaphore,
    uint64_t* value)
{
    (void)semaphore;
    (void)value;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

#endif // PAL_HAS_D3D12_BACKEND