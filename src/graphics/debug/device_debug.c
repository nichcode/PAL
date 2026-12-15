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

#include "pal2/graphics/device.h"
#include "debug_helper.h"

PalResult PAL_CALL createDeviceDebug(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** device)
{
    (void)adapter;
    (void)features;
    (void)device;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDeviceDebug(PalDevice* device)
{
    (void)device;
}

uint32_t PAL_CALL getDeviceLostReasonDebug(PalDevice* device)
{
    (void)device;
    return 0;
}