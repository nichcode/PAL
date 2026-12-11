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

#include "pal2/graphics/sync.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

PalResult PAL_CALL createFenceVk(
    PalDevice* device,
    PalBool signaled,
    PalFence** fence)
{
    VkResult result;
    FenceVk* fenceVk = nullptr;
    DeviceVk* deviceVk = (DeviceVk*)device;

    fenceVk = palAllocate(g_Vk.allocator, sizeof(FenceVk), 0);
    if (!fenceVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkFenceCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    if (signaled) {
        createInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    }

    result = g_Vk.createFence(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &fenceVk->handle);
    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, fenceVk);
        return makeResultVk(result);
    }

    fenceVk->device = deviceVk;
    *fence = (PalFence*)fenceVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyFenceVk(PalFence* fence)
{
    FenceVk* fenceVk = (FenceVk*)fence;
    g_Vk.destroyFence(fenceVk->device->handle, fenceVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, fenceVk);
}

PalResult PAL_CALL waitFenceVk(
    PalFence* fence,
    uint64_t timeout)
{
    FenceVk* fenceVk = (FenceVk*)fence;
    uint64_t timeInNano = toNanosecondsVk(timeout);

    VkResult result = g_Vk.waitFence(fenceVk->device->handle, 1, &fenceVk->handle, VK_TRUE, timeInNano);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL resetFenceVk(PalFence* fence)
{
    FenceVk* fenceVk = (FenceVk*)fence;
    if (!(fenceVk->device->features & PAL_ADAPTER_FEATURE_FENCE_RESET)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkResult result = g_Vk.resetFence(fenceVk->device->handle, 1, &fenceVk->handle);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalBool PAL_CALL isFenceSignaledVk(PalFence* fence)
{
    FenceVk* fenceVk = (FenceVk*)fence;
    VkResult result = g_Vk.isFenceSignaled(fenceVk->device->handle, fenceVk->handle);
    if (result == VK_SUCCESS) {
        return PAL_TRUE;

    } else {
        return PAL_FALSE;
    }
}

PalResult PAL_CALL createSemaphoreVk(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** semaphore)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    if (enableTimeline && !(deviceVk->features & PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    SemaphoreVk* semaphoreVk = palAllocate(g_Vk.allocator, sizeof(SemaphoreVk), 0);
    if (!semaphoreVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkSemaphoreTypeCreateInfo timelineCreateInfo = {0};
    timelineCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
    timelineCreateInfo.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;

    VkSemaphoreCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    semaphoreVk->isTimeline = PAL_FALSE;
    if (enableTimeline) {
        createInfo.pNext = &timelineCreateInfo;
        semaphoreVk->isTimeline = PAL_TRUE;
    }

    VkResult result = g_Vk.createSemaphore(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &semaphoreVk->handle);
    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, semaphoreVk);
        return makeResultVk(result);
    }

    semaphoreVk->device = deviceVk;
    *semaphore = (PalSemaphore*)semaphoreVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySemaphoreVk(PalSemaphore* semaphore)
{
    SemaphoreVk* semaphoreVk = (SemaphoreVk*)semaphore;
    g_Vk.destroySemaphore(semaphoreVk->device->handle, semaphoreVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, semaphoreVk);
}

PalResult PAL_CALL waitSemaphoreVk(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout)
{
    SemaphoreVk* semaphoreVk = (SemaphoreVk*)semaphore;
    if (!semaphoreVk->isTimeline) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    uint64_t timeInNano = toNanosecondsVk(timeout);

    VkSemaphoreWaitInfo waitInfo = {0};
    waitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
    waitInfo.semaphoreCount = 1;
    waitInfo.pSemaphores = &semaphoreVk->handle;
    waitInfo.pValues = &value;

    VkResult result = semaphoreVk->device->waitSemaphore(semaphoreVk->device->handle, &waitInfo, timeInNano);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL signalSemaphoreVk(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value)
{
    (void)queue;

    VkResult result;
    SemaphoreVk* semaphoreVk = (SemaphoreVk*)semaphore;
    if (!semaphoreVk->isTimeline) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkSemaphoreSignalInfo signalInfo = {0};
    signalInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO;
    signalInfo.semaphore = semaphoreVk->handle;
    signalInfo.value = value;

    result = semaphoreVk->device->signalSemaphore(semaphoreVk->device->handle, &signalInfo);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL getSemaphoreValueVk(
    PalSemaphore* semaphore,
    uint64_t* value)
{
    SemaphoreVk* semaphoreVk = (SemaphoreVk*)semaphore;
    if (!semaphoreVk->isTimeline) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkResult result = semaphoreVk->device->getSemaphoreValue(semaphoreVk->device->handle, semaphoreVk->handle, value);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_VULKAN_BACKEND