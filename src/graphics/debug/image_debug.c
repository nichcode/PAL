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

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalBool isImageViewTypeCompatible(
    PalImageType imageType,
    PalImageViewType viewType)
{
    switch (imageType) {
    case PAL_IMAGE_TYPE_1D: {
        return (viewType == PAL_IMAGE_VIEW_TYPE_1D || viewType == PAL_IMAGE_VIEW_TYPE_1D_ARRAY);
    }

    case PAL_IMAGE_TYPE_2D: {
        return (
            viewType == PAL_IMAGE_VIEW_TYPE_2D || viewType == PAL_IMAGE_VIEW_TYPE_2D_ARRAY ||
            viewType == PAL_IMAGE_VIEW_TYPE_CUBE || viewType == PAL_IMAGE_VIEW_TYPE_CUBE_ARRAY);
    }

    case PAL_IMAGE_TYPE_3D: {
        return (viewType == PAL_IMAGE_VIEW_TYPE_3D);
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
    const PalImageCapabilities* imgCaps = &deviceDebug->adapter->caps.imageCaps;
    const GraphicsBackend* realBackend = deviceDebug->base->backend;

    PalSampleCount maxSamples = realBackend->vtbl1->queryFormatSampleCount(deviceDebug->adapter->base, info->format);

    if (info->width > imgCaps->maxWidth || info->height > imgCaps->maxHeight || info->depth > imgCaps->maxDepth ||
        info->mipLevelCount > imgCaps->maxMipLevels || info->arrayLayerCount > imgCaps->maxArrayLayers ||
        info->sampleCount > maxSamples) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_CREATE_IMAGE_EXCEEDS_LIMITS,
            info->width,
            info->height,
            info->depth,
            info->mipLevelCount,
            info->arrayLayerCount,
            (uint32_t)info->sampleCount);

        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    ImageDebug* imageDebug = palAllocate(g_Debug.allocator, sizeof(ImageDebug), 0);
    if (!imageDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalImage* baseImage = nullptr;
    PalResult result = realBackend->vtbl1->createImage(deviceDebug->base, info, &baseImage);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, imageDebug);
        return result;
    }

    imageDebug->backend = &g_DebugBackend;
    imageDebug->adapter = deviceDebug->adapter;
    imageDebug->base = baseImage;
    imageDebug->device = deviceDebug;
    imageDebug->swapchain = nullptr;
    imageDebug->boundMemory = nullptr;
    imageDebug->memoryUsage = info->memoryUsage;
    realBackend->vtbl1->getImageInfo(baseImage, &imageDebug->info);
    realBackend->vtbl1->getImageMemoryRequirements(baseImage, &imageDebug->memReqs);

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *image = (PalImage*)imageDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyImageDebug(PalImage* image)
{
    ImageDebug* imageDebug = (ImageDebug*)image;
    DeviceDebug* deviceDebug = imageDebug->device;

    deviceDebug->base->backend->vtbl1->destroyImage(imageDebug->base);
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, imageDebug);
}

void PAL_CALL getImageInfoDebug(
    PalImage* image,
    PalImageInfo* info)
{
    ImageDebug* imageDebug = (ImageDebug*)image;
    *info = imageDebug->info;
}

void PAL_CALL getImageMemoryRequirementsDebug(
    PalImage* image,
    PalMemoryRequirements* requirements)
{
    ImageDebug* imageDebug = (ImageDebug*)image;
    *requirements = imageDebug->memReqs;
}

PalResult PAL_CALL bindImageMemoryDebug(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset)
{
    ImageDebug* imageDebug = (ImageDebug*)image;
    MemoryDebug* memoryDebug = (MemoryDebug*)memory;

    if (imageDebug->memoryUsage != PAL_IMAGE_MEMORY_USAGE_MANUAL || imageDebug->boundMemory != nullptr) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_BIND_MEMORY_ALREADY_BOUND, (void*)image);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    const PalMemoryRequirements* reqs = &imageDebug->memReqs;
    if (memoryDebug->memoryMask != reqs->memoryMask || (reqs->supportedMemoryTypes & (1U << memoryDebug->type)) == 0) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_BIND_MEMORY_INCOMPATIBLE_MASK,
            (void*)memory,
            (unsigned long long)memoryDebug->memoryMask,
            (uint32_t)memoryDebug->type,
            (void*)image,
            (unsigned long long)reqs->memoryMask,
            reqs->supportedMemoryTypes);

        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if ((reqs->alignment > 0 && (offset % reqs->alignment) != 0) || offset > memoryDebug->size ||
        (memoryDebug->size - offset) < reqs->size) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_BIND_IMAGE_MEMORY_REQUIREMENTS_MISMATCH,
            (unsigned long long)offset,
            (unsigned long long)memoryDebug->size,
            (void*)image,
            (unsigned long long)reqs->alignment,
            (unsigned long long)reqs->size);

        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = imageDebug->base->backend->vtbl1->bindImageMemory(imageDebug->base, memoryDebug->base, offset);
    if (result == PAL_RESULT_SUCCESS) {
        imageDebug->boundMemory = memoryDebug;
    }

    return result;
}

void PAL_CALL computeImageStagingRequirementsDebug(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    deviceDebug->base->backend->vtbl1->computeImageStagingRequirements(
        deviceDebug->base,
        imageFormat,
        copyInfo,
        requirements);
}

void PAL_CALL writeImageStagingDebug(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    deviceDebug->base->backend->vtbl1->writeImageStaging(deviceDebug->base, imageFormat, copyInfo, srcData, ptr);
}

PalResult PAL_CALL createImageViewDebug(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** imageView)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ImageDebug* imageDebug = (ImageDebug*)image;

    if (!isImageViewTypeCompatible(imageDebug->info.type, info->type)) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_CREATE_IMAGE_VIEW_INCOMPATIBLE_TYPE,
            (uint32_t)info->type,
            (void*)image,
            (uint32_t)imageDebug->info.type);

        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->type == PAL_IMAGE_VIEW_TYPE_CUBE_ARRAY &&
        !(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_IMAGE_VIEW_CUBE_ARRAY)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_IMAGE_VIEW_CUBE_ARRAY_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    ImageViewDebug* viewDebug = palAllocate(g_Debug.allocator, sizeof(ImageViewDebug), 0);
    if (!viewDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalImageView* baseView = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createImageView(
        deviceDebug->base,
        imageDebug->base,
        info,
        &baseView);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, viewDebug);
        return result;
    }

    viewDebug->backend = &g_DebugBackend;
    viewDebug->adapter = deviceDebug->adapter;
    viewDebug->base = baseView;
    viewDebug->device = deviceDebug;
    viewDebug->image = imageDebug;

    if (imageDebug->swapchain) {
        imageDebug->swapchain->unfreedImageViewCount++;
    }

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *imageView = (PalImageView*)viewDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyImageViewDebug(PalImageView* imageView)
{
    ImageViewDebug* viewDebug = (ImageViewDebug*)imageView;
    DeviceDebug* deviceDebug = viewDebug->device;

    if (viewDebug->image && viewDebug->image->swapchain) {
        viewDebug->image->swapchain->unfreedImageViewCount--;
    }

    deviceDebug->base->backend->vtbl1->destroyImageView(viewDebug->base);
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, viewDebug);
}