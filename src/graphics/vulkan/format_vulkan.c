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

#include "pal2/graphics/format.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalSampleCount samplesFromVk(VkSampleCountFlags count)
{
    if (count & VK_SAMPLE_COUNT_64_BIT) {
        return PAL_SAMPLE_COUNT_64;

    } else if (count & VK_SAMPLE_COUNT_32_BIT) {
        return PAL_SAMPLE_COUNT_32;

    } else if (count & VK_SAMPLE_COUNT_16_BIT) {
        return PAL_SAMPLE_COUNT_16;

    } else if (count & VK_SAMPLE_COUNT_8_BIT) {
        return PAL_SAMPLE_COUNT_8;

    } else if (count & VK_SAMPLE_COUNT_4_BIT) {
        return PAL_SAMPLE_COUNT_4;

    } else if (count & VK_SAMPLE_COUNT_2_BIT) {
        return PAL_SAMPLE_COUNT_2;
    }

    return PAL_SAMPLE_COUNT_1;
}

static PalImageUsages imageUsageFromVk(VkFormatFeatureFlags flags)
{
    PalImageUsages usages = 0;
    if (flags & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT) {
        usages |= PAL_IMAGE_USAGE_COLOR_ATTACHEMENT;
    }

    if (flags & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
        usages |= PAL_IMAGE_USAGE_DEPTH_ATTACHEMENT;
    }

    if (flags & VK_FORMAT_FEATURE_TRANSFER_SRC_BIT) {
        usages |= PAL_IMAGE_USAGE_TRANSFER_SRC;
    }

    if (flags & VK_FORMAT_FEATURE_TRANSFER_DST_BIT) {
        usages |= PAL_IMAGE_USAGE_TRANSFER_DST;
    }

    if (flags & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) {
        usages |= PAL_IMAGE_USAGE_STORAGE;
    }

    if (flags & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) {
        usages |= PAL_IMAGE_USAGE_SAMPLED;
    }

    if (flags & VK_FORMAT_FEATURE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR) {
        usages |= PAL_IMAGE_USAGE_FRAGMENT_SHADING_RATE;
    }

    return usages;
}

/* =========================================================================
 * API
 * ========================================================================= */

void PAL_CALL enumerateFormatsVk(
    PalAdapter* adapter,
    uint32_t* count,
    PalFormatInfo* formats)
{
    uint32_t fmtCount = 0;
    uint32_t capacity = formats ? *count : 0;
    AdapterVk* adapterVk = (AdapterVk*)adapter;
    VkPhysicalDevice phyDevice = (VkPhysicalDevice)adapterVk->handle;
    VkFormatProperties props = {0};

    for (uint32_t i = 0; i < PAL_FORMAT_COUNT; i++) {
        VkFormat fmt = formatToVk((PalFormat)i);
        if (fmt == VK_FORMAT_UNDEFINED) {
            continue;
        }

        g_Vk.getPhysicalDeviceFormatProperties(phyDevice, fmt, &props);
        if (props.optimalTilingFeatures != 0) {
            if (formats) {
                if (fmtCount >= capacity) {
                    break;
                }

                PalFormatInfo* fmtInfo = &formats[fmtCount];
                fmtInfo->format = (PalFormat)i;
                fmtInfo->usages = imageUsageFromVk(props.optimalTilingFeatures);
                fmtInfo->sampleCount = PAL_SAMPLE_COUNT_COUNT;

                VkImageUsageFlags imageUsageVk = 0;
                if (fmtInfo->usages & PAL_IMAGE_USAGE_DEPTH_ATTACHEMENT) {
                    imageUsageVk = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
                } else if (fmtInfo->usages & PAL_IMAGE_USAGE_COLOR_ATTACHEMENT) {
                    imageUsageVk = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
                } else {
                    fmtInfo->sampleCount = PAL_SAMPLE_COUNT_1;
                }

                if (fmtInfo->sampleCount == PAL_SAMPLE_COUNT_COUNT) {
                    VkImageFormatProperties formatProps = {0};
                    VkResult result = g_Vk.getPhysicalDeviceImageFormatProperties(
                        phyDevice,
                        fmt,
                        VK_IMAGE_TYPE_2D,
                        VK_IMAGE_TILING_OPTIMAL,
                        imageUsageVk,
                        0,
                        &formatProps);

                    if (result != VK_SUCCESS) {
                        fmtInfo->sampleCount = PAL_SAMPLE_COUNT_1;
                    } else {
                        fmtInfo->sampleCount = samplesFromVk(formatProps.sampleCounts);
                    }
                }
            }
            fmtCount++;
        }
    }

    *count = fmtCount;
}

PalBool PAL_CALL isFormatSupportedVk(
    PalAdapter* adapter,
    PalFormat format)
{
    VkFormat fmt = formatToVk(format);
    if (fmt == VK_FORMAT_UNDEFINED) {
        return PAL_FALSE;
    }

    AdapterVk* adapterVk = (AdapterVk*)adapter;
    VkPhysicalDevice phyDevice = (VkPhysicalDevice)adapterVk->handle;
    VkFormatProperties props = {0};
    g_Vk.getPhysicalDeviceFormatProperties(phyDevice, fmt, &props);

    return (props.optimalTilingFeatures != 0) ? PAL_TRUE : PAL_FALSE;
}

PalImageUsages PAL_CALL queryFormatImageUsagesVk(
    PalAdapter* adapter,
    PalFormat format)
{
    VkFormat fmt = formatToVk(format);
    if (fmt == VK_FORMAT_UNDEFINED) {
        return PAL_IMAGE_USAGE_UNDEFINED;
    }

    AdapterVk* adapterVk = (AdapterVk*)adapter;
    VkPhysicalDevice phyDevice = (VkPhysicalDevice)adapterVk->handle;
    VkFormatProperties props = {0};

    g_Vk.getPhysicalDeviceFormatProperties(phyDevice, fmt, &props);
    if (props.optimalTilingFeatures == 0) {
        return PAL_IMAGE_USAGE_UNDEFINED;
    }

    return imageUsageFromVk(props.optimalTilingFeatures);
}

PalSampleCount PAL_CALL queryFormatSampleCountVk(
    PalAdapter* adapter,
    PalFormat format)
{
    VkFormat fmt = formatToVk(format);
    if (fmt == VK_FORMAT_UNDEFINED) {
        return PAL_SAMPLE_COUNT_1;
    }

    AdapterVk* adapterVk = (AdapterVk*)adapter;
    VkPhysicalDevice phyDevice = (VkPhysicalDevice)adapterVk->handle;
    VkFormatProperties props = {0};
    VkImageFormatProperties formatProps = {0};

    g_Vk.getPhysicalDeviceFormatProperties(phyDevice, fmt, &props);
    if (props.optimalTilingFeatures == 0) {
        return PAL_SAMPLE_COUNT_1;
    }

    VkImageUsageFlags imageUsageVk = 0;
    PalImageUsages imageUsages = imageUsageFromVk(props.optimalTilingFeatures);
    if (imageUsages & PAL_IMAGE_USAGE_DEPTH_ATTACHEMENT) {
        imageUsageVk = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    } else if (imageUsages & PAL_IMAGE_USAGE_COLOR_ATTACHEMENT) {
        imageUsageVk = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    } else {
        return PAL_SAMPLE_COUNT_1;
    }

    VkResult result = g_Vk.getPhysicalDeviceImageFormatProperties(
        phyDevice,
        fmt,
        VK_IMAGE_TYPE_2D,
        VK_IMAGE_TILING_OPTIMAL,
        imageUsageVk,
        0,
        &formatProps);

    if (result != VK_SUCCESS) {
        return PAL_SAMPLE_COUNT_1;
    }

    return samplesFromVk(formatProps.sampleCounts);
}

#endif // PAL_HAS_VULKAN_BACKEND