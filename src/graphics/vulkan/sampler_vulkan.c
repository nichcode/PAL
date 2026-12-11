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

#include "pal2/graphics/sampler.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static VkFilter filterToVk(PalFilterMode mode)
{
    switch (mode) {
    case PAL_FILTER_MODE_NEAREST: {
        return VK_FILTER_NEAREST;
    }

    case PAL_FILTER_MODE_LINEAR: {
        return VK_FILTER_LINEAR;
    }
    }
    return VK_FILTER_NEAREST;
}

static VkSamplerMipmapMode mipmapModeToVk(PalSamplerMipmapMode mode)
{
    switch (mode) {
    case PAL_SAMPLER_MIPMAP_MODE_NEAREST: {
        return VK_SAMPLER_MIPMAP_MODE_NEAREST;
    }

    case PAL_SAMPLER_MIPMAP_MODE_LINEAR: {
        return VK_SAMPLER_MIPMAP_MODE_LINEAR;
    }
    }
    return VK_SAMPLER_MIPMAP_MODE_NEAREST;
}

static VkSamplerAddressMode addressModeToVk(PalSamplerAddressMode mode)
{
    switch (mode) {
    case PAL_SAMPLER_ADDRESS_MODE_REPEAT: {
        return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    }

    case PAL_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT: {
        return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    }
    case PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE: {
        return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    }
    case PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER: {
        return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    }
    }
    return VK_SAMPLER_ADDRESS_MODE_REPEAT;
}

static VkBorderColor borderColorToVk(PalBorderColor color)
{
    switch (color) {
    case PAL_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK: {
        return VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    }

    case PAL_BORDER_COLOR_INT_TRANSPARENT_BLACK: {
        return VK_BORDER_COLOR_INT_TRANSPARENT_BLACK;
    }

    case PAL_BORDER_COLOR_FLOAT_OPAQUE_BLACK: {
        return VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
    }

    case PAL_BORDER_COLOR_INT_OPAQUE_BLACK: {
        return VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    }

    case PAL_BORDER_COLOR_FLOAT_OPAQUE_WHITE: {
        return VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
    }

    case PAL_BORDER_COLOR_INT_OPAQUE_WHITE: {
        return VK_BORDER_COLOR_INT_OPAQUE_WHITE;
    }
    }
    return VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createSamplerVk(
    PalDevice* device,
    const PalSamplerCreateInfo* info,
    PalSampler** sampler)
{
    VkResult result = VK_SUCCESS;
    SamplerVk* samplerVk = nullptr;
    DeviceVk* deviceVk = (DeviceVk*)device;

    if (info->enableAnisotropy && !(deviceVk->features & PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    samplerVk = palAllocate(g_Vk.allocator, sizeof(SamplerVk), 0);
    if (!samplerVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkSamplerCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    createInfo.anisotropyEnable = info->enableAnisotropy;
    createInfo.compareEnable = info->enableCompare;

    createInfo.mipLodBias = info->mipLodBias;
    createInfo.minLod = info->minLod;
    createInfo.maxLod = info->maxLod;
    createInfo.maxAnisotropy = info->maxAnisotropy;
    createInfo.compareOp = compareOpToVk(info->compareOp);

    createInfo.minFilter = filterToVk(info->minFilterMode);
    createInfo.magFilter = filterToVk(info->magFilterMode);
    createInfo.mipmapMode = mipmapModeToVk(info->mipmapMode);

    createInfo.addressModeU = addressModeToVk(info->addressModeU);
    createInfo.addressModeV = addressModeToVk(info->addressModeV);
    createInfo.addressModeW = addressModeToVk(info->addressModeW);
    createInfo.borderColor = borderColorToVk(info->borderColor);

    result = g_Vk.createSampler(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &samplerVk->handle);
    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, samplerVk);
        return makeResultVk(result);
    }

    samplerVk->device = deviceVk;
    *sampler = (PalSampler*)samplerVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySamplerVk(PalSampler* sampler)
{
    SamplerVk* samplerVk = (SamplerVk*)sampler;
    g_Vk.destroySampler(samplerVk->device->handle, samplerVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, samplerVk);
}

void PAL_CALL querySamplerAnisotropyCapabilitiesVk(
    PalDevice* device,
    PalSamplerAnisotropyCapabilities* caps)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPhysicalDeviceProperties props = {0};
    g_Vk.getPhysicalDeviceProperties(deviceVk->phyDevice, &props);
    caps->maxAnisotropy = (uint32_t)props.limits.maxSamplerAnisotropy;
}

#endif // PAL_HAS_VULKAN_BACKEND