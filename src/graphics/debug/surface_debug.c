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
#include "pal2/graphics/surface.h"
#include <string.h>

PalResult PAL_CALL createSurfaceDebug(
    PalDevice* device,
    void* window,
    void* windowInstance,
    PalWindowInstanceType instanceType,
    PalSurface** surface)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_SURFACE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SWAPCHAIN) == 0) {
        DEBUG_LOG_ERROR(DEBUG_VUID_CREATE_SURFACE_SWAPCHAIN_NOT_ENABLED, "\n  [device=%p]", (const void*)device);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    SurfaceDebug* surfaceDebug = palAllocate(g_Debug.allocator, sizeof(SurfaceDebug), 0);
    if (!surfaceDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(surfaceDebug, 0, sizeof(SurfaceDebug));

    PalSurface* tmpSurface = nullptr;
    PalResult result = inner->backend->vtbl1->createSurface(inner, window, windowInstance, instanceType, &tmpSurface);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, surfaceDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpSurface->backend = inner->backend;
    surfaceDebug->base.backend = deviceDebug->base.backend;
    surfaceDebug->base.device = deviceDebug;
    surfaceDebug->base.inner = tmpSurface;
    surfaceDebug->base.type = PAL_NATIVE_HANDLE_TYPE_SURFACE;

    incrementCounter(&deviceDebug->childObjectCount);
    *surface = (PalSurface*)surfaceDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySurfaceDebug(PalSurface* surface)
{
    SurfaceDebug* surfaceDebug = (SurfaceDebug*)surface;
    PalSurface* inner = surfaceDebug->base.inner;
    DeviceDebug* deviceDebug = surfaceDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_SURFACE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroySurface(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, surfaceDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

void PAL_CALL getSurfaceCapabilitiesDebug(
    PalDevice* device,
    PalSurface* surface,
    PalSurfaceCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    SurfaceDebug* surfaceDebug = (SurfaceDebug*)surface;
    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SWAPCHAIN) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_SURFACE_CAPABILITIES_SWAPCHAIN_NOT_ENABLED,
            "\n  [device=%p]\n  [surface=%p]",
            (const void*)device,
            (const void*)surface);
        return;
    }

    inner->backend->vtbl1->getSurfaceCapabilities(inner, surfaceDebug->base.inner, caps);
}