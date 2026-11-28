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
#include "platform.h"

PalResult PAL_CALL palCreateDevice(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** device)
{
    if (!adapter || !device) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalDevice* backendDevice = nullptr;
    PalResult result = adapter->backend->vtbl1->createDevice(adapter, features, &backendDevice);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendDevice->backend = adapter->backend;
    *device = backendDevice;
    
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyDevice(PalDevice* device)
{
    ASSERT(device != nullptr, "device parameter is nullptr");

    device->backend->vtbl1->destroyDevice(device);
}

uint32_t PAL_CALL palGetDeviceLostReason(PalDevice* device)
{
    ASSERT(device != nullptr, "device parameter is nullptr");

    return (uint32_t)device->backend->vtbl1->getDeviceLostReason(device);
}