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

#include "pal2/graphics/acceleration_structure.h"
#include "vulkan_helper.h"
#include <string.h>

#if PAL_HAS_VULKAN_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static VkGeometryInstanceFlagsKHR instanceFlagsToVk(PalAccelerationStructureInstanceFlags flags)
{
    VkGeometryInstanceFlagsKHR instanceFlags = 0;
    if (flags & PAL_ACCELERATION_STRUCTURE_INSTANCE_FLAG_FORCE_OPAQUE) {
        instanceFlags |= VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
    }

    if (flags & PAL_ACCELERATION_STRUCTURE_INSTANCE_FLAG_FORCE_NO_OPAQUE) {
        instanceFlags |= VK_GEOMETRY_INSTANCE_FORCE_NO_OPAQUE_BIT_KHR;
    }

    if (flags & PAL_ACCELERATION_STRUCTURE_INSTANCE_FLAG_TRIANGLE_FACING_CULL_DISABLE) {
        instanceFlags |= VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
    }

    if (flags & PAL_ACCELERATION_STRUCTURE_INSTANCE_FLAG_TRIANGLE_FRONT_COUNTERCLOCKWISE) {
        instanceFlags |= VK_GEOMETRY_INSTANCE_TRIANGLE_FRONT_COUNTERCLOCKWISE_BIT_KHR;
    }

    return instanceFlags;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createAccelerationStructureVk(
    PalDevice* device,
    const PalAccelerationStructureCreateInfo* info,
    PalAccelerationStructure** as)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    BufferVk* bufferVk = (BufferVk*)info->buffer;

    if (!(deviceVk->features & PAL_ADAPTER_FEATURE_RAY_TRACING) || !deviceVk->createAccelerationStructure) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!(bufferVk->usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE) || (info->offset % 256) != 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    AccelerationStructureVk* asVk = palAllocate(g_Vk.allocator, sizeof(AccelerationStructureVk), 0);
    if (!asVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    memset(asVk, 0, sizeof(AccelerationStructureVk));

    VkAccelerationStructureCreateInfoKHR createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
    createInfo.offset = (VkDeviceSize)info->offset;
    createInfo.size = (VkDeviceSize)info->size;
    createInfo.buffer = bufferVk->handle;
    createInfo.type = (info->type == PAL_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL)
                          ? VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR
                          : VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;

    VkResult result = deviceVk->createAccelerationStructure(
        deviceVk->handle,
        &createInfo,
        &g_Vk.allocatorVk,
        &asVk->handle);

    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, asVk);
        return makeResultVk(result);
    }

    VkAccelerationStructureDeviceAddressInfoKHR addressInfo = {0};
    addressInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
    addressInfo.accelerationStructure = asVk->handle;
    asVk->address = deviceVk->getAccelerationDeviceAddress(deviceVk->handle, &addressInfo);

    asVk->device = deviceVk;
    *as = (PalAccelerationStructure*)asVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyAccelerationStructureVk(PalAccelerationStructure* as)
{
    AccelerationStructureVk* asVk = (AccelerationStructureVk*)as;
    asVk->device->destroyAccelerationStructure(asVk->device->handle, asVk->handle, &g_Vk.allocatorVk);

    palFree(g_Vk.allocator, asVk);
}

void PAL_CALL getAccelerationStructureBuildSizeVk(
    PalDevice* device,
    const PalAccelerationStructureBuildInfo* info,
    PalAccelerationStructureBuildSize* size)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    uint32_t count = (info->type == PAL_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL) ? 1 : info->count;

    VkAccelerationStructureGeometryKHR stackGeometries[16];
    uint32_t stackPrimitives[16];

    VkAccelerationStructureGeometryKHR* geometries = stackGeometries;
    uint32_t* maxPrimitives = stackPrimitives;
    PalBool heapAllocated = PAL_FALSE;

    if (count > 16) {
        size_t geometriesSize = sizeof(VkAccelerationStructureGeometryKHR) * (size_t)count;
        size_t primitivesSize = sizeof(uint32_t) * (size_t)count;

        geometries = palAllocate(g_Vk.allocator, geometriesSize, 0);
        maxPrimitives = palAllocate(g_Vk.allocator, primitivesSize, 0);
        if (!geometries || !maxPrimitives) {
            if (geometries) {
                palFree(g_Vk.allocator, geometries);
            }
            if (maxPrimitives) {
                palFree(g_Vk.allocator, maxPrimitives);
            }
            return;
        }
        heapAllocated = PAL_TRUE;
    }

    memset(geometries, 0, sizeof(VkAccelerationStructureGeometryKHR) * (size_t)count);
    memset(maxPrimitives, 0, sizeof(uint32_t) * (size_t)count);

    VkAccelerationStructureBuildGeometryInfoKHR buildInfo = {0};
    fillBuildInfoVk(PAL_TRUE, info, geometries, &buildInfo, maxPrimitives);

    VkAccelerationStructureBuildSizesInfoKHR sizeInfo = {0};
    sizeInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
    deviceVk->getAccelerationBuildsize(
        deviceVk->handle,
        VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
        &buildInfo,
        maxPrimitives,
        &sizeInfo);

    size->accelerationStructureSize = sizeInfo.accelerationStructureSize;
    size->scratchBufferSize = sizeInfo.buildScratchSize;
    size->updateScratchBufferSize = sizeInfo.updateScratchSize;

    if (heapAllocated) {
        palFree(g_Vk.allocator, geometries);
        palFree(g_Vk.allocator, maxPrimitives);
    }
}

void PAL_CALL computeInstanceStagingSizeVk(
    PalDevice* device,
    uint32_t instanceCount,
    size_t* size)
{
    (void)device;

    *size = sizeof(VkAccelerationStructureInstanceKHR) * (size_t)instanceCount;
}

void PAL_CALL writeInstanceStagingVk(
    PalDevice* device,
    uint32_t instanceCount,
    const PalAccelerationStructureInstance* instances,
    void* ptr)
{
    (void)device;

    VkAccelerationStructureInstanceKHR* data = ptr;
    for (uint32_t i = 0; i < instanceCount; i++) {
        const PalAccelerationStructureInstance* src = &instances[i];
        VkAccelerationStructureInstanceKHR* dst = &data[i];
        AccelerationStructureVk* as = (AccelerationStructureVk*)src->blas;

        dst->mask = src->mask & 0xFF;
        dst->instanceCustomIndex = src->instanceId & 0xFFFFFF;
        dst->accelerationStructureReference = as ? as->address : 0;
        dst->instanceShaderBindingTableRecordOffset = src->hitGroupOffset & 0xFFFFFF;
        dst->flags = (uint8_t)instanceFlagsToVk(src->flags);
        memcpy(dst->transform.matrix, src->transform, sizeof(float) * 12);
    }
}

#endif // PAL_HAS_VULKAN_BACKEND