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

PalResult PAL_CALL createSurfaceDebug(
    PalDevice* device,
    void* window,
    void* windowInstance,
    PalWindowInstanceType instanceType,
    PalSurface** surface)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SWAPCHAIN)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_SWAPCHAIN_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    SurfaceDebug* surfaceDebug = palAllocate(g_Debug.allocator, sizeof(SurfaceDebug), 0);
    if (!surfaceDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalSurface* baseSurface = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createSurface(
        deviceDebug->base,
        window,
        windowInstance,
        instanceType,
        &baseSurface);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, surfaceDebug);
        return result;
    }

    surfaceDebug->backend = &g_DebugBackend;
    surfaceDebug->adapter = deviceDebug->adapter;
    surfaceDebug->base = baseSurface;
    surfaceDebug->device = deviceDebug;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *surface = (PalSurface*)surfaceDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySurfaceDebug(PalSurface* surface)
{
    SurfaceDebug* surfaceDebug = (SurfaceDebug*)surface;
    DeviceDebug* deviceDebug = surfaceDebug->device;

    deviceDebug->base->backend->vtbl1->destroySurface(surfaceDebug->base);
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, surfaceDebug);
}

void PAL_CALL getSurfaceCapabilitiesDebug(
    PalDevice* device,
    PalSurface* surface,
    PalSurfaceCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    SurfaceDebug* surfaceDebug = (SurfaceDebug*)surface;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SWAPCHAIN)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_SWAPCHAIN_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->getSurfaceCapabilities(deviceDebug->base, surfaceDebug->base, caps);
}