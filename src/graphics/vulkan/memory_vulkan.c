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
#include "pal2/graphics/memory.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

PalResult PAL_CALL allocateMemoryVk(
    PalDevice* device,
    PalMemoryType type,
    uint64_t memoryMask,
    uint64_t size,
    PalMemory** memory)
{
    DeviceVk* deviceVk = (DeviceVk*)device;

    uint32_t memoryTypeMask = 0;
    uint32_t usages = 0;
    palUnpackUint32(memoryMask, &memoryTypeMask, &usages);
    uint32_t memoryClassMask = deviceVk->memoryClassMask[type] & memoryTypeMask;

    uint32_t memoryIndex = findBestMemoryIndexVk(deviceVk->phyDevice, memoryClassMask);
    if (memoryClassMask == 0 || memoryIndex >= 32 || !(memoryClassMask & (1u << memoryIndex))) {
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    MemoryVk* memoryVk = palAllocate(g_Vk.allocator, sizeof(MemoryVk), 0);
    if (!memoryVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkMemoryAllocateInfo allocateInfo = {0};
    allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocateInfo.allocationSize = size;
    allocateInfo.memoryTypeIndex = memoryIndex;

    VkMemoryAllocateFlagsInfo allocateFlagsInfo = {0};
    if (usages & PAL_BUFFER_USAGE_DEVICE_ADDRESS) {
        allocateFlagsInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
        allocateFlagsInfo.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        allocateInfo.pNext = &allocateFlagsInfo;
    }

    VkResult result = g_Vk.allocateMemory(deviceVk->handle, &allocateInfo, &g_Vk.allocatorVk, &memoryVk->handle);
    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, memoryVk);
        return makeResultVk(result);
    }

    memoryVk->device = deviceVk;
    memoryVk->type = type;
    *memory = (PalMemory*)memoryVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL freeMemoryVk(PalMemory* memory)
{
    MemoryVk* memoryVk = (MemoryVk*)memory;
    g_Vk.freeMemory(memoryVk->device->handle, memoryVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, memoryVk);
}

#endif // PAL_HAS_VULKAN_BACKEND