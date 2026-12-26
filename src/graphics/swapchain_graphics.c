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

#include "pal2/graphics/swapchain.h"
#include "backend_graphics.h"

PalResult PAL_CALL palCreateSwapchain(
    PalDevice* device,
    PalQueue* queue,
    PalSurface* surface,
    const PalSwapchainCreateInfo* info,
    PalSwapchain** swapchain)
{
    if (!device || !queue || !surface || !info || !swapchain) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->width == 0 || info->height == 0 || info->imageCount == 0 || info->imageArrayLayerCount == 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->presentMode >= PAL_PRESENT_MODE_COUNT || info->compositeAlpha >= PAL_COMPOSITE_ALPHA_COUNT ||
        info->format >= PAL_SURFACE_FORMAT_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!device->backend->vtbl1->createSwapchain) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalSwapchain* backendSwapchain = nullptr;
    result = device->backend->vtbl1->createSwapchain(device, queue, surface, info, &backendSwapchain);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    for (uint32_t i = 0;; i++) {
        PalImage* image = device->backend->vtbl1->getSwapchainImage(backendSwapchain, i);
        if (!image) {
            break;
        }
        image->backend = device->backend;
    }

    backendSwapchain->backend = device->backend;
    *swapchain = backendSwapchain;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroySwapchain(PalSwapchain* swapchain)
{
    if (!swapchain) {
        return;
    }

    swapchain->backend->vtbl1->destroySwapchain(swapchain);
}

PalImage* PAL_CALL palGetSwapchainImage(
    PalSwapchain* swapchain,
    uint32_t imageIndex)
{
    if (!swapchain) {
        return nullptr;
    }

    return swapchain->backend->vtbl1->getSwapchainImage(swapchain, imageIndex);
}

PalResult PAL_CALL palGetNextSwapchainImage(
    PalSwapchain* swapchain,
    const PalSwapchainNextImageInfo* info,
    uint32_t* index)
{
    if (!swapchain || !info || !index || (!info->signalSemaphore && !info->fence)) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return swapchain->backend->vtbl1->getNextSwapchainImage(swapchain, info, index);
}

PalResult PAL_CALL palPresentSwapchain(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore)
{
    if (!swapchain) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return swapchain->backend->vtbl1->presentSwapchain(swapchain, imageIndex, waitSemaphore);
}

PalResult PAL_CALL palResizeSwapchain(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight)
{
    if (!swapchain || newWidth == 0 || newHeight == 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = swapchain->backend->vtbl1->resizeSwapchain(swapchain, newWidth, newHeight);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    for (uint32_t i = 0;; i++) {
        PalImage* image = swapchain->backend->vtbl1->getSwapchainImage(swapchain, i);
        if (!image) {
            break;
        }
        image->backend = swapchain->backend;
    }

    return PAL_RESULT_SUCCESS;
}