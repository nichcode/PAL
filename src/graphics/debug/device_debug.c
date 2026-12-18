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
#include "pal2/graphics/device.h"
#include <string.h>

PalResult PAL_CALL createDeviceDebug(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** device)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    InnerObject* inner = adapterDebug->base.inner;

    PalAdapterFeatures unsupported = features & ~adapterDebug->features;
    if (unsupported != 0) {
        char unsupportedStr[512];
        formatAdapterFeatures(unsupported, unsupportedStr, sizeof(unsupportedStr));

        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_DEVICE_DEVICE_FEATURE_NOT_SUPPORTED,
            "\n  [adapter=%p]\n  [unsupportedFeatures=%s]",
            (const void*)adapter,
            unsupportedStr);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    DeviceDebug* deviceDebug = palAllocate(g_Debug.allocator, sizeof(DeviceDebug), 0);
    if (!deviceDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(deviceDebug, 0, sizeof(DeviceDebug));

    PalDevice* tmpDevice = nullptr;
    PalResult result = inner->backend->vtbl1->createDevice(inner, features, &tmpDevice);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, deviceDebug);
        return result;
    }

    deviceDebug->adapter = adapterDebug;
    deviceDebug->base.backend = adapterDebug->base.backend;
    deviceDebug->base.inner = tmpDevice;
    deviceDebug->base.type = PAL_NATIVE_HANDLE_TYPE_DEVICE;
    deviceDebug->enabledFeatures = features;

    g_Debug.unfreedObjectCount++;
    *device = (PalDevice*)deviceDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDeviceDebug(PalDevice* device)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    InnerObject* inner = deviceDebug->base.inner;

    if (deviceDebug->childObjectCount > 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_DESTROY_DEVICE_DEVICE_CHILD_OBJECTS_ALIVE,
            "\n  [device=%p]\n  [childObjectCount=%u]",
            (const void*)device,
            deviceDebug->childObjectCount);
    }

    inner->backend->vtbl1->destroyDevice(inner);
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, deviceDebug);
}

uint32_t PAL_CALL getDeviceLostReasonDebug(PalDevice* device)
{
    ObjectDebug* base = (ObjectDebug*)device;
    return base->inner->backend->vtbl1->getDeviceLostReason(base->inner);
}