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

#include "pal2/graphics/cmdbuffer.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

PalResult PAL_CALL createCommandPoolVk(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** outPool)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    QueueVk* queueVk = (QueueVk*)queue;
    if (queueVk->device != deviceVk) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PhysicalQueue* phyQueue = queueVk->phyQueue;
    CommandPoolVk* poolVk = palAllocate(g_Vk.allocator, sizeof(CommandPoolVk), 0);
    if (!poolVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    memset(poolVk, 0, sizeof(CommandPoolVk));

    VkCommandPoolCreateInfo cInfo = {0};
    cInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cInfo.queueFamilyIndex = phyQueue->familyIndex;
    cInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

    VkResult result = g_Vk.createCommandPool(deviceVk->handle, &cInfo, &g_Vk.allocatorVk, &poolVk->handle);
    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, poolVk);
        return makeResultVk(result);
    }

    poolVk->device = deviceVk;
    poolVk->queue = queueVk;
    *outPool = (PalCommandPool*)poolVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyCommandPoolVk(PalCommandPool* pool)
{
    CommandPoolVk* cmdPoolVk = (CommandPoolVk*)pool;
    g_Vk.destroyCommandPool(cmdPoolVk->device->handle, cmdPoolVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, cmdPoolVk);
}

PalResult PAL_CALL allocateCommandBufferVk(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** cmdBuffer)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    CommandPoolVk* cmdPoolVk = (CommandPoolVk*)pool;
    if (cmdPoolVk->device != deviceVk) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    CommandBufferVk* cmdBufferVk = palAllocate(g_Vk.allocator, sizeof(CommandBufferVk), 0);
    if (!cmdBufferVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    memset(cmdBufferVk, 0, sizeof(CommandBufferVk));

    if (!palLinearAlloc(&cmdBufferVk->allocator, 4096, 0)) {
        palFree(g_Vk.allocator, cmdBufferVk);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    palLinearReset(&cmdBufferVk->allocator);

    VkCommandBufferAllocateInfo allocateInfo = {0};
    allocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocateInfo.commandBufferCount = 1;
    allocateInfo.commandPool = cmdPoolVk->handle;
    allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

    cmdBufferVk->primary = PAL_TRUE;
    if (type == PAL_COMMAND_BUFFER_TYPE_SECONDARY) {
        allocateInfo.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY;
        cmdBufferVk->primary = PAL_FALSE;
    }

    VkResult result = g_Vk.allocateCommandBuffer(deviceVk->handle, &allocateInfo, &cmdBufferVk->handle);
    if (result != VK_SUCCESS) {
        palLinearDestroy(&cmdBufferVk->allocator);
        palFree(g_Vk.allocator, cmdBufferVk);
        return makeResultVk(result);
    }

    if (deviceVk->features & PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING) {
        VkBufferCreateInfo bufCreateInfo = {0};
        bufCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufCreateInfo.size = sizeof(VkTraceRaysIndirectCommandKHR);
        bufCreateInfo.usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                              VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        bufCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        result = g_Vk.createBuffer(deviceVk->handle, &bufCreateInfo, &g_Vk.allocatorVk, &cmdBufferVk->buffer);
        if (result != VK_SUCCESS) {
            g_Vk.freeCommandBuffer(deviceVk->handle, cmdPoolVk->handle, 1, &cmdBufferVk->handle);
            palLinearDestroy(&cmdBufferVk->allocator);
            palFree(g_Vk.allocator, cmdBufferVk);
            return makeResultVk(result);
        }

        VkMemoryRequirements memReq = {0};
        g_Vk.getBufferMemoryRequirements(deviceVk->handle, cmdBufferVk->buffer, &memReq);

        uint32_t mask = deviceVk->memoryClassMask[PAL_MEMORY_TYPE_GPU_ONLY] & memReq.memoryTypeBits;
        uint32_t memoryIndex = findBestMemoryIndexVk(deviceVk->phyDevice, mask);
        if (memoryIndex == UINT32_MAX) {
            g_Vk.destroyBuffer(deviceVk->handle, cmdBufferVk->buffer, &g_Vk.allocatorVk);
            g_Vk.freeCommandBuffer(deviceVk->handle, cmdPoolVk->handle, 1, &cmdBufferVk->handle);
            palLinearDestroy(&cmdBufferVk->allocator);
            palFree(g_Vk.allocator, cmdBufferVk);
            return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
        }

        VkMemoryAllocateFlagsInfo allocateFlagsInfo = {0};
        allocateFlagsInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
        allocateFlagsInfo.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT_KHR;

        VkMemoryAllocateInfo bufferAllocateInfo = {0};
        bufferAllocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        bufferAllocateInfo.pNext = &allocateFlagsInfo;
        bufferAllocateInfo.allocationSize = memReq.size;
        bufferAllocateInfo.memoryTypeIndex = memoryIndex;

        result = g_Vk.allocateMemory(
            deviceVk->handle,
            &bufferAllocateInfo,
            &g_Vk.allocatorVk,
            &cmdBufferVk->bufferMemory);

        if (result != VK_SUCCESS) {
            g_Vk.destroyBuffer(deviceVk->handle, cmdBufferVk->buffer, &g_Vk.allocatorVk);
            g_Vk.freeCommandBuffer(deviceVk->handle, cmdPoolVk->handle, 1, &cmdBufferVk->handle);
            palLinearDestroy(&cmdBufferVk->allocator);
            palFree(g_Vk.allocator, cmdBufferVk);
            return makeResultVk(result);
        }

        g_Vk.bindBufferMemory(deviceVk->handle, cmdBufferVk->buffer, cmdBufferVk->bufferMemory, 0);
    }

    cmdBufferVk->device = deviceVk;
    cmdBufferVk->pool = cmdPoolVk;
    *cmdBuffer = (PalCommandBuffer*)cmdBufferVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL freeCommandBufferVk(PalCommandBuffer* cmdBuffer)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    g_Vk.freeCommandBuffer(cmdBufferVk->device->handle, cmdBufferVk->pool->handle, 1, &cmdBufferVk->handle);

    if (cmdBufferVk->buffer != VK_NULL_HANDLE) {
        g_Vk.destroyBuffer(cmdBufferVk->device->handle, cmdBufferVk->buffer, &g_Vk.allocatorVk);
    }

    if (cmdBufferVk->bufferMemory != VK_NULL_HANDLE) {
        g_Vk.freeMemory(cmdBufferVk->device->handle, cmdBufferVk->bufferMemory, &g_Vk.allocatorVk);
    }

    palLinearDestroy(&cmdBufferVk->allocator);
    palFree(g_Vk.allocator, cmdBufferVk);
}

PalResult PAL_CALL resetCommandBufferVk(PalCommandBuffer* cmdBuffer)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    VkResult result = g_Vk.resetCommandBuffer(cmdBufferVk->handle, 0);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL submitCommandBufferVk(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info)
{
    VkResult result;
    uint32_t waitSemaphoreCount = 0;
    uint32_t signalSemaphoreCount = 0;
    VkFence fenceHandle = nullptr;
    VkSemaphore waitSemaphoreHandle = nullptr;

    VkSemaphore signalSemaphoreHandle = nullptr;
    QueueVk* queueVk = (QueueVk*)queue;
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)info->cmdBuffer;
    PhysicalQueue* phyQueue = queueVk->phyQueue;

    if (info->waitSemaphore) {
        SemaphoreVk* tmp = (SemaphoreVk*)info->waitSemaphore;
        waitSemaphoreHandle = tmp->handle;
        waitSemaphoreCount = 1;
    }

    if (info->signalSemaphore) {
        SemaphoreVk* tmp = (SemaphoreVk*)info->signalSemaphore;
        signalSemaphoreHandle = tmp->handle;
        signalSemaphoreCount = 1;
    }

    if (info->fence) {
        FenceVk* tmp = (FenceVk*)info->fence;
        fenceHandle = tmp->handle;
    }

    VkCommandBufferSubmitInfoKHR cmdBufferSubmitInfo = {0};
    cmdBufferSubmitInfo.commandBuffer = cmdBufferVk->handle;
    cmdBufferSubmitInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO_KHR;

    VkSemaphoreSubmitInfoKHR waitSubmitInfo = {0};
    waitSubmitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO_KHR;
    waitSubmitInfo.semaphore = waitSemaphoreHandle;
    waitSubmitInfo.stageMask = pipelineStagesToVk(info->waitStages);
    waitSubmitInfo.value = info->waitValue;

    VkSemaphoreSubmitInfoKHR signalSubmitInfo = {0};
    signalSubmitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO_KHR;
    signalSubmitInfo.semaphore = signalSemaphoreHandle;
    signalSubmitInfo.stageMask = pipelineStagesToVk(info->signalStages);
    signalSubmitInfo.value = info->signalValue;

    VkSubmitInfo2KHR submitInfo = {0};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2_KHR;
    submitInfo.commandBufferInfoCount = 1;
    submitInfo.pCommandBufferInfos = &cmdBufferSubmitInfo;
    submitInfo.pSignalSemaphoreInfos = &signalSubmitInfo;
    submitInfo.pWaitSemaphoreInfos = &waitSubmitInfo;
    submitInfo.waitSemaphoreInfoCount = waitSemaphoreCount;
    submitInfo.signalSemaphoreInfoCount = signalSemaphoreCount;

    result = cmdBufferVk->device->queueSubmit(phyQueue->handle, 1, &submitInfo, fenceHandle);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_VULKAN_BACKEND