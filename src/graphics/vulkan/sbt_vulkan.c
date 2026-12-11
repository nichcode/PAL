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

#include "pal2/graphics/sbt.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static void writeSbtRecordData(
    ShaderBindingTableVk* sbtVk,
    const PipelineVk* pipelineVk,
    const PalShaderBindingTableRecordInfo* record)
{
    const ShaderBindingTableInfo* sbtInfo = &pipelineVk->sbtInfo;
    uint32_t index = record->groupIndex;
    uint32_t offset = 0;
    uint32_t stride = 0;
    uint32_t startIndex = 0;

    if (index < sbtInfo->raygenCount) {
        offset = sbtVk->raygen.offset;
        stride = (uint32_t)sbtVk->raygen.region.stride;
        startIndex = sbtVk->raygen.startIndex;

    } else if (index < sbtInfo->raygenCount + sbtInfo->missCount) {
        offset = sbtVk->miss.offset;
        stride = (uint32_t)sbtVk->miss.region.stride;
        startIndex = sbtVk->miss.startIndex;

    } else if (index < sbtInfo->raygenCount + sbtInfo->missCount + sbtInfo->hitCount) {
        offset = sbtVk->hit.offset;
        stride = (uint32_t)sbtVk->hit.region.stride;
        startIndex = sbtVk->hit.startIndex;

    } else {
        offset = sbtVk->callable.offset;
        stride = (uint32_t)sbtVk->callable.region.stride;
        startIndex = sbtVk->callable.startIndex;
    }

    uint32_t localIndex = index - startIndex;
    uint8_t* dst = (uint8_t*)sbtVk->stagingPtr + offset + (localIndex * stride);
    if (record->localDataSize > 0 && record->localData) {
        memcpy(dst + sbtVk->handleSize, record->localData, record->localDataSize);
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createShaderBindingTableVk(
    PalDevice* device,
    const PalShaderBindingTableCreateInfo* info,
    PalShaderBindingTable** sbt)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceVk* deviceVk = (DeviceVk*)device;
    PipelineVk* pipelineVk = (PipelineVk*)info->rayTracingPipeline;
    ShaderBindingTableInfo* sbtInfo = &pipelineVk->sbtInfo;

    if (!(deviceVk->features & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    uint32_t totalGroups = sbtInfo->raygenCount + sbtInfo->hitCount + sbtInfo->missCount + sbtInfo->callableCount;
    if (totalGroups == 0 || info->recordCount != totalGroups) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    for (uint32_t i = 0; i < info->recordCount; i++) {
        const PalShaderBindingTableRecordInfo* record = &info->records[i];
        uint32_t index = record->groupIndex;

        if (index >= totalGroups) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_VULKAN, 0);
        }

        if (index < sbtInfo->raygenCount) {
            if (record->localDataSize > sbtInfo->raygenDataSize) {
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_VULKAN, 0);
            }
        } else if (index < sbtInfo->raygenCount + sbtInfo->missCount) {
            if (record->localDataSize > sbtInfo->missDataSize) {
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_VULKAN, 0);
            }
        } else if (index < sbtInfo->raygenCount + sbtInfo->missCount + sbtInfo->hitCount) {
            if (record->localDataSize > sbtInfo->hitDataSize) {
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_VULKAN, 0);
            }
        } else {
            if (record->localDataSize > sbtInfo->callableDataSize) {
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_VULKAN, 0);
            }
        }
    }

    ShaderBindingTableVk* sbtVk = palAllocate(g_Vk.allocator, sizeof(ShaderBindingTableVk), 0);
    if (!sbtVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    memset(sbtVk, 0, sizeof(ShaderBindingTableVk));
    sbtVk->device = deviceVk;
    sbtVk->pipeline = pipelineVk;

    uint8_t* handles = nullptr;

    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rayProps = {0};
    rayProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;

    VkPhysicalDeviceProperties2 props = {0};
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    props.pNext = &rayProps;
    g_Vk.getPhysicalDeviceProperties2(deviceVk->phyDevice, &props);

    uint32_t groupHandleSize = rayProps.shaderGroupHandleSize;
    uint32_t groupHandleAlignment = rayProps.shaderGroupHandleAlignment;
    uint32_t groupBaseAlignment = rayProps.shaderGroupBaseAlignment;

    uint32_t raygenStride = (uint32_t)alignUp(groupHandleSize + sbtInfo->raygenDataSize, groupBaseAlignment);
    uint32_t missStride = (uint32_t)alignUp(groupHandleSize + sbtInfo->missDataSize, groupHandleAlignment);
    uint32_t hitStride = (uint32_t)alignUp(groupHandleSize + sbtInfo->hitDataSize, groupHandleAlignment);
    uint32_t callableStride = (uint32_t)alignUp(groupHandleSize + sbtInfo->callableDataSize, groupHandleAlignment);

    uint32_t raygenRegionSize = raygenStride * sbtInfo->raygenCount;
    uint32_t missRegionSize = missStride * sbtInfo->missCount;
    uint32_t hitRegionSize = hitStride * sbtInfo->hitCount;
    uint32_t callableRegionSize = callableStride * sbtInfo->callableCount;

    uint32_t offset = 0;
    uint32_t raygenOffset = (uint32_t)alignUp(offset, groupBaseAlignment);
    offset = raygenOffset + raygenRegionSize;

    uint32_t missOffset = (uint32_t)alignUp(offset, groupBaseAlignment);
    offset = missOffset + missRegionSize;

    uint32_t hitOffset = (uint32_t)alignUp(offset, groupBaseAlignment);
    offset = hitOffset + hitRegionSize;
    
    uint32_t callableOffset = (uint32_t)alignUp(offset, groupBaseAlignment);
    offset = callableOffset + callableRegionSize;

    uint32_t bufferSize = (uint32_t)alignUp(offset, groupBaseAlignment);

    VkBufferCreateInfo bufCreateInfo = {0};
    bufCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufCreateInfo.size = bufferSize;
    bufCreateInfo.usage = VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR;
    bufCreateInfo.usage |= VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    bufCreateInfo.usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bufCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkResult result = g_Vk.createBuffer(deviceVk->handle, &bufCreateInfo, &g_Vk.allocatorVk, &sbtVk->buffer);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    bufCreateInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    sbtVk->stagingBufferSize = bufferSize;
    result = g_Vk.createBuffer(deviceVk->handle, &bufCreateInfo, &g_Vk.allocatorVk, &sbtVk->stagingBuffer);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    VkMemoryRequirements memReq = {0};
    g_Vk.getBufferMemoryRequirements(deviceVk->handle, sbtVk->buffer, &memReq);

    uint32_t mask = deviceVk->memoryClassMask[PAL_MEMORY_TYPE_GPU_ONLY] & memReq.memoryTypeBits;
    uint32_t memoryIndex = findBestMemoryIndexVk(deviceVk->phyDevice, mask);
    if (mask == 0 || memoryIndex >= 32 || !(mask & (1u << memoryIndex))) {
        palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    VkMemoryAllocateFlagsInfo allocateFlagsInfo = {0};
    allocateFlagsInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
    allocateFlagsInfo.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;

    VkMemoryAllocateInfo allocateInfo = {0};
    allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocateInfo.allocationSize = memReq.size;
    allocateInfo.memoryTypeIndex = memoryIndex;
    allocateInfo.pNext = &allocateFlagsInfo;

    result = g_Vk.allocateMemory(deviceVk->handle, &allocateInfo, &g_Vk.allocatorVk, &sbtVk->bufferMemory);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    g_Vk.getBufferMemoryRequirements(deviceVk->handle, sbtVk->stagingBuffer, &memReq);
    mask = deviceVk->memoryClassMask[PAL_MEMORY_TYPE_CPU_UPLOAD] & memReq.memoryTypeBits;

    memoryIndex = findBestMemoryIndexVk(deviceVk->phyDevice, mask);
    if (mask == 0 || memoryIndex >= 32 || !(mask & (1u << memoryIndex))) {
        palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    allocateInfo.allocationSize = memReq.size;
    allocateInfo.memoryTypeIndex = memoryIndex;
    allocateInfo.pNext = nullptr;

    result = g_Vk.allocateMemory(deviceVk->handle, &allocateInfo, &g_Vk.allocatorVk, &sbtVk->stagingBufferMemory);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    result = g_Vk.bindBufferMemory(deviceVk->handle, sbtVk->buffer, sbtVk->bufferMemory, 0);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    result = g_Vk.bindBufferMemory(deviceVk->handle, sbtVk->stagingBuffer, sbtVk->stagingBufferMemory, 0);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    uint32_t handlesSize = totalGroups * groupHandleSize;
    handles = palAllocate(g_Vk.allocator, handlesSize, 0);
    if (!handles) {
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    result = deviceVk->getRayTracingShaderGroupHandles(
        deviceVk->handle,
        pipelineVk->handle,
        0,
        totalGroups,
        handlesSize,
        handles);

    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    void* ptr = nullptr;
    result = g_Vk.mapMemory(deviceVk->handle, sbtVk->stagingBufferMemory, 0, VK_WHOLE_SIZE, 0, &ptr);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    memset(ptr, 0, bufferSize);
    sbtVk->stagingPtr = ptr;
    sbtVk->handleSize = groupHandleSize;

    VkBufferDeviceAddressInfo bufferAddressInfo = {0};
    bufferAddressInfo.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
    bufferAddressInfo.buffer = sbtVk->buffer;
    sbtVk->baseAddress = deviceVk->getBufferAddress(deviceVk->handle, &bufferAddressInfo);

    sbtVk->raygen.offset = raygenOffset;
    sbtVk->raygen.startIndex = 0;
    sbtVk->raygen.region.deviceAddress = raygenRegionSize ? (sbtVk->baseAddress + raygenOffset) : 0;
    sbtVk->raygen.region.size = raygenRegionSize;
    sbtVk->raygen.region.stride = raygenStride;

    sbtVk->miss.offset = missOffset;
    sbtVk->miss.startIndex = sbtInfo->raygenCount;
    sbtVk->miss.region.deviceAddress = missRegionSize ? (sbtVk->baseAddress + missOffset) : 0;
    sbtVk->miss.region.size = missRegionSize;
    sbtVk->miss.region.stride = missStride;

    sbtVk->hit.offset = hitOffset;
    sbtVk->hit.startIndex = sbtInfo->raygenCount + sbtInfo->missCount;
    sbtVk->hit.region.deviceAddress = hitRegionSize ? (sbtVk->baseAddress + hitOffset) : 0;
    sbtVk->hit.region.size = hitRegionSize;
    sbtVk->hit.region.stride = hitStride;

    sbtVk->callable.offset = callableOffset;
    sbtVk->callable.startIndex = sbtInfo->raygenCount + sbtInfo->missCount + sbtInfo->hitCount;
    sbtVk->callable.region.deviceAddress = callableRegionSize ? (sbtVk->baseAddress + callableOffset) : 0;
    sbtVk->callable.region.size = callableRegionSize;
    sbtVk->callable.region.stride = callableStride;

    const uint8_t* srcPtr = handles;
    for (uint32_t i = 0; i < sbtInfo->raygenCount; i++) {
        uint8_t* dstPtr = (uint8_t*)ptr + raygenOffset + (i * raygenStride);
        memcpy(dstPtr, srcPtr + (i * groupHandleSize), groupHandleSize);
    }
    srcPtr += groupHandleSize * sbtInfo->raygenCount;

    for (uint32_t i = 0; i < sbtInfo->missCount; i++) {
        uint8_t* dstPtr = (uint8_t*)ptr + missOffset + (i * missStride);
        memcpy(dstPtr, srcPtr + (i * groupHandleSize), groupHandleSize);
    }

    srcPtr += groupHandleSize * sbtInfo->missCount;
    for (uint32_t i = 0; i < sbtInfo->hitCount; i++) {
        uint8_t* dstPtr = (uint8_t*)ptr + hitOffset + (i * hitStride);
        memcpy(dstPtr, srcPtr + (i * groupHandleSize), groupHandleSize);
    }

    srcPtr += groupHandleSize * sbtInfo->hitCount;
    for (uint32_t i = 0; i < sbtInfo->callableCount; i++) {
        uint8_t* dstPtr = (uint8_t*)ptr + callableOffset + (i * callableStride);
        memcpy(dstPtr, srcPtr + (i * groupHandleSize), groupHandleSize);
    }

    for (uint32_t i = 0; i < info->recordCount; i++) {
        writeSbtRecordData(sbtVk, pipelineVk, &info->records[i]);
    }

    palFree(g_Vk.allocator, handles);
    sbtVk->isDirty = PAL_TRUE;
    *sbt = (PalShaderBindingTable*)sbtVk;
    return PAL_RESULT_SUCCESS;

cleanup:
    if (handles) {
        palFree(g_Vk.allocator, handles);
    }

    if (sbtVk->stagingBuffer) {
        g_Vk.destroyBuffer(deviceVk->handle, sbtVk->stagingBuffer, &g_Vk.allocatorVk);
    }

    if (sbtVk->buffer) {
        g_Vk.destroyBuffer(deviceVk->handle, sbtVk->buffer, &g_Vk.allocatorVk);
    }

    if (sbtVk->stagingBufferMemory) {
        g_Vk.freeMemory(deviceVk->handle, sbtVk->stagingBufferMemory, &g_Vk.allocatorVk);
    }

    if (sbtVk->bufferMemory) {
        g_Vk.freeMemory(deviceVk->handle, sbtVk->bufferMemory, &g_Vk.allocatorVk);
    }

    palFree(g_Vk.allocator, sbtVk);
   return palResult;
}

void PAL_CALL destroyShaderBindingTableVk(PalShaderBindingTable* sbt)
{
    ShaderBindingTableVk* sbtVk = (ShaderBindingTableVk*)sbt;
    DeviceVk* deviceVk = sbtVk->device;
    g_Vk.unmapMemory(deviceVk->handle, sbtVk->stagingBufferMemory);

    g_Vk.destroyBuffer(deviceVk->handle, sbtVk->buffer, &g_Vk.allocatorVk);
    g_Vk.destroyBuffer(deviceVk->handle, sbtVk->stagingBuffer, &g_Vk.allocatorVk);
    g_Vk.freeMemory(deviceVk->handle, sbtVk->bufferMemory, &g_Vk.allocatorVk);
    g_Vk.freeMemory(deviceVk->handle, sbtVk->stagingBufferMemory, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, sbtVk);
}

void PAL_CALL updateShaderBindingTableVk(
    PalShaderBindingTable* sbt,
    uint32_t count,
    const PalShaderBindingTableRecordInfo* infos)
{
    ShaderBindingTableVk* sbtVk = (ShaderBindingTableVk*)sbt;
    PipelineVk* pipelineVk = sbtVk->pipeline;
    for (uint32_t i = 0; i < count; i++) {
        writeSbtRecordData(sbtVk, pipelineVk, &infos[i]);
    }

    sbtVk->isDirty = PAL_TRUE;
}

#endif // PAL_HAS_VULKAN_BACKEND