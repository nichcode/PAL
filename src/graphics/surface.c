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

#include "pal2/graphics/surface.h"
#include "platform.h"

PalResult PAL_CALL palCreateSurface(
    PalDevice* device,
    void* window,
    void* windowInstance,
    PalWindowInstanceType instanceType,
    PalSurface** surface)
{
    if (!device || !window || !windowInstance || !surface) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (instanceType >= PAL_WINDOW_INSTANCE_TYPE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalSurface* backendSurface = nullptr;
    PalResult ret;
    ret = device->backend->vtbl1->createSurface(device, window, windowInstance, instanceType, &backendSurface);
    if (ret != PAL_RESULT_SUCCESS) {
        return ret;
    }

    backendSurface->backend = device->backend;
    *surface = backendSurface;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroySurface(PalSurface* surface)
{
    if (!surface) {
        return;
    }

    surface->backend->vtbl1->destroySurface(surface);
}

void PAL_CALL palGetSurfaceCapabilities(
    PalDevice* device,
    PalSurface* surface,
    PalSurfaceCapabilities* caps)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(surface != nullptr, "surface parameter is nullptr");
    ASSERT(caps != nullptr, "caps parameter is nullptr");

    device->backend->vtbl1->getSurfaceCapabilities(device, surface, caps);
}