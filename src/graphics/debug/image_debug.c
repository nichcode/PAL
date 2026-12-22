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
#include "pal2/graphics/image.h"
#include <string.h>

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalBool isImageViewTypeCompatible(
    PalImageType imageType,
    PalImageViewType viewType)
{
    switch (imageType) {
    case PAL_IMAGE_TYPE_1D: {
        return viewType == PAL_IMAGE_VIEW_TYPE_1D || viewType == PAL_IMAGE_VIEW_TYPE_1D_ARRAY;
    }

    case PAL_IMAGE_TYPE_2D: {
        return viewType == PAL_IMAGE_VIEW_TYPE_2D || viewType == PAL_IMAGE_VIEW_TYPE_2D_ARRAY ||
               viewType == PAL_IMAGE_VIEW_TYPE_CUBE || viewType == PAL_IMAGE_VIEW_TYPE_CUBE_ARRAY;
    }

    case PAL_IMAGE_TYPE_3D: {
        return viewType == PAL_IMAGE_VIEW_TYPE_3D;
    }

    default:
        return PAL_FALSE;
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createImageDebug(
    PalDevice* device,
    const PalImageCreateInfo* info,
    PalImage** image)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_IMAGE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    AdapterDebug* adapterDebug = deviceDebug->adapter;
    PalDevice* inner = deviceDebug->base.inner;
    const PalImageCapabilities* imgCaps = &adapterDebug->caps.imageCaps;

    if (info->width > imgCaps->maxWidth || info->height > imgCaps->maxHeight || info->depth > imgCaps->maxDepth) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_IMAGE_IMAGE_DIMENSIONS_EXCEED_LIMIT,
            "\n  [device=%p]\n  [dimensions=(%u, %u, %u)]\n  [maxDimensions=(%u, %u, %u)]",
            (const void*)device,
            info->width,
            info->height,
            info->depth,
            imgCaps->maxWidth,
            imgCaps->maxHeight,
            imgCaps->maxDepth);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalSampleCount maxSamples = adapterDebug->base.inner->backend->vtbl1->queryFormatSampleCount(
        adapterDebug->base.inner,
        info->format);

    if (info->sampleCount > maxSamples) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_IMAGE_IMAGE_SAMPLE_COUNT_EXCEED_LIMIT,
            "\n  [device=%p]\n  [format=%u]\n  [sampleCount=%u]\n  [maxSampleCount=%u]",
            (const void*)device,
            info->format,
            info->sampleCount,
            maxSamples);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    ImageDebug* imageDebug = palAllocate(g_Debug.allocator, sizeof(ImageDebug), 0);
    if (!imageDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(imageDebug, 0, sizeof(ImageDebug));

    PalImage* tmpImage = nullptr;
    PalResult result = inner->backend->vtbl1->createImage(inner, info, &tmpImage);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, imageDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpImage->backend = inner->backend;
    imageDebug->base.backend = deviceDebug->base.backend;
    imageDebug->base.device = deviceDebug;
    imageDebug->base.inner = tmpImage;
    imageDebug->base.type = PAL_NATIVE_HANDLE_TYPE_IMAGE;

    imageDebug->type = info->type;
    imageDebug->format = info->format;
    imageDebug->sampleCount = 0;
    imageDebug->isBound = (info->memoryUsage == PAL_IMAGE_MEMORY_USAGE_MANUAL) ? PAL_FALSE : PAL_TRUE;

    incrementCounter(&deviceDebug->childObjectCount);
    *image = (PalImage*)imageDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyImageDebug(PalImage* image)
{
    ImageDebug* imageDebug = (ImageDebug*)image;
    PalImage* inner = imageDebug->base.inner;
    DeviceDebug* deviceDebug = imageDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_IMAGE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyImage(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, imageDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

void PAL_CALL getImageInfoDebug(
    PalImage* image,
    PalImageInfo* info)
{
    if (!image || !info) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_IMAGE_INFO_INVALID_ARGUMENT,
            "\n  [image=%p]\n  [info=%p]",
            (const void*)image,
            (const void*)info);
        return;
    }

    ImageDebug* imageDebug = (ImageDebug*)image;
    PalImage* inner = imageDebug->base.inner;
    inner->backend->vtbl1->getImageInfo(inner, info);
}

void PAL_CALL getImageMemoryRequirementsDebug(
    PalImage* image,
    PalMemoryRequirements* requirements)
{
    if (!image || !requirements) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_IMAGE_MEMORY_REQUIREMENTS_INVALID_ARGUMENT,
            "\n  [image=%p]\n  [requirements=%p]",
            (const void*)image,
            (const void*)requirements);
        return;
    }

    ImageDebug* imageDebug = (ImageDebug*)image;
    PalImage* inner = imageDebug->base.inner;
    inner->backend->vtbl1->getImageMemoryRequirements(inner, requirements);
    imageDebug->requirements = *requirements;
}

PalResult PAL_CALL bindImageMemoryDebug(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset)
{
    ImageDebug* imageDebug = (ImageDebug*)image;
    ENTER_DEBUG_OBJECT(
        imageDebug,
        DEBUG_VUID_BIND_IMAGE_MEMORY_IMAGE_CONCURRENT_ACCESS,
        "\n  [image=%p]",
        (const void*)image);

    PalImage* inner = imageDebug->base.inner;
    MemoryDebug* memoryDebug = (MemoryDebug*)memory;

    if (imageDebug->isBound) {
        DEBUG_LOG_ERROR(DEBUG_VUID_BIND_IMAGE_MEMORY_IMAGE_ALREADY_BOUND, "\n  [image=%p]", (const void*)image);
        LEAVE_DEBUG_OBJECT(imageDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if ((imageDebug->requirements.supportedMemoryTypes & (1U << memoryDebug->type)) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_BIND_IMAGE_MEMORY_IMAGE_MEMORY_TYPE_MISMATCH,
            "\n  [image=%p]\n  [memory=%p]\n  [memoryType=%u]\n  [supportedMemoryTypes=0x%x]",
            (const void*)image,
            (const void*)memory,
            memoryDebug->type,
            imageDebug->requirements.supportedMemoryTypes);
        LEAVE_DEBUG_OBJECT(imageDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (offset > memoryDebug->size || (memoryDebug->size - offset) < imageDebug->requirements.size) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_BIND_IMAGE_MEMORY_IMAGE_MEMORY_BIND_SIZE,
            "\n  [image=%p]\n  [memory=%p]\n  [memorySize=%llu]\n  [offset=%llu]\n  [requiredSize=%llu]",
            (const void*)image,
            (const void*)memory,
            (unsigned long long)memoryDebug->size,
            (unsigned long long)offset,
            (unsigned long long)imageDebug->requirements.size);
        LEAVE_DEBUG_OBJECT(imageDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (imageDebug->requirements.alignment > 0 && (offset % imageDebug->requirements.alignment) != 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_BIND_IMAGE_MEMORY_IMAGE_MEMORY_BIND_ALIGNMENT,
            "\n  [image=%p]\n  [offset=%llu]\n  [requiredAlignment=%llu]",
            (const void*)image,
            (unsigned long long)offset,
            (unsigned long long)imageDebug->requirements.alignment);
        LEAVE_DEBUG_OBJECT(imageDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = inner->backend->vtbl1->bindImageMemory(inner, memoryDebug->base.inner, offset);
    if (result == PAL_RESULT_SUCCESS) {
        imageDebug->isBound = PAL_TRUE;
    }

    LEAVE_DEBUG_OBJECT(imageDebug);
    return result;
}

void PAL_CALL computeImageStagingRequirementsDebug(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;
    inner->backend->vtbl1->computeImageStagingRequirements(inner, imageFormat, copyInfo, requirements);
}

void PAL_CALL writeImageStagingDebug(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;
    inner->backend->vtbl1->writeImageStaging(inner, imageFormat, copyInfo, srcData, ptr);
}

PalResult PAL_CALL createImageViewDebug(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** imageView)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_IMAGE_VIEW_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;
    ImageDebug* imageDebug = (ImageDebug*)image;

    if (!isImageViewTypeCompatible(imageDebug->type, info->type)) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_IMAGE_VIEW_IMAGE_VIEW_TYPE_INCOMPATIBLE,
            "\n  [image=%p]\n  [imageType=%u]\n  [viewType=%u]",
            (const void*)image,
            imageDebug->type,
            info->type);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->type == PAL_IMAGE_VIEW_TYPE_CUBE_ARRAY &&
        (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_IMAGE_VIEW_CUBE_ARRAY) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_IMAGE_VIEW_IMAGE_VIEW_CUBE_ARRAY_NOT_ENABLED,
            "\n  [device=%p]\n  [viewType=%u]",
            (const void*)device,
            info->type);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    ImageViewDebug* imageViewDebug = palAllocate(g_Debug.allocator, sizeof(ImageViewDebug), 0);
    if (!imageViewDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(imageViewDebug, 0, sizeof(ImageViewDebug));

    PalImageView* tmpImageView = nullptr;
    PalResult result = inner->backend->vtbl1->createImageView(inner, imageDebug->base.inner, info, &tmpImageView);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, imageViewDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpImageView->backend = inner->backend;
    imageViewDebug->base.backend = deviceDebug->base.backend;
    imageViewDebug->base.device = deviceDebug;
    imageViewDebug->base.inner = tmpImageView;
    imageViewDebug->base.type = PAL_NATIVE_HANDLE_TYPE_IMAGE_VIEW;

    imageViewDebug->format = info->format;
    imageViewDebug->sampleCount = imageDebug->sampleCount;

    imageViewDebug->swapchain = imageDebug->swapchain;
    if (imageViewDebug->swapchain) {
        imageViewDebug->swapchain->aliveViewCount++;
    }

    incrementCounter(&deviceDebug->childObjectCount);
    *imageView = (PalImageView*)imageViewDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyImageViewDebug(PalImageView* imageView)
{
    ImageViewDebug* imageViewDebug = (ImageViewDebug*)imageView;
    PalImageView* inner = imageViewDebug->base.inner;
    DeviceDebug* deviceDebug = imageViewDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_IMAGE_VIEW_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyImageView(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    if (imageViewDebug->swapchain) {
        imageViewDebug->swapchain->aliveViewCount--;
    }

    palFree(g_Debug.allocator, imageViewDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}