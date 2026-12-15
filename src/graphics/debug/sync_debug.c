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
#include "pal2/graphics/sync.h"

PalResult PAL_CALL createFenceDebug(
    PalDevice* device,
    PalBool signaled,
    PalFence** fence)
{
    (void)device;
    (void)signaled;
    (void)fence;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyFenceDebug(PalFence* fence)
{
    (void)fence;
}

PalResult PAL_CALL waitFenceDebug(
    PalFence* fence,
    uint64_t timeout)
{
    (void)fence;
    (void)timeout;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL resetFenceDebug(PalFence* fence)
{
    (void)fence;
    return PAL_RESULT_SUCCESS;
}

PalBool PAL_CALL isFenceSignaledDebug(PalFence* fence)
{
    (void)fence;
    return PAL_FALSE;
}

PalResult PAL_CALL createSemaphoreDebug(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** semaphore)
{
    (void)device;
    (void)enableTimeline;
    (void)semaphore;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySemaphoreDebug(PalSemaphore* semaphore)
{
    (void)semaphore;
}

PalResult PAL_CALL waitSemaphoreDebug(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout)
{
    (void)semaphore;
    (void)value;
    (void)timeout;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL signalSemaphoreDebug(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value)
{
    (void)semaphore;
    (void)queue;
    (void)value;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL getSemaphoreValueDebug(
    PalSemaphore* semaphore,
    uint64_t* value)
{
    (void)semaphore;
    (void)value;
    return PAL_RESULT_SUCCESS;
}