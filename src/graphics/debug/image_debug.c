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
#include "debug_helper.h"

PalResult PAL_CALL createImageDebug(
    PalDevice* device,
    const PalImageCreateInfo* info,
    PalImage** image)
{
    (void)device;
    (void)info;
    (void)image;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyImageDebug(PalImage* image)
{
    (void)image;
}

void PAL_CALL getImageInfoDebug(
    PalImage* image,
    PalImageInfo* info)
{
    (void)image;
    (void)info;
}

void PAL_CALL getImageMemoryRequirementsDebug(
    PalImage* image,
    PalMemoryRequirements* requirements)
{
    (void)image;
    (void)requirements;
}

PalResult PAL_CALL bindImageMemoryDebug(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset)
{
    (void)image;
    (void)memory;
    (void)offset;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL computeImageStagingRequirementsDebug(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements)
{
    (void)device;
    (void)imageFormat;
    (void)copyInfo;
    (void)requirements;
}

void PAL_CALL writeImageStagingDebug(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr)
{
    (void)device;
    (void)imageFormat;
    (void)copyInfo;
    (void)srcData;
    (void)ptr;
}

PalResult PAL_CALL createImageViewDebug(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** imageView)
{
    (void)device;
    (void)image;
    (void)info;
    (void)imageView;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyImageViewDebug(PalImageView* imageView)
{
    (void)imageView;
}