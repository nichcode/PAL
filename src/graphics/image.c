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

#include "pal2/graphics/image.h"
#include "platform.h"

PalResult PAL_CALL palCreateImage(
    PalDevice* device,
    const PalImageCreateInfo* info,
    PalImage** image)
{
    if (!device || !info || !image) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->width == 0 || info->height == 0 || info->depth == 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->mipLevelCount == 0 || info->arrayLayerCount == 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->usages == 0 || info->type >= PAL_IMAGE_TYPE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->format == PAL_FORMAT_UNDEFINED || info->format >= PAL_FORMAT_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->sampleCount >= PAL_SAMPLE_COUNT_COUNT || info->memoryUsage >= PAL_IMAGE_MEMORY_USAGE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalImage* backendImage = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    result = device->backend->vtbl1->createImage(device, info, &backendImage);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendImage->backend = device->backend;
    *image = backendImage;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyImage(PalImage* image)
{
    if (!image) {
        return;
    }

    image->backend->vtbl1->destroyImage(image);
}

void PAL_CALL palGetImageInfo(
    PalImage* image,
    PalImageInfo* info)
{
    ASSERT(image != nullptr, "image parameter is nullptr");
    ASSERT(info != nullptr, "info parameter is nullptr");

    image->backend->vtbl1->getImageInfo(image, info);
}

void PAL_CALL palGetImageMemoryRequirements(
    PalImage* image,
    PalMemoryRequirements* requirements)
{
    ASSERT(image != nullptr, "image parameter is nullptr");
    ASSERT(requirements != nullptr, "requirements parameter is nullptr");

    image->backend->vtbl1->getImageMemoryRequirements(image, requirements);
}

PalResult PAL_CALL palBindImageMemory(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset)
{
    if (!image || !memory) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return image->backend->vtbl1->bindImageMemory(image, memory, offset);
}

void PAL_CALL palComputeImageStagingRequirements(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(copyInfo != nullptr, "copyInfo parameter is nullptr");
    ASSERT(requirements != nullptr, "requirements parameter is nullptr");

    device->backend->vtbl1->computeImageStagingRequirements(device, imageFormat, copyInfo, requirements);
}

void PAL_CALL palWriteImageStaging(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(copyInfo != nullptr, "copyInfo parameter is nullptr");
    ASSERT(srcData != nullptr, "srcData parameter is nullptr");
    ASSERT(ptr != nullptr, "ptr parameter is nullptr");

    device->backend->vtbl1->writeImageStaging(device, imageFormat, copyInfo, srcData, ptr);
}

PalResult PAL_CALL palCreateImageView(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** imageView)
{
    if (!device || !image || !info || !imageView) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->format == PAL_FORMAT_UNDEFINED || info->format >= PAL_FORMAT_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->type >= PAL_IMAGE_VIEW_TYPE_COUNT || info->subresourceRange.aspect >= PAL_IMAGE_ASPECT_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->subresourceRange.mipLevelCount == 0 || info->subresourceRange.layerArrayCount == 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalImageView* backendImageView = nullptr;
    PalResult result = device->backend->vtbl1->createImageView(device, image, info, &backendImageView);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendImageView->backend = device->backend;
    *imageView = backendImageView;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyImageView(PalImageView* imageView)
{
    if (!imageView) {
        return;
    }

    imageView->backend->vtbl1->destroyImageView(imageView);
}