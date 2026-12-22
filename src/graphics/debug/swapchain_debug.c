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
#include <string.h>

/* =========================================================================
 * Helper
 * ========================================================================= */

static void populateImages(
    SwapchainDebug* swapchain,
    ImageDebug* images)
{
    PalImageInfo baseImageInfo = {0};
    for (uint32_t i = 0; i < swapchain->imageCount; i++) {
        ImageDebug* image = &images[i];
        image->base.backend = swapchain->base.backend;
        image->base.device = swapchain->base.device;
        image->base.inner = swapchain->base.inner->backend->vtbl1->getSwapchainImage(swapchain->base.inner, i);
        image->base.type = PAL_NATIVE_HANDLE_TYPE_IMAGE;

        if (i == 0) {
            swapchain->base.inner->backend->vtbl1->getImageInfo(image->base.inner, &baseImageInfo);
        }

        image->belongsToSwapchain = PAL_TRUE;
        image->format = baseImageInfo.format;
        image->isBound = PAL_TRUE;
        image->swapchain = swapchain;
        image->type = baseImageInfo.type;
        image->sampleCount = baseImageInfo.sampleCount;
    }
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
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_SWAPCHAIN_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;
    QueueDebug* queueDebug = (QueueDebug*)queue;
    SurfaceDebug* surfaceDebug = (SurfaceDebug*)surface;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SWAPCHAIN) == 0) {
        DEBUG_LOG_ERROR(DEBUG_VUID_CREATE_SWAPCHAIN_SWAPCHAIN_NOT_ENABLED, "\n  [device=%p]", (const void*)device);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (queueDebug->type != PAL_QUEUE_TYPE_GRAPHICS) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_SWAPCHAIN_SWAPCHAIN_QUEUE_NOT_GRAPHICS,
            "\n  [queue=%p]\n  [queueType=%u]",
            (const void*)queue,
            queueDebug->type);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    SwapchainDebug* swapchainDebug = palAllocate(g_Debug.allocator, sizeof(SwapchainDebug), 0);
    if (!swapchainDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    size_t imagesSizeInBytes = sizeof(ImageDebug) * (size_t)info->imageCount;
    ImageDebug* imagesDebug = palAllocate(g_Debug.allocator, imagesSizeInBytes, 0);
    if (!imagesDebug) {
        palFree(g_Debug.allocator, swapchainDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalBool* acquireImages = palAllocate(g_Debug.allocator, sizeof(PalBool) * info->imageCount, 0);
    if (!acquireImages) {
        palFree(g_Debug.allocator, swapchainDebug);
        palFree(g_Debug.allocator, imagesDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(swapchainDebug, 0, sizeof(SwapchainDebug));
    memset(imagesDebug, 0, imagesSizeInBytes);
    memset(acquireImages, 0, sizeof(PalBool) * info->imageCount);

    PalSwapchain* tmpSwapchain = nullptr;
    PalResult result = inner->backend->vtbl1->createSwapchain(
        inner,
        queueDebug->base.inner,
        surfaceDebug->base.inner,
        info,
        &tmpSwapchain);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, swapchainDebug);
        palFree(g_Debug.allocator, imagesDebug);
        palFree(g_Debug.allocator, acquireImages);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpSwapchain->backend = inner->backend;
    swapchainDebug->base.backend = deviceDebug->base.backend;
    swapchainDebug->base.device = deviceDebug;
    swapchainDebug->base.inner = tmpSwapchain;
    swapchainDebug->base.type = PAL_NATIVE_HANDLE_TYPE_SWAPCHAIN;

    swapchainDebug->acquiredImages = acquireImages;
    swapchainDebug->aliveViewCount = 0;
    swapchainDebug->images = imagesDebug;
    swapchainDebug->imageCount = info->imageCount;

    populateImages(swapchainDebug, imagesDebug);

    incrementCounter(&deviceDebug->childObjectCount);
    *swapchain = (PalSwapchain*)swapchainDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySwapchainDebug(PalSwapchain* swapchain)
{
    SwapchainDebug* swapchainDebug = (SwapchainDebug*)swapchain;
    PalSwapchain* inner = swapchainDebug->base.inner;
    DeviceDebug* deviceDebug = swapchainDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_SWAPCHAIN_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroySwapchain(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, swapchainDebug->acquiredImages);
    palFree(g_Debug.allocator, swapchainDebug->images);
    palFree(g_Debug.allocator, swapchainDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

PalImage* PAL_CALL getSwapchainImageDebug(
    PalSwapchain* swapchain,
    uint32_t index)
{
    SwapchainDebug* swapchainDebug = (SwapchainDebug*)swapchain;

    if (index >= swapchainDebug->imageCount) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_SWAPCHAIN_IMAGE_SWAPCHAIN_IMAGE_INDEX_OUT_OF_BOUNDS,
            "\n  [swapchain=%p]\n  [index=%u]\n  [imageCount=%u]",
            (const void*)swapchain,
            index,
            swapchainDebug->imageCount);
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
    ENTER_DEBUG_OBJECT(
        swapchainDebug,
        DEBUG_VUID_GET_NEXT_SWAPCHAIN_IMAGE_SWAPCHAIN_CONCURRENT_ACCESS,
        "\n  [swapchain=%p]",
        (const void*)swapchain);

    PalSwapchain* inner = swapchainDebug->base.inner;
    PalFence* fenceInner = nullptr;
    PalSemaphore* semaphoreInner = nullptr;

    if (info->signalSemaphore) {
        SemaphoreDebug* semaphoreDebug = (SemaphoreDebug*)info->signalSemaphore;
        semaphoreInner = semaphoreDebug->base.inner;

        if (semaphoreDebug->isTimeline) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_GET_NEXT_SWAPCHAIN_IMAGE_SWAPCHAIN_ACQUIRE_SEMAPHORE_NOT_BINARY,
                "\n  [swapchain=%p]\n  [signalSemaphore=%p]",
                (const void*)swapchain,
                (const void*)info->signalSemaphore);
            LEAVE_DEBUG_OBJECT(swapchainDebug);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    if (info->fence) {
        FenceDebug* fenceDebug = (FenceDebug*)info->fence;
        fenceInner = fenceDebug->base.inner;
    }

    PalSwapchainNextImageInfo innerNextImageInfo = {0};
    innerNextImageInfo.fence = fenceInner;
    innerNextImageInfo.signalSemaphore = semaphoreInner;
    innerNextImageInfo.timeout = info->timeout;

    PalResult result = inner->backend->vtbl1->getNextSwapchainImage(inner, &innerNextImageInfo, index);
    if (result == PAL_RESULT_SUCCESS) {
        swapchainDebug->acquiredImages[*index] = PAL_TRUE;
        swapchainDebug->acquiredCount++;
    }

    LEAVE_DEBUG_OBJECT(swapchainDebug);
    return result;
}

PalResult PAL_CALL presentSwapchainDebug(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore)
{
    CHECK_MAIN_THREAD(
        DEBUG_VUID_PRESENT_SWAPCHAIN_NOT_MAIN_THREAD,
        "\n  [swapchain=%p]",
        (const void*)swapchain);
        
    SwapchainDebug* swapchainDebug = (SwapchainDebug*)swapchain;
    PalSwapchain* inner = swapchainDebug->base.inner;
    PalSemaphore* semaphoreInner = nullptr;

    if (imageIndex >= swapchainDebug->imageCount) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_PRESENT_SWAPCHAIN_SWAPCHAIN_IMAGE_INDEX_OUT_OF_BOUNDS,
            "\n  [swapchain=%p]\n  [imageIndex=%u]\n  [imageCount=%u]",
            (const void*)swapchain,
            imageIndex,
            swapchainDebug->imageCount);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!swapchainDebug->acquiredImages[imageIndex]) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_PRESENT_SWAPCHAIN_SWAPCHAIN_IMAGE_NOT_ACQUIRED,
            "\n  [swapchain=%p]\n  [imageIndex=%u]",
            (const void*)swapchain,
            imageIndex);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (waitSemaphore) {
        SemaphoreDebug* semaphoreDebug = (SemaphoreDebug*)waitSemaphore;
        semaphoreInner = semaphoreDebug->base.inner;
    }

    PalResult result = inner->backend->vtbl1->presentSwapchain(inner, imageIndex, semaphoreInner);
    if (result == PAL_RESULT_SUCCESS) {
        swapchainDebug->acquiredImages[imageIndex] = PAL_FALSE;
        swapchainDebug->acquiredCount--;
    }

    return result;
}

PalResult PAL_CALL resizeSwapchainDebug(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight)
{
    SwapchainDebug* swapchainDebug = (SwapchainDebug*)swapchain;
    ENTER_DEBUG_OBJECT(
        swapchainDebug,
        DEBUG_VUID_RESIZE_SWAPCHAIN_SWAPCHAIN_CONCURRENT_ACCESS,
        "\n  [swapchain=%p]",
        (const void*)swapchain);

    PalSwapchain* inner = swapchainDebug->base.inner;

    if (swapchainDebug->acquiredCount > 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_RESIZE_SWAPCHAIN_SWAPCHAIN_IMAGES_IN_USE,
            "\n  [swapchain=%p]\n  [acquiredCount=%u]",
            (const void*)swapchain,
            swapchainDebug->acquiredCount);
        LEAVE_DEBUG_OBJECT(swapchainDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (swapchainDebug->aliveViewCount > 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_RESIZE_SWAPCHAIN_SWAPCHAIN_IMAGE_VIEWS_ALIVE,
            "\n  [swapchain=%p]\n  [aliveViewCount=%u]",
            (const void*)swapchain,
            swapchainDebug->aliveViewCount);
        LEAVE_DEBUG_OBJECT(swapchainDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = inner->backend->vtbl1->resizeSwapchain(inner, newWidth, newHeight);
    if (result == PAL_RESULT_SUCCESS) {
        populateImages(swapchainDebug, swapchainDebug->images);
    }

    LEAVE_DEBUG_OBJECT(swapchainDebug);
    return result;
}