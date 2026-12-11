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
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

PalResult PAL_CALL createSwapchainVk(
    PalDevice* device,
    PalQueue* queue,
    PalSurface* surface,
    const PalSwapchainCreateInfo* info,
    PalSwapchain** swapchain)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceVk* deviceVk = (DeviceVk*)device;
    QueueVk* queueVk = (QueueVk*)queue;
    SurfaceVk* surfaceVk = (SurfaceVk*)surface;

    if (!(deviceVk->features & PAL_ADAPTER_FEATURE_SWAPCHAIN)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    if (queueVk->usage != VK_QUEUE_GRAPHICS_BIT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_HANDLE, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    SwapchainVk* swapchainVk = palAllocate(g_Vk.allocator, sizeof(SwapchainVk), 0);
    if (!swapchainVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    memset(swapchainVk, 0, sizeof(SwapchainVk));

    VkSwapchainCreateInfoKHR createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = surfaceVk->handle;
    createInfo.imageArrayLayers = info->imageArrayLayerCount;
    createInfo.imageExtent.width = info->width;
    createInfo.imageExtent.height = info->height;
    createInfo.minImageCount = info->imageCount;
    createInfo.clipped = info->clipped ? VK_TRUE : VK_FALSE;
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    createInfo.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;

    createInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    if (info->presentMode == PAL_PRESENT_MODE_IMMEDIATE) {
        createInfo.presentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
    } else if (info->presentMode == PAL_PRESENT_MODE_MAILBOX) {
        createInfo.presentMode = VK_PRESENT_MODE_MAILBOX_KHR;
    }

    VkSurfaceCapabilitiesKHR surfaceCaps = {0};
    g_Vk.getSurfaceCapabilities(deviceVk->phyDevice, surfaceVk->handle, &surfaceCaps);

    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (info->compositeAlpha == PAL_COMPOSITE_ALPHA_POST_MULTIPLIED) {
        createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR;

    } else if (info->compositeAlpha == PAL_COMPOSITE_ALPHA_PRE_MULTIPLIED) {
        createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR;

    } else if (!(surfaceCaps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) &&
               (surfaceCaps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR)) {
        createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    }

    createInfo.imageFormat = VK_FORMAT_B8G8R8A8_UNORM;
    createInfo.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    PalFormat imageFormat = PAL_FORMAT_B8G8R8A8_UNORM;

    if (info->format == PAL_SURFACE_FORMAT_BGRA8_SRGB_NONLINEAR) {
        createInfo.imageFormat = VK_FORMAT_B8G8R8A8_SRGB;
        createInfo.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
        imageFormat = PAL_FORMAT_B8G8R8A8_SRGB;

    } else if (info->format == PAL_SURFACE_FORMAT_RGBA8_UNORM_SRGB_NONLINEAR) {
        createInfo.imageFormat = VK_FORMAT_R8G8B8A8_UNORM;
        createInfo.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
        imageFormat = PAL_FORMAT_R8G8B8A8_UNORM;

    } else if (info->format == PAL_SURFACE_FORMAT_RGBA16_FLOAT_HDR10) {
        createInfo.imageFormat = VK_FORMAT_R16G16B16A16_SFLOAT;
        createInfo.imageColorSpace = VK_COLOR_SPACE_HDR10_ST2084_EXT;
        imageFormat = PAL_FORMAT_R16G16B16A16_SFLOAT;
    }

    VkResult result = deviceVk->createSwapchain(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &swapchainVk->handle);
    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, swapchainVk);
        return makeResultVk(result);
    }

    uint32_t count = 0;
    deviceVk->getSwapchainImages(deviceVk->handle, swapchainVk->handle, &count, nullptr);

    VkImage* images = nullptr;
    swapchainVk->images = palAllocate(g_Vk.allocator, sizeof(ImageVk) * (size_t)count, 0);
    if (!swapchainVk->images) {
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }
    memset(swapchainVk->images, 0, sizeof(ImageVk) * (size_t)count);

    images = palAllocate(g_Vk.allocator, sizeof(VkImage) * (size_t)count, 0);
    if (!images) {
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    deviceVk->getSwapchainImages(deviceVk->handle, swapchainVk->handle, &count, images);
    for (uint32_t i = 0; i < count; i++) {
        ImageVk* image = &swapchainVk->images[i];
        image->device = deviceVk;
        image->handle = images[i];

        image->info.belongsToSwapchain = PAL_TRUE;
        image->info.arrayLayerCount = createInfo.imageArrayLayers;
        image->info.depth = 1;
        image->info.format = imageFormat;
        image->info.usages = PAL_IMAGE_USAGE_COLOR_ATTACHEMENT;
        image->info.height = createInfo.imageExtent.height;
        image->info.width = createInfo.imageExtent.width;
        image->info.mipLevelCount = 1;
        image->info.sampleCount = PAL_SAMPLE_COUNT_1;
        image->info.type = PAL_IMAGE_TYPE_2D;
    }
    palFree(g_Vk.allocator, images);

    swapchainVk->createInfo = createInfo;
    swapchainVk->imageFormat = imageFormat;
    swapchainVk->device = deviceVk;
    swapchainVk->queue = queueVk;

    swapchainVk->imageCount = count;
    *swapchain = (PalSwapchain*)swapchainVk;
    return PAL_RESULT_SUCCESS;

cleanup:
    if (images) {
        palFree(g_Vk.allocator, images);
    }

    if (swapchainVk->images) {
        palFree(g_Vk.allocator, swapchainVk->images);
    }

    deviceVk->destroySwapchain(deviceVk->handle, swapchainVk->handle, &g_Vk.allocatorVk);

    palFree(g_Vk.allocator, swapchainVk);
    return palResult;
}

void PAL_CALL destroySwapchainVk(PalSwapchain* swapchain)
{
    SwapchainVk* swapchainVk = (SwapchainVk*)swapchain;
    swapchainVk->device->destroySwapchain(swapchainVk->device->handle, swapchainVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, swapchainVk->images);
    palFree(g_Vk.allocator, swapchainVk);
}

PalImage* PAL_CALL getSwapchainImageVk(
    PalSwapchain* swapchain,
    uint32_t index)
{
    SwapchainVk* swapchainVk = (SwapchainVk*)swapchain;
    if (index >= swapchainVk->imageCount) {
        return nullptr;
    }

    return (PalImage*)&swapchainVk->images[index];
}

PalResult PAL_CALL getNextSwapchainImageVk(
    PalSwapchain* swapchain,
    const PalSwapchainNextImageInfo* info,
    uint32_t* outIndex)
{
    uint32_t index = 0;
    VkFence fenceHandle = nullptr;
    VkSemaphore semaphoreHandle = nullptr;
    SwapchainVk* swapchainVk = (SwapchainVk*)swapchain;

    if (info->fence) {
        FenceVk* fenceVk = (FenceVk*)info->fence;
        fenceHandle = fenceVk->handle;
    }

    if (info->signalSemaphore) {
        SemaphoreVk* semaphoreVk = (SemaphoreVk*)info->signalSemaphore;
        semaphoreHandle = semaphoreVk->handle;
    }

    uint64_t timeInNano = toNanosecondsVk(info->timeout);
    VkResult result = swapchainVk->device->acquireNextImage(
        swapchainVk->device->handle,
        swapchainVk->handle,
        timeInNano,
        semaphoreHandle,
        fenceHandle,
        &index);

    if (result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR) {
        *outIndex = index;
    }

    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL presentSwapchainVk(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore)
{
    SwapchainVk* swapchainVk = (SwapchainVk*)swapchain;
    uint32_t semaphoreCount = 0;
    VkSemaphore semaphoreHandle = nullptr;
    if (waitSemaphore) {
        SemaphoreVk* semaphoreVk = (SemaphoreVk*)waitSemaphore;
        semaphoreHandle = semaphoreVk->handle;
        semaphoreCount = 1;
    }

    VkPresentInfoKHR presentInfo = {0};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &swapchainVk->handle;
    presentInfo.pImageIndices = &imageIndex;
    presentInfo.pWaitSemaphores = waitSemaphore ? &semaphoreHandle : nullptr;
    presentInfo.waitSemaphoreCount = semaphoreCount;

    VkResult result = swapchainVk->device->queuePresent(swapchainVk->queue->phyQueue->handle, &presentInfo);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL resizeSwapchainVk(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight)
{
    SwapchainVk* swapchainVk = (SwapchainVk*)swapchain;
    VkSwapchainKHR oldSwapchain = swapchainVk->handle;
    DeviceVk* device = swapchainVk->device;

    VkSwapchainCreateInfoKHR createInfo = swapchainVk->createInfo;
    createInfo.oldSwapchain = oldSwapchain;
    createInfo.imageExtent.width = newWidth;
    createInfo.imageExtent.height = newHeight;

    VkSwapchainKHR newSwapchain = nullptr;
    VkResult result = device->createSwapchain(device->handle, &createInfo, &g_Vk.allocatorVk, &newSwapchain);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    uint32_t count = 0;
    device->getSwapchainImages(device->handle, newSwapchain, &count, nullptr);

    VkImage* images = palAllocate(g_Vk.allocator, sizeof(VkImage) * (size_t)count, 0);
    if (!images) {
        device->destroySwapchain(device->handle, newSwapchain, &g_Vk.allocatorVk);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    ImageVk* newImageWrappers = swapchainVk->images;
    if (count != swapchainVk->imageCount) {
        newImageWrappers = palAllocate(g_Vk.allocator, sizeof(ImageVk) * (size_t)count, 0);
        if (!newImageWrappers) {
            palFree(g_Vk.allocator, images);
            device->destroySwapchain(device->handle, newSwapchain, &g_Vk.allocatorVk);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        }
        memset(newImageWrappers, 0, sizeof(ImageVk) * (size_t)count);
    }

    device->destroySwapchain(device->handle, oldSwapchain, &g_Vk.allocatorVk);
    device->getSwapchainImages(device->handle, newSwapchain, &count, images);

    if (newImageWrappers != swapchainVk->images) {
        palFree(g_Vk.allocator, swapchainVk->images);
        swapchainVk->images = newImageWrappers;
        swapchainVk->imageCount = count;
    }

    for (uint32_t i = 0; i < count; i++) {
        ImageVk* image = &swapchainVk->images[i];
        image->device = device;
        image->handle = images[i];
        image->info.belongsToSwapchain = PAL_TRUE;
        image->info.arrayLayerCount = createInfo.imageArrayLayers;
        image->info.depth = 1;
        image->info.format = swapchainVk->imageFormat;
        image->info.usages = PAL_IMAGE_USAGE_COLOR_ATTACHEMENT;
        image->info.height = newHeight;
        image->info.width = newWidth;
        image->info.mipLevelCount = 1;
        image->info.sampleCount = PAL_SAMPLE_COUNT_1;
        image->info.type = PAL_IMAGE_TYPE_2D;
    }

    swapchainVk->handle = newSwapchain;
    swapchainVk->createInfo = createInfo;
    palFree(g_Vk.allocator, images);
    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_VULKAN_BACKEND