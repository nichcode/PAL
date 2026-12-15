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
#include "pal2/graphics/swapchain.h"

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalResult wrapSwapchainImages(SwapchainDebug* swapchainDebug)
{
    const GraphicsBackend* realBackend = swapchainDebug->device->base->backend;
    PalSwapchain* baseSwapchain = swapchainDebug->base;

    uint32_t count = 0;
    while (realBackend->vtbl1->getSwapchainImage(baseSwapchain, count) != nullptr) {
        count++;
    }

    ImageDebug* images = palAllocate(g_Debug.allocator, sizeof(ImageDebug) * count, 0);
    if (!images) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    for (uint32_t i = 0; i < count; i++) {
        PalImage* baseImg = realBackend->vtbl1->getSwapchainImage(baseSwapchain, i);
        images[i].backend = &g_DebugBackend;
        images[i].adapter = swapchainDebug->adapter;
        images[i].base = baseImg;
        images[i].device = swapchainDebug->device;
        images[i].swapchain = swapchainDebug;
        images[i].boundMemory = nullptr;
        images[i].memoryUsage = PAL_IMAGE_MEMORY_USAGE_AUTO_GPU_ONLY;
        realBackend->vtbl1->getImageInfo(baseImg, &images[i].info);
        images[i].memReqs = (PalMemoryRequirements){0};
    }

    swapchainDebug->images = images;
    swapchainDebug->imageCount = count;
    swapchainDebug->acquiredImageCount = 0;
    return PAL_RESULT_SUCCESS;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createSwapchainDebug(
    PalDevice* device,
    PalQueue* queue,
    PalSurface* surface,
    const PalSwapchainCreateInfo* info,
    PalSwapchain** swapchain)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    QueueDebug* queueDebug = (QueueDebug*)queue;
    SurfaceDebug* surfaceDebug = (SurfaceDebug*)surface;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SWAPCHAIN)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_SWAPCHAIN_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (queueDebug->type != PAL_QUEUE_TYPE_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_SWAPCHAIN_QUEUE_NOT_GRAPHICS, (void*)queue);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    SwapchainDebug* swapchainDebug = palAllocate(g_Debug.allocator, sizeof(SwapchainDebug), 0);
    if (!swapchainDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalSwapchain* baseSwapchain = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createSwapchain(
        deviceDebug->base,
        queueDebug->base,
        surfaceDebug->base,
        info,
        &baseSwapchain);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, swapchainDebug);
        return result;
    }

    swapchainDebug->backend = &g_DebugBackend;
    swapchainDebug->adapter = deviceDebug->adapter;
    swapchainDebug->base = baseSwapchain;
    swapchainDebug->device = deviceDebug;
    swapchainDebug->images = nullptr;
    swapchainDebug->imageCount = 0;
    swapchainDebug->acquiredImageCount = 0;
    swapchainDebug->unfreedImageViewCount = 0;

    result = wrapSwapchainImages(swapchainDebug);
    if (result != PAL_RESULT_SUCCESS) {
        deviceDebug->base->backend->vtbl1->destroySwapchain(baseSwapchain);
        palFree(g_Debug.allocator, swapchainDebug);
        return result;
    }

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *swapchain = (PalSwapchain*)swapchainDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySwapchainDebug(PalSwapchain* swapchain)
{
    SwapchainDebug* swapchainDebug = (SwapchainDebug*)swapchain;
    DeviceDebug* deviceDebug = swapchainDebug->device;

    deviceDebug->base->backend->vtbl1->destroySwapchain(swapchainDebug->base);

    palFree(g_Debug.allocator, swapchainDebug->images);
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, swapchainDebug);
}

PalImage* PAL_CALL getSwapchainImageDebug(
    PalSwapchain* swapchain,
    uint32_t index)
{
    SwapchainDebug* swapchainDebug = (SwapchainDebug*)swapchain;

    if (index > swapchainDebug->imageCount) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_GET_SWAPCHAIN_IMAGE_INDEX_OUT_OF_BOUNDS,
            index,
            (void*)swapchain,
            swapchainDebug->imageCount);
        return nullptr;
    }

    if (index == swapchainDebug->imageCount) {
        return nullptr;
    }

    return (PalImage*)&swapchainDebug->images[index];
}

PalResult PAL_CALL getNextSwapchainImageDebug(
    PalSwapchain* swapchain,
    const PalSwapchainNextImageInfo* info,
    uint32_t* index)
{
    SwapchainDebug* swapchainDebug = (SwapchainDebug*)swapchain;
    SemaphoreDebug* semephoreDebug = (SemaphoreDebug*)info->signalSemaphore;
    FenceDebug* fenceDebug = (FenceDebug*)info->fence;

    PalSwapchainNextImageInfo unwrappedInfo = *info;
    unwrappedInfo.signalSemaphore = semDebug ? semDebug->base : nullptr;
    unwrappedInfo.fence = fenceDebug ? fenceDebug->base : nullptr;

    PalResult result = swapchainDebug->device->base->backend->vtbl1->getNextSwapchainImage(
        swapchainDebug->base,
        &unwrappedInfo,
        index);

    if (result == PAL_RESULT_SUCCESS) {
        swapchainDebug->acquiredImageCount++;
        if (semDebug) {
            semDebug->inUseCount++;
        }

        if (fenceDebug) {
            fenceDebug->inUseCount++;
        }
    }

    return result;
}

PalResult PAL_CALL presentSwapchainDebug(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore)
{
    SwapchainDebug* swapchainDebug = (SwapchainDebug*)swapchain;
    SemaphoreDebug* semephoreDebug = (SemaphoreDebug*)waitSemaphore;

    if (imageIndex >= swapchainDebug->imageCount) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_PRESENT_IMAGE_INDEX_OUT_OF_BOUNDS,
            imageIndex,
            (void*)swapchain,
            swapchainDebug->imageCount);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = swapchainDebug->device->base->backend->vtbl1->presentSwapchain(
        swapchainDebug->base,
        imageIndex,
        semephoreDebug ? semephoreDebug->base : nullptr);
    if (result == PAL_RESULT_SUCCESS && swapchainDebug->acquiredImageCount > 0) {
        swapchainDebug->acquiredImageCount--;
    }

    return result;
}

PalResult PAL_CALL resizeSwapchainDebug(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight)
{
    SwapchainDebug* swapchainDebug = (SwapchainDebug*)swapchain;

    if (swapchainDebug->acquiredImageCount > 0) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_RESIZE_SWAPCHAIN_IMAGES_IN_USE, (void*)swapchain);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (swapchainDebug->unfreedImageViewCount > 0) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_RESIZE_SWAPCHAIN_UNFREED_IMAGE_VIEWS,
            (void*)swapchain,
            swapchainDebug->unfreedImageViewCount);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = swapchainDebug->device->base->backend->vtbl1->resizeSwapchain(
        swapchainDebug->base,
        newWidth,
        newHeight);
        
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    palFree(g_Debug.allocator, swapchainDebug->images);
    swapchainDebug->images = nullptr;
    swapchainDebug->imageCount = 0;

    return wrapSwapchainImages(swapchainDebug);
}