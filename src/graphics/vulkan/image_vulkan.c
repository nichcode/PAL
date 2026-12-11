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

#include "pal2/core/pack.h"
#include "pal2/graphics/image.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static uint32_t getFormatSize(PalFormat format)
{
    switch (format) {
    case PAL_FORMAT_R8_UNORM:
    case PAL_FORMAT_R8_SNORM:
    case PAL_FORMAT_R8_UINT:
    case PAL_FORMAT_R8_SINT:
    case PAL_FORMAT_R8_SRGB:
    case PAL_FORMAT_S8_UINT:
        return 1;

    case PAL_FORMAT_R16_UNORM:
    case PAL_FORMAT_R16_SNORM:
    case PAL_FORMAT_R16_UINT:
    case PAL_FORMAT_R16_SINT:
    case PAL_FORMAT_R16_SFLOAT:
    case PAL_FORMAT_R8G8_UNORM:
    case PAL_FORMAT_R8G8_SNORM:
    case PAL_FORMAT_R8G8_UINT:
    case PAL_FORMAT_R8G8_SINT:
    case PAL_FORMAT_R8G8_SRGB:
    case PAL_FORMAT_D16_UNORM:
        return 2;

    case PAL_FORMAT_R8G8B8_UNORM:
    case PAL_FORMAT_R8G8B8_SNORM:
    case PAL_FORMAT_R8G8B8_UINT:
    case PAL_FORMAT_R8G8B8_SINT:
    case PAL_FORMAT_R8G8B8_SRGB:
    case PAL_FORMAT_B8G8R8_UNORM:
    case PAL_FORMAT_B8G8R8_SNORM:
    case PAL_FORMAT_B8G8R8_UINT:
    case PAL_FORMAT_B8G8R8_SINT:
    case PAL_FORMAT_B8G8R8_SRGB:
    case PAL_FORMAT_D16_UNORM_S8_UINT:
        return 3;

    case PAL_FORMAT_R32_UINT:
    case PAL_FORMAT_R32_SINT:
    case PAL_FORMAT_R32_SFLOAT:
    case PAL_FORMAT_R16G16_UNORM:
    case PAL_FORMAT_R16G16_SNORM:
    case PAL_FORMAT_R16G16_UINT:
    case PAL_FORMAT_R16G16_SINT:
    case PAL_FORMAT_R16G16_SFLOAT:
    case PAL_FORMAT_R8G8B8A8_UNORM:
    case PAL_FORMAT_R8G8B8A8_SNORM:
    case PAL_FORMAT_R8G8B8A8_UINT:
    case PAL_FORMAT_R8G8B8A8_SINT:
    case PAL_FORMAT_R8G8B8A8_SRGB:
    case PAL_FORMAT_B8G8R8A8_UNORM:
    case PAL_FORMAT_B8G8R8A8_SNORM:
    case PAL_FORMAT_B8G8R8A8_UINT:
    case PAL_FORMAT_B8G8R8A8_SINT:
    case PAL_FORMAT_B8G8R8A8_SRGB:
    case PAL_FORMAT_D32_SFLOAT:
    case PAL_FORMAT_D24_UNORM_S8_UINT:
        return 4;

    case PAL_FORMAT_D32_SFLOAT_S8_UINT:
        return 5;

    case PAL_FORMAT_R16G16B16_UNORM:
    case PAL_FORMAT_R16G16B16_SNORM:
    case PAL_FORMAT_R16G16B16_UINT:
    case PAL_FORMAT_R16G16B16_SINT:
    case PAL_FORMAT_R16G16B16_SFLOAT:
        return 6;

    case PAL_FORMAT_R64_UINT:
    case PAL_FORMAT_R64_SINT:
    case PAL_FORMAT_R64_SFLOAT:
    case PAL_FORMAT_R32G32_UINT:
    case PAL_FORMAT_R32G32_SINT:
    case PAL_FORMAT_R32G32_SFLOAT:
    case PAL_FORMAT_R16G16B16A16_UNORM:
    case PAL_FORMAT_R16G16B16A16_SNORM:
    case PAL_FORMAT_R16G16B16A16_UINT:
    case PAL_FORMAT_R16G16B16A16_SINT:
    case PAL_FORMAT_R16G16B16A16_SFLOAT:
        return 8;

    case PAL_FORMAT_R32G32B32_UINT:
    case PAL_FORMAT_R32G32B32_SINT:
    case PAL_FORMAT_R32G32B32_SFLOAT:
        return 12;

    case PAL_FORMAT_R64G64_UINT:
    case PAL_FORMAT_R64G64_SINT:
    case PAL_FORMAT_R64G64_SFLOAT:
    case PAL_FORMAT_R32G32B32A32_UINT:
    case PAL_FORMAT_R32G32B32A32_SINT:
    case PAL_FORMAT_R32G32B32A32_SFLOAT:
        return 16;

    case PAL_FORMAT_R64G64B64_UINT:
    case PAL_FORMAT_R64G64B64_SINT:
    case PAL_FORMAT_R64G64B64_SFLOAT:
        return 24;

    case PAL_FORMAT_R64G64B64A64_UINT:
    case PAL_FORMAT_R64G64B64A64_SINT:
    case PAL_FORMAT_R64G64B64A64_SFLOAT:
        return 32;
    }

    return 0;
}

static VkImageUsageFlags imageUsageToVk(PalImageUsages usages)
{
    VkImageUsageFlags flags = 0;
    if (usages & PAL_IMAGE_USAGE_COLOR_ATTACHEMENT) {
        flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    }

    if (usages & PAL_IMAGE_USAGE_DEPTH_ATTACHEMENT) {
        flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    }

    if (usages & PAL_IMAGE_USAGE_TRANSFER_SRC) {
        flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    }

    if (usages & PAL_IMAGE_USAGE_TRANSFER_DST) {
        flags |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    }

    if (usages & PAL_IMAGE_USAGE_STORAGE) {
        flags |= VK_IMAGE_USAGE_STORAGE_BIT;
    }

    if (usages & PAL_IMAGE_USAGE_SAMPLED) {
        flags |= VK_IMAGE_USAGE_SAMPLED_BIT;
    }

    if (usages & PAL_IMAGE_USAGE_FRAGMENT_SHADING_RATE) {
        flags |= VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR;
    }

    return flags;
}

static VkImageViewType imageViewTypeToVk(PalImageViewType type)
{
    switch (type) {
    case PAL_IMAGE_VIEW_TYPE_1D:
        return VK_IMAGE_VIEW_TYPE_1D;

    case PAL_IMAGE_VIEW_TYPE_1D_ARRAY:
        return VK_IMAGE_VIEW_TYPE_1D_ARRAY;

    case PAL_IMAGE_VIEW_TYPE_2D:
        return VK_IMAGE_VIEW_TYPE_2D;

    case PAL_IMAGE_VIEW_TYPE_2D_ARRAY:
        return VK_IMAGE_VIEW_TYPE_2D_ARRAY;

    case PAL_IMAGE_VIEW_TYPE_3D:
        return VK_IMAGE_VIEW_TYPE_3D;

    case PAL_IMAGE_VIEW_TYPE_CUBE:
        return VK_IMAGE_VIEW_TYPE_CUBE;

    case PAL_IMAGE_VIEW_TYPE_CUBE_ARRAY:
        return VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
    }

    return VK_IMAGE_VIEW_TYPE_2D;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createImageVk(
    PalDevice* device,
    const PalImageCreateInfo* info,
    PalImage** image)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceVk* deviceVk = (DeviceVk*)device;
    ImageVk* imageVk = palAllocate(g_Vk.allocator, sizeof(ImageVk), 0);
    MemoryVk* memory = nullptr;

    if (!imageVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    memset(imageVk, 0, sizeof(ImageVk));

    if (info->memoryUsage != PAL_IMAGE_MEMORY_USAGE_MANUAL) {
        memory = palAllocate(g_Vk.allocator, sizeof(MemoryVk), 0);
        if (!memory) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
            goto cleanup;
        }
        memset(memory, 0, sizeof(MemoryVk));
    }

    VkImageCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    createInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    createInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    createInfo.extent.width = info->width;
    createInfo.extent.height = info->height;
    createInfo.extent.depth = info->depth;
    createInfo.arrayLayers = info->arrayLayerCount;
    createInfo.mipLevels = info->mipLevelCount;
    createInfo.format = formatToVk(info->format);
    createInfo.samples = samplesToVk(info->sampleCount);
    createInfo.usage = imageUsageToVk(info->usages);

    createInfo.imageType = VK_IMAGE_TYPE_2D;
    if (info->type == PAL_IMAGE_TYPE_3D) {
        createInfo.imageType = VK_IMAGE_TYPE_3D;
    } else if (info->type == PAL_IMAGE_TYPE_1D) {
        createInfo.imageType = VK_IMAGE_TYPE_1D;
    } else if (info->arrayLayerCount >= 6 && info->width == info->height) {
        createInfo.flags |= VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    }

    VkResult result = g_Vk.createImage(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &imageVk->handle);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    imageVk->isMemoryManaged = PAL_FALSE;
    if (info->memoryUsage != PAL_IMAGE_MEMORY_USAGE_MANUAL) {
        PalMemoryType memoryType = PAL_MEMORY_TYPE_GPU_ONLY;

        VkMemoryRequirements memReq = {0};
        g_Vk.getImageMemoryRequirements(deviceVk->handle, imageVk->handle, &memReq);

        uint32_t memoryMask = deviceVk->memoryClassMask[memoryType] & memReq.memoryTypeBits;
        uint32_t memoryIndex = findBestMemoryIndexVk(deviceVk->phyDevice, memoryMask);
        if (memoryIndex == UINT32_MAX) {
            palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
            goto cleanup;
        }

        VkMemoryAllocateInfo allocateInfo = {0};
        allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocateInfo.allocationSize = memReq.size;
        allocateInfo.memoryTypeIndex = memoryIndex;

        result = g_Vk.allocateMemory(deviceVk->handle, &allocateInfo, &g_Vk.allocatorVk, &memory->handle);
        if (result != VK_SUCCESS) {
            palResult = makeResultVk(result);
            goto cleanup;
        }

        result = g_Vk.bindImageMemory(deviceVk->handle, imageVk->handle, memory->handle, 0);
        if (result != VK_SUCCESS) {
            palResult = makeResultVk(result);
            goto cleanup;
        }

        memory->type = memoryType;
        imageVk->isMemoryManaged = PAL_TRUE;
    }

    imageVk->device = deviceVk;
    imageVk->info.type = info->type;
    imageVk->info.format = info->format;
    imageVk->info.usages = info->usages;
    imageVk->info.height = info->height;
    imageVk->info.mipLevelCount = info->mipLevelCount;
    imageVk->info.sampleCount = info->sampleCount;
    imageVk->info.width = info->width;
    imageVk->info.depth = info->depth;
    imageVk->info.arrayLayerCount = info->arrayLayerCount;
    imageVk->info.belongsToSwapchain = PAL_FALSE;

    imageVk->memory = memory;
    *image = (PalImage*)imageVk;

    return PAL_RESULT_SUCCESS;

cleanup:
    if (memory) {
        if (memory->handle) {
            g_Vk.freeMemory(deviceVk->handle, memory->handle, &g_Vk.allocatorVk);
        }
        palFree(g_Vk.allocator, memory);
    }

    if (imageVk) {
        if (imageVk->handle) {
            g_Vk.destroyImage(deviceVk->handle, imageVk->handle, &g_Vk.allocatorVk);
        }
        palFree(g_Vk.allocator, imageVk);
    }

    return palResult;
}

void PAL_CALL destroyImageVk(PalImage* image)
{
    ImageVk* imageVk = (ImageVk*)image;
    if (imageVk->info.belongsToSwapchain) {
        return;
    }

    g_Vk.destroyImage(imageVk->device->handle, imageVk->handle, &g_Vk.allocatorVk);
    if (imageVk->isMemoryManaged) {
        g_Vk.freeMemory(imageVk->device->handle, imageVk->memory->handle, &g_Vk.allocatorVk);
        palFree(g_Vk.allocator, imageVk->memory);
    }

    palFree(g_Vk.allocator, imageVk);
}

void PAL_CALL getImageInfoVk(
    PalImage* image,
    PalImageInfo* info)
{
    ImageVk* imageVk = (ImageVk*)image;
    *info = imageVk->info;
}

void PAL_CALL getImageMemoryRequirementsVk(
    PalImage* image,
    PalMemoryRequirements* requirements)
{
    ImageVk* imageVk = (ImageVk*)image;
    if (imageVk->info.belongsToSwapchain) {
        return;
    }

    DeviceVk* device = imageVk->device;
    VkMemoryRequirements memReq = {0};
    g_Vk.getImageMemoryRequirements(device->handle, imageVk->handle, &memReq);

    requirements->alignment = (uint64_t)memReq.alignment;
    requirements->size = (uint64_t)memReq.size;
    requirements->memoryMask = palPackUint32(memReq.memoryTypeBits, 0);
    requirements->supportedMemoryTypes = 0;

    if ((memReq.memoryTypeBits & device->memoryClassMask[PAL_MEMORY_TYPE_GPU_ONLY]) != 0) {
        requirements->supportedMemoryTypes |= (1u << PAL_MEMORY_TYPE_GPU_ONLY);
    }
}

PalResult PAL_CALL bindImageMemoryVk(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset)
{
    ImageVk* imageVk = (ImageVk*)image;
    if (imageVk->info.belongsToSwapchain) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    if (imageVk->memory) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    MemoryVk* memoryVk = (MemoryVk*)memory;
    VkResult result = g_Vk.bindImageMemory(imageVk->device->handle, imageVk->handle, memoryVk->handle, offset);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    imageVk->memory = memoryVk;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL computeImageStagingRequirementsVk(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements)
{
    (void)device;

    uint32_t imageFormatSize = getFormatSize(imageFormat);
    uint32_t length = copyInfo->bufferRowLength ? copyInfo->bufferRowLength : copyInfo->imageWidth;
    uint32_t height = copyInfo->bufferImageHeight ? copyInfo->bufferImageHeight : copyInfo->imageHeight;
    uint32_t layers = copyInfo->ImageArrayLayerCount ? copyInfo->ImageArrayLayerCount : 1;
    uint64_t rowPitch = (uint64_t)length * imageFormatSize;

    requirements->bufferRowLength = length;
    requirements->bufferImageHeight = height;
    requirements->bufferSize = rowPitch * height * copyInfo->imageDepth * layers;
}

void PAL_CALL writeImageStagingVk(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr)
{
    (void)device;

    uint32_t imageFormatSize = getFormatSize(imageFormat);
    uint32_t rowLength = copyInfo->bufferRowLength ? copyInfo->bufferRowLength : copyInfo->imageWidth;
    uint32_t imageHeight = copyInfo->bufferImageHeight ? copyInfo->bufferImageHeight : copyInfo->imageHeight;
    uint32_t layers = copyInfo->ImageArrayLayerCount ? copyInfo->ImageArrayLayerCount : 1;

    size_t dstRowPitch = (size_t)rowLength * imageFormatSize;
    size_t srcRowPitch = (size_t)copyInfo->imageWidth * imageFormatSize;
    size_t dstSlicePitch = dstRowPitch * imageHeight;
    size_t srcSlicePitch = srcRowPitch * copyInfo->imageHeight;
    size_t dstLayerPitch = dstSlicePitch * copyInfo->imageDepth;
    size_t srcLayerPitch = srcSlicePitch * copyInfo->imageDepth;

    uint8_t* dst = (uint8_t*)ptr + copyInfo->bufferOffset;
    const uint8_t* src = (const uint8_t*)srcData;

    for (uint32_t layer = 0; layer < layers; layer++) {
        for (uint32_t z = 0; z < copyInfo->imageDepth; z++) {
            for (uint32_t y = 0; y < copyInfo->imageHeight; y++) {
                memcpy(
                    dst + (size_t)layer * dstLayerPitch + (size_t)z * dstSlicePitch + (size_t)y * dstRowPitch,
                    src + (size_t)layer * srcLayerPitch + (size_t)z * srcSlicePitch + (size_t)y * srcRowPitch,
                    srcRowPitch);
            }
        }
    }
}

PalResult PAL_CALL createImageViewVk(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** imageView)
{
    VkResult result = VK_SUCCESS;
    ImageViewVk* imageViewVk = nullptr;
    DeviceVk* deviceVk = (DeviceVk*)device;
    ImageVk* imageVk = (ImageVk*)image;

    imageViewVk = palAllocate(g_Vk.allocator, sizeof(ImageViewVk), 0);
    if (!imageViewVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkImageViewCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    createInfo.format = formatToVk(info->format);
    createInfo.image = imageVk->handle;
    createInfo.viewType = imageViewTypeToVk(info->type);

    createInfo.subresourceRange.aspectMask = imageAspectToVk(info->subresourceRange.aspect);
    createInfo.subresourceRange.baseArrayLayer = info->subresourceRange.startArrayLayer;
    createInfo.subresourceRange.baseMipLevel = info->subresourceRange.startMipLevel;
    createInfo.subresourceRange.levelCount = info->subresourceRange.mipLevelCount;
    createInfo.subresourceRange.layerCount = info->subresourceRange.layerArrayCount;

    result = g_Vk.createImageView(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &imageViewVk->handle);

    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, imageViewVk);
        return makeResultVk(result);
    }

    imageViewVk->device = deviceVk;
    imageViewVk->image = imageVk;
    imageViewVk->layerCount = createInfo.subresourceRange.layerCount;
    *imageView = (PalImageView*)imageViewVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyImageViewVk(PalImageView* imageView)
{
    ImageViewVk* imageViewVk = (ImageViewVk*)imageView;
    g_Vk.destroyImageView(imageViewVk->device->handle, imageViewVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, imageViewVk);
}

#endif // PAL_HAS_VULKAN_BACKEND