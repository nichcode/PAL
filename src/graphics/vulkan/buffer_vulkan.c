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
#include "pal2/graphics/buffer.h"
#include "vulkan_helper.h"
#include <string.h>

#if PAL_HAS_VULKAN_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static VkBufferUsageFlags bufferUsageToVk(PalBufferUsages usages)
{
    VkBufferUsageFlags flags = 0;
    if (usages & PAL_BUFFER_USAGE_VERTEX) {
        flags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    }

    if (usages & PAL_BUFFER_USAGE_INDEX) {
        flags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    }

    if (usages & PAL_BUFFER_USAGE_UNIFORM) {
        flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    }

    if (usages & PAL_BUFFER_USAGE_STORAGE) {
        flags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    }

    if (usages & PAL_BUFFER_USAGE_TRANSFER_SRC) {
        flags |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    }

    if (usages & PAL_BUFFER_USAGE_TRANSFER_DST) {
        flags |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    }

    if (usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE) {
        flags |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR;
    }

    if (usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH) {
        flags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    }

    if (usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_READ_ONLY_INPUT) {
        flags |= VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
    }

    if (usages & PAL_BUFFER_USAGE_DEVICE_ADDRESS) {
        flags |= VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    }

    if (usages & PAL_BUFFER_USAGE_INDIRECT) {
        flags |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
    }

    return flags;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createBufferVk(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** buffer)
{
    VkResult result;
    DeviceVk* deviceVk = (DeviceVk*)device;

    BufferVk* bufferVk = palAllocate(g_Vk.allocator, sizeof(BufferVk), 0);
    if (!bufferVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    memset(bufferVk, 0, sizeof(BufferVk));

    MemoryVk* memoryVk = nullptr;
    if (info->memoryUsage != PAL_BUFFER_MEMORY_USAGE_MANUAL) {
        memoryVk = palAllocate(g_Vk.allocator, sizeof(MemoryVk), 0);
        if (!memoryVk) {
            palFree(g_Vk.allocator, bufferVk);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        }
        memset(memoryVk, 0, sizeof(MemoryVk));
    }

    VkBufferCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    createInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.size = info->size;
    createInfo.usage = bufferUsageToVk(info->usages);

    result = g_Vk.createBuffer(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &bufferVk->handle);
    if (result != VK_SUCCESS) {
        if (memoryVk) {
            palFree(g_Vk.allocator, memoryVk);
        }
        palFree(g_Vk.allocator, bufferVk);
        return makeResultVk(result);
    }

    bufferVk->isMemoryManaged = PAL_FALSE;
    if (info->memoryUsage != PAL_BUFFER_MEMORY_USAGE_MANUAL) {
        PalMemoryType memoryType = PAL_MEMORY_TYPE_GPU_ONLY;
        if (info->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD) {
            memoryType = PAL_MEMORY_TYPE_CPU_UPLOAD;
        } else if (info->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_READBACK) {
            memoryType = PAL_MEMORY_TYPE_CPU_READBACK;
        }

        VkMemoryRequirements memReq = {0};
        g_Vk.getBufferMemoryRequirements(deviceVk->handle, bufferVk->handle, &memReq);

        uint32_t memoryMask = deviceVk->memoryClassMask[memoryType] & memReq.memoryTypeBits;
        uint32_t memoryIndex = findBestMemoryIndexVk(deviceVk->phyDevice, memoryMask);
        if (memoryIndex == UINT32_MAX) {
            g_Vk.destroyBuffer(deviceVk->handle, bufferVk->handle, &g_Vk.allocatorVk);
            palFree(g_Vk.allocator, memoryVk);
            palFree(g_Vk.allocator, bufferVk);
            return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
        }

        VkMemoryAllocateInfo allocateInfo = {0};
        allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocateInfo.allocationSize = (VkDeviceSize)memReq.size;
        allocateInfo.memoryTypeIndex = memoryIndex;

        VkMemoryAllocateFlagsInfo allocateFlagsInfo = {0};
        if (info->usages & PAL_BUFFER_USAGE_DEVICE_ADDRESS) {
            allocateFlagsInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
            allocateFlagsInfo.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT_KHR;
            allocateInfo.pNext = &allocateFlagsInfo;
        }

        result = g_Vk.allocateMemory(deviceVk->handle, &allocateInfo, &g_Vk.allocatorVk, &memoryVk->handle);
        if (result != VK_SUCCESS) {
            g_Vk.destroyBuffer(deviceVk->handle, bufferVk->handle, &g_Vk.allocatorVk);
            palFree(g_Vk.allocator, memoryVk);
            palFree(g_Vk.allocator, bufferVk);
            return makeResultVk(result);
        }

        result = g_Vk.bindBufferMemory(deviceVk->handle, bufferVk->handle, memoryVk->handle, 0);
        if (result != VK_SUCCESS) {
            g_Vk.freeMemory(deviceVk->handle, memoryVk->handle, &g_Vk.allocatorVk);
            g_Vk.destroyBuffer(deviceVk->handle, bufferVk->handle, &g_Vk.allocatorVk);
            palFree(g_Vk.allocator, memoryVk);
            palFree(g_Vk.allocator, bufferVk);
            return makeResultVk(result);
        }

        memoryVk->type = memoryType;
        bufferVk->isMemoryManaged = PAL_TRUE;
    }

    bufferVk->memory = memoryVk;
    bufferVk->usages = info->usages;
    bufferVk->device = deviceVk;
    *buffer = (PalBuffer*)bufferVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyBufferVk(PalBuffer* buffer)
{
    BufferVk* bufferVk = (BufferVk*)buffer;
    g_Vk.destroyBuffer(bufferVk->device->handle, bufferVk->handle, &g_Vk.allocatorVk);

    if (bufferVk->isMemoryManaged) {
        g_Vk.freeMemory(bufferVk->device->handle, bufferVk->memory->handle, &g_Vk.allocatorVk);
        palFree(g_Vk.allocator, bufferVk->memory);
    }

    palFree(g_Vk.allocator, buffer);
}

void PAL_CALL getBufferMemoryRequirementsVk(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements)
{
    BufferVk* bufferVk = (BufferVk*)buffer;
    DeviceVk* device = bufferVk->device;
    VkMemoryRequirements memReq = {0};
    g_Vk.getBufferMemoryRequirements(device->handle, bufferVk->handle, &memReq);

    requirements->alignment = (uint64_t)memReq.alignment;
    requirements->size = (uint64_t)memReq.size;
    requirements->memoryMask = palPackUint32(memReq.memoryTypeBits, bufferVk->usages);
    requirements->supportedMemoryTypes = 0;

    if ((memReq.memoryTypeBits & device->memoryClassMask[PAL_MEMORY_TYPE_GPU_ONLY]) != 0) {
        requirements->supportedMemoryTypes |= (1u << PAL_MEMORY_TYPE_GPU_ONLY);
    }

    if ((memReq.memoryTypeBits & device->memoryClassMask[PAL_MEMORY_TYPE_CPU_UPLOAD]) != 0) {
        requirements->supportedMemoryTypes |= (1u << PAL_MEMORY_TYPE_CPU_UPLOAD);
    }

    if ((memReq.memoryTypeBits & device->memoryClassMask[PAL_MEMORY_TYPE_CPU_READBACK]) != 0) {
        requirements->supportedMemoryTypes |= (1u << PAL_MEMORY_TYPE_CPU_READBACK);
    }
}

PalResult PAL_CALL bindBufferMemoryVk(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset)
{
    VkResult result;
    MemoryVk* memoryVk = (MemoryVk*)memory;
    BufferVk* bufferVk = (BufferVk*)buffer;

    if (bufferVk->memory) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    result = g_Vk.bindBufferMemory(bufferVk->device->handle, bufferVk->handle, memoryVk->handle, offset);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    bufferVk->memoryOffset = offset;
    bufferVk->memory = memoryVk;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL mapBufferVk(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr)
{
    BufferVk* bufferVk = (BufferVk*)buffer;
    if (!bufferVk->memory || bufferVk->memory->type == PAL_MEMORY_TYPE_GPU_ONLY) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    DeviceVk* device = bufferVk->device;
    VkResult result = g_Vk.mapMemory(
        device->handle,
        bufferVk->memory->handle,
        bufferVk->memoryOffset + offset,
        size,
        0,
        ptr);

    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL unmapBufferVk(PalBuffer* buffer)
{
    BufferVk* bufferVk = (BufferVk*)buffer;
    if (!bufferVk->memory || bufferVk->memory->type == PAL_MEMORY_TYPE_GPU_ONLY) {
        return;
    }

    g_Vk.unmapMemory(bufferVk->device->handle, bufferVk->memory->handle);
}

PalDeviceAddress PAL_CALL getBufferDeviceAddressVk(PalBuffer* buffer)
{
    BufferVk* bufferVk = (BufferVk*)buffer;
    if (!(bufferVk->usages & PAL_BUFFER_USAGE_DEVICE_ADDRESS) || !bufferVk->device->getBufferAddress) {
        return 0;
    }

    VkBufferDeviceAddressInfoKHR bufferInfo = {0};
    bufferInfo.buffer = bufferVk->handle;
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO_KHR;
    return bufferVk->device->getBufferAddress(bufferVk->device->handle, &bufferInfo);
}

#endif // PAL_HAS_VULKAN_BACKEND