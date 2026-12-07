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

#include "vulkan_helper.h"

Vulkan g_Vk = {0};

PalResult makeResultVk(VkResult result)
{
    PalResultCode code = PAL_RESULT_CODE_PLATFORM_FAILURE;
    switch (result) {
    case VK_ERROR_FEATURE_NOT_PRESENT:
    case VK_ERROR_EXTENSION_NOT_PRESENT: {
        code = PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED;
        break;
    }

    case VK_ERROR_OUT_OF_HOST_MEMORY:
    case VK_ERROR_TOO_MANY_OBJECTS:
    case VK_ERROR_OUT_OF_DEVICE_MEMORY: {
        code = PAL_RESULT_CODE_OUT_OF_MEMORY;
        break;
    }

    case VK_ERROR_NATIVE_WINDOW_IN_USE_KHR: {
        code = PAL_RESULT_CODE_INVALID_HANDLE;
        break;
    }

    case VK_TIMEOUT: {
        code = PAL_RESULT_CODE_TIMEOUT;
        break;
    }

    case VK_ERROR_MEMORY_MAP_FAILED: {
        code = PAL_RESULT_CODE_INVALID_OPERATION;
        break;
    }

    case VK_ERROR_DEVICE_LOST: {
        code = PAL_RESULT_CODE_DEVICE_LOST;
        break;
    }

    case VK_ERROR_OUT_OF_DATE_KHR: {
        code = PAL_RESULT_CODE_OUT_OF_DATE;
        break;
    }
    }

    return palMakeResult(code, PAL_RESULT_SOURCE_VULKAN, (uint32_t)result);
}

VkFormat formatToVk(PalFormat format)
{
    switch (format) {
    case PAL_FORMAT_R8_UNORM:
        return VK_FORMAT_R8_UNORM;

    case PAL_FORMAT_R8_SNORM:
        return VK_FORMAT_R8_SNORM;

    case PAL_FORMAT_R8_UINT:
        return VK_FORMAT_R8_UINT;

    case PAL_FORMAT_R8_SINT:
        return VK_FORMAT_R8_SINT;

    case PAL_FORMAT_R8_SRGB:
        return VK_FORMAT_R8_SRGB;

    case PAL_FORMAT_R16_UNORM:
        return VK_FORMAT_R16_UNORM;

    case PAL_FORMAT_R16_SNORM:
        return VK_FORMAT_R16_SNORM;

    case PAL_FORMAT_R16_UINT:
        return VK_FORMAT_R16_UINT;

    case PAL_FORMAT_R16_SINT:
        return VK_FORMAT_R16_SINT;

    case PAL_FORMAT_R16_SFLOAT:
        return VK_FORMAT_R16_SFLOAT;

    case PAL_FORMAT_R32_UINT:
        return VK_FORMAT_R32_UINT;

    case PAL_FORMAT_R32_SINT:
        return VK_FORMAT_R32_SINT;

    case PAL_FORMAT_R32_SFLOAT:
        return VK_FORMAT_R32_SFLOAT;

    case PAL_FORMAT_R64_UINT:
        return VK_FORMAT_R64_UINT;

    case PAL_FORMAT_R64_SINT:
        return VK_FORMAT_R64_SINT;

    case PAL_FORMAT_R64_SFLOAT:
        return VK_FORMAT_R64_SFLOAT;

    case PAL_FORMAT_R8G8_UNORM:
        return VK_FORMAT_R8G8_UNORM;

    case PAL_FORMAT_R8G8_SNORM:
        return VK_FORMAT_R8G8_SNORM;

    case PAL_FORMAT_R8G8_UINT:
        return VK_FORMAT_R8G8_UINT;

    case PAL_FORMAT_R8G8_SINT:
        return VK_FORMAT_R8G8_SINT;

    case PAL_FORMAT_R8G8_SRGB:
        return VK_FORMAT_R8G8_SRGB;

    case PAL_FORMAT_R16G16_UNORM:
        return VK_FORMAT_R16G16_UNORM;

    case PAL_FORMAT_R16G16_SNORM:
        return VK_FORMAT_R16G16_SNORM;

    case PAL_FORMAT_R16G16_UINT:
        return VK_FORMAT_R16G16_UINT;

    case PAL_FORMAT_R16G16_SINT:
        return VK_FORMAT_R16G16_SINT;

    case PAL_FORMAT_R16G16_SFLOAT:
        return VK_FORMAT_R16G16_SFLOAT;

    case PAL_FORMAT_R32G32_UINT:
        return VK_FORMAT_R32G32_UINT;

    case PAL_FORMAT_R32G32_SINT:
        return VK_FORMAT_R32G32_SINT;

    case PAL_FORMAT_R32G32_SFLOAT:
        return VK_FORMAT_R32G32_SFLOAT;

    case PAL_FORMAT_R64G64_UINT:
        return VK_FORMAT_R64G64_UINT;

    case PAL_FORMAT_R64G64_SINT:
        return VK_FORMAT_R64G64_SINT;

    case PAL_FORMAT_R64G64_SFLOAT:
        return VK_FORMAT_R64G64_SFLOAT;

    case PAL_FORMAT_R8G8B8_UNORM:
        return VK_FORMAT_R8G8B8_UNORM;

    case PAL_FORMAT_R8G8B8_SNORM:
        return VK_FORMAT_R8G8B8_SNORM;

    case PAL_FORMAT_R8G8B8_UINT:
        return VK_FORMAT_R8G8B8_UINT;

    case PAL_FORMAT_R8G8B8_SINT:
        return VK_FORMAT_R8G8B8_SINT;

    case PAL_FORMAT_R8G8B8_SRGB:
        return VK_FORMAT_R8G8B8_SRGB;

    case PAL_FORMAT_R16G16B16_UNORM:
        return VK_FORMAT_R16G16B16_UNORM;

    case PAL_FORMAT_R16G16B16_SNORM:
        return VK_FORMAT_R16G16B16_SNORM;

    case PAL_FORMAT_R16G16B16_UINT:
        return VK_FORMAT_R16G16B16_UINT;

    case PAL_FORMAT_R16G16B16_SINT:
        return VK_FORMAT_R16G16B16_SINT;

    case PAL_FORMAT_R16G16B16_SFLOAT:
        return VK_FORMAT_R16G16B16_SFLOAT;

    case PAL_FORMAT_R32G32B32_UINT:
        return VK_FORMAT_R32G32B32_UINT;

    case PAL_FORMAT_R32G32B32_SINT:
        return VK_FORMAT_R32G32B32_SINT;

    case PAL_FORMAT_R32G32B32_SFLOAT:
        return VK_FORMAT_R32G32B32_SFLOAT;

    case PAL_FORMAT_R64G64B64_UINT:
        return VK_FORMAT_R64G64B64_UINT;

    case PAL_FORMAT_R64G64B64_SINT:
        return VK_FORMAT_R64G64B64_SINT;

    case PAL_FORMAT_R64G64B64_SFLOAT:
        return VK_FORMAT_R64G64B64_SFLOAT;

    case PAL_FORMAT_B8G8R8_UNORM:
        return VK_FORMAT_B8G8R8_UNORM;

    case PAL_FORMAT_B8G8R8_SNORM:
        return VK_FORMAT_B8G8R8_SNORM;

    case PAL_FORMAT_B8G8R8_UINT:
        return VK_FORMAT_B8G8R8_UINT;

    case PAL_FORMAT_B8G8R8_SINT:
        return VK_FORMAT_B8G8R8_SINT;

    case PAL_FORMAT_B8G8R8_SRGB:
        return VK_FORMAT_B8G8R8_SRGB;

    case PAL_FORMAT_R8G8B8A8_UNORM:
        return VK_FORMAT_R8G8B8A8_UNORM;

    case PAL_FORMAT_R8G8B8A8_SNORM:
        return VK_FORMAT_R8G8B8A8_SNORM;

    case PAL_FORMAT_R8G8B8A8_UINT:
        return VK_FORMAT_R8G8B8A8_UINT;

    case PAL_FORMAT_R8G8B8A8_SINT:
        return VK_FORMAT_R8G8B8A8_SINT;

    case PAL_FORMAT_R8G8B8A8_SRGB:
        return VK_FORMAT_R8G8B8A8_SRGB;

    case PAL_FORMAT_R16G16B16A16_UNORM:
        return VK_FORMAT_R16G16B16A16_UNORM;

    case PAL_FORMAT_R16G16B16A16_SNORM:
        return VK_FORMAT_R16G16B16A16_SNORM;

    case PAL_FORMAT_R16G16B16A16_UINT:
        return VK_FORMAT_R16G16B16A16_UINT;

    case PAL_FORMAT_R16G16B16A16_SINT:
        return VK_FORMAT_R16G16B16A16_SINT;

    case PAL_FORMAT_R16G16B16A16_SFLOAT:
        return VK_FORMAT_R16G16B16A16_SFLOAT;

    case PAL_FORMAT_R32G32B32A32_UINT:
        return VK_FORMAT_R32G32B32A32_UINT;

    case PAL_FORMAT_R32G32B32A32_SINT:
        return VK_FORMAT_R32G32B32A32_SINT;

    case PAL_FORMAT_R32G32B32A32_SFLOAT:
        return VK_FORMAT_R32G32B32A32_SFLOAT;

    case PAL_FORMAT_R64G64B64A64_UINT:
        return VK_FORMAT_R64G64B64A64_UINT;

    case PAL_FORMAT_R64G64B64A64_SINT:
        return VK_FORMAT_R64G64B64A64_SINT;

    case PAL_FORMAT_R64G64B64A64_SFLOAT:
        return VK_FORMAT_R64G64B64A64_SFLOAT;

    case PAL_FORMAT_B8G8R8A8_UNORM:
        return VK_FORMAT_B8G8R8A8_UNORM;

    case PAL_FORMAT_B8G8R8A8_SNORM:
        return VK_FORMAT_B8G8R8A8_SNORM;

    case PAL_FORMAT_B8G8R8A8_UINT:
        return VK_FORMAT_B8G8R8A8_UINT;

    case PAL_FORMAT_B8G8R8A8_SINT:
        return VK_FORMAT_B8G8R8A8_SINT;

    case PAL_FORMAT_B8G8R8A8_SRGB:
        return VK_FORMAT_B8G8R8A8_SRGB;

    case PAL_FORMAT_S8_UINT:
        return VK_FORMAT_S8_UINT;

    case PAL_FORMAT_D16_UNORM:
        return VK_FORMAT_D16_UNORM;

    case PAL_FORMAT_D32_SFLOAT:
        return VK_FORMAT_D32_SFLOAT;

    case PAL_FORMAT_D32_SFLOAT_S8_UINT:
        return VK_FORMAT_D32_SFLOAT_S8_UINT;

    case PAL_FORMAT_D16_UNORM_S8_UINT:
        return VK_FORMAT_D16_UNORM_S8_UINT;

    case PAL_FORMAT_D24_UNORM_S8_UINT:
        return VK_FORMAT_D24_UNORM_S8_UINT;
    }

    return VK_FORMAT_UNDEFINED;
}

VkSampleCountFlags samplesToVk(PalSampleCount count)
{
    switch (count) {
    case PAL_SAMPLE_COUNT_2:
        return VK_SAMPLE_COUNT_2_BIT;

    case PAL_SAMPLE_COUNT_4:
        return VK_SAMPLE_COUNT_4_BIT;

    case PAL_SAMPLE_COUNT_8:
        return VK_SAMPLE_COUNT_8_BIT;

    case PAL_SAMPLE_COUNT_16:
        return VK_SAMPLE_COUNT_16_BIT;

    case PAL_SAMPLE_COUNT_32:
        return VK_SAMPLE_COUNT_32_BIT;

    case PAL_SAMPLE_COUNT_64:
        return VK_SAMPLE_COUNT_64_BIT;
    }

    return VK_SAMPLE_COUNT_1_BIT;
}

VkExtent2D getShadingRateSizeVk(PalFragmentShadingRate rate)
{
    switch (rate) {
    case PAL_FRAGMENT_SHADING_RATE_1X1:
        return (VkExtent2D){1, 1};

    case PAL_FRAGMENT_SHADING_RATE_1X2:
        return (VkExtent2D){1, 2};

    case PAL_FRAGMENT_SHADING_RATE_2X1:
        return (VkExtent2D){2, 1};

    case PAL_FRAGMENT_SHADING_RATE_2X2:
        return (VkExtent2D){2, 2};

    case PAL_FRAGMENT_SHADING_RATE_2X4:
        return (VkExtent2D){2, 4};

    case PAL_FRAGMENT_SHADING_RATE_4X2:
        return (VkExtent2D){4, 2};

    case PAL_FRAGMENT_SHADING_RATE_4X4:
        return (VkExtent2D){4, 4};
    }

    return (VkExtent2D){0, 0};
}

VkFragmentShadingRateCombinerOpKHR combinerOpsToVk(PalFragmentShadingRateCombinerOp op)
{
    switch (op) {
    case PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP:
        return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR;

    case PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE:
        return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR;

    case PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MIN:
        return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_MIN_KHR;

    case PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MAX:
        return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_MAX_KHR;

    case PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MUL:
        return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_MUL_KHR;
    }

    return VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR;
}

VkImageAspectFlags imageAspectToVk(PalImageAspect aspect)
{
    switch (aspect) {
    case PAL_IMAGE_ASPECT_COLOR:
        return VK_IMAGE_ASPECT_COLOR_BIT;

    case PAL_IMAGE_ASPECT_DEPTH:
        return VK_IMAGE_ASPECT_DEPTH_BIT;

    case PAL_IMAGE_ASPECT_STENCIL:
        return VK_IMAGE_ASPECT_STENCIL_BIT;

    case PAL_IMAGE_ASPECT_DEPTH_STENCIL:
        return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    }

    return VK_IMAGE_ASPECT_COLOR_BIT;
}

VkStencilOp stencilOpToVk(PalStencilOp op)
{
    switch (op) {
    case PAL_STENCIL_OP_KEEP:
        return VK_STENCIL_OP_KEEP;

    case PAL_STENCIL_OP_ZERO:
        return VK_STENCIL_OP_ZERO;

    case PAL_STENCIL_OP_REPLACE:
        return VK_STENCIL_OP_REPLACE;

    case PAL_STENCIL_OP_INCREMENT_AND_CLAMP:
        return VK_STENCIL_OP_INCREMENT_AND_CLAMP;

    case PAL_STENCIL_OP_DECREMENT_AND_CLAMP:
        return VK_STENCIL_OP_DECREMENT_AND_CLAMP;

    case PAL_STENCIL_OP_INVERT:
        return VK_STENCIL_OP_INVERT;

    case PAL_STENCIL_OP_INCREMENT_AND_WRAP:
        return VK_STENCIL_OP_INCREMENT_AND_WRAP;

    case PAL_STENCIL_OP_DECREMENT_AND_WRAP:
        return VK_STENCIL_OP_DECREMENT_AND_WRAP;
    }

    return VK_STENCIL_OP_KEEP;
}

VkCompareOp compareOpToVk(PalCompareOp op)
{
    switch (op) {
    case PAL_COMPARE_OP_NEVER:
        return VK_COMPARE_OP_NEVER;

    case PAL_COMPARE_OP_LESS:
        return VK_COMPARE_OP_LESS;

    case PAL_COMPARE_OP_EQUAL:
        return VK_COMPARE_OP_EQUAL;

    case PAL_COMPARE_OP_LESS_OR_EQUAL:
        return VK_COMPARE_OP_LESS_OR_EQUAL;

    case PAL_COMPARE_OP_GREATER:
        return VK_COMPARE_OP_GREATER;

    case PAL_COMPARE_OP_NOT_EQUAL:
        return VK_COMPARE_OP_NOT_EQUAL;

    case PAL_COMPARE_OP_GREATER_OR_EQUAL:
        return VK_COMPARE_OP_GREATER_OR_EQUAL;

    case PAL_COMPARE_OP_ALWAYS:
        return VK_COMPARE_OP_ALWAYS;
    }

    return VK_COMPARE_OP_NEVER;
}

uint32_t findBestMemoryIndexVk(
    VkPhysicalDevice phyDevice,
    uint32_t memoryMask)
{
    int bestScore = -1;
    uint32_t bestIndex = UINT32_MAX;
    VkPhysicalDeviceMemoryProperties memProps = {0};
    g_Vk.getPhysicalDeviceMemoryProperties(phyDevice, &memProps);

    for (uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
        if (!(memoryMask & (1u << i))) {
            continue;
        }

        int score = 0;
        VkMemoryPropertyFlags flags = memProps.memoryTypes[i].propertyFlags;
        if (flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
            score += 100;
        }

        if (flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
            score += 50;
        }

        if (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) {
            score += 25;
        }

        if (flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT) {
            score += 10;
        }

        if (score > bestScore) {
            bestScore = score;
            bestIndex = i;
        }
    }

    return bestIndex;
}

VkFormat vertexTypeToVk(PalVertexType type)
{
    switch (type) {
    case PAL_VERTEX_TYPE_INT32:
        return VK_FORMAT_R32_SINT;

    case PAL_VERTEX_TYPE_INT32_2:
        return VK_FORMAT_R32G32_SINT;

    case PAL_VERTEX_TYPE_INT32_3:
        return VK_FORMAT_R32G32B32_SINT;

    case PAL_VERTEX_TYPE_INT32_4:
        return VK_FORMAT_R32G32B32A32_SINT;

    case PAL_VERTEX_TYPE_UINT32:
        return VK_FORMAT_R32_UINT;

    case PAL_VERTEX_TYPE_UINT32_2:
        return VK_FORMAT_R32G32_UINT;

    case PAL_VERTEX_TYPE_UINT32_3:
        return VK_FORMAT_R32G32B32_UINT;

    case PAL_VERTEX_TYPE_UINT32_4:
        return VK_FORMAT_R32G32B32A32_UINT;

    case PAL_VERTEX_TYPE_INT8_2:
        return VK_FORMAT_R8G8_SINT;

    case PAL_VERTEX_TYPE_INT8_4:
        return VK_FORMAT_R8G8B8A8_SINT;

    case PAL_VERTEX_TYPE_UINT8_2:
        return VK_FORMAT_R8G8_UINT;

    case PAL_VERTEX_TYPE_UINT8_4:
        return VK_FORMAT_R8G8B8A8_UINT;

    case PAL_VERTEX_TYPE_INT8_2NORM:
        return VK_FORMAT_R8G8_SNORM;

    case PAL_VERTEX_TYPE_INT8_4NORM:
        return VK_FORMAT_R8G8B8A8_SNORM;

    case PAL_VERTEX_TYPE_UINT8_2NORM:
        return VK_FORMAT_R8G8_UNORM;

    case PAL_VERTEX_TYPE_UINT8_4NORM:
        return VK_FORMAT_R8G8B8A8_UNORM;

    case PAL_VERTEX_TYPE_INT16_2:
        return VK_FORMAT_R16G16_SINT;

    case PAL_VERTEX_TYPE_INT16_4:
        return VK_FORMAT_R16G16B16A16_SINT;

    case PAL_VERTEX_TYPE_UINT16_2:
        return VK_FORMAT_R16G16_UINT;

    case PAL_VERTEX_TYPE_UINT16_4:
        return VK_FORMAT_R16G16B16A16_UINT;

    case PAL_VERTEX_TYPE_INT16_2NORM:
        return VK_FORMAT_R16G16_SNORM;

    case PAL_VERTEX_TYPE_INT16_4NORM:
        return VK_FORMAT_R16G16B16A16_SNORM;

    case PAL_VERTEX_TYPE_UINT16_2NORM:
        return VK_FORMAT_R16G16_UNORM;

    case PAL_VERTEX_TYPE_UINT16_4NORM:
        return VK_FORMAT_R16G16B16A16_UNORM;

    case PAL_VERTEX_TYPE_FLOAT:
        return VK_FORMAT_R32_SFLOAT;

    case PAL_VERTEX_TYPE_FLOAT2:
        return VK_FORMAT_R32G32_SFLOAT;

    case PAL_VERTEX_TYPE_FLOAT3:
        return VK_FORMAT_R32G32B32_SFLOAT;

    case PAL_VERTEX_TYPE_FLOAT4:
        return VK_FORMAT_R32G32B32A32_SFLOAT;

    case PAL_VERTEX_TYPE_HALF_FLOAT16_2:
        return VK_FORMAT_R16G16_SFLOAT;

    case PAL_VERTEX_TYPE_HALF_FLOAT16_4:
        return VK_FORMAT_R16G16B16A16_SFLOAT;
    }

    return VK_FORMAT_UNDEFINED;
}

void fillBuildInfoVk(
    PalBool getBuildSize,
    const PalAccelerationStructureBuildInfo* info,
    VkAccelerationStructureGeometryKHR* geometries,
    VkAccelerationStructureBuildGeometryInfoKHR* outBuildInfo,
    void* outData)
{
    uint32_t geometryCount = info->count;

    if (info->type == PAL_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL) {
        geometryCount = 1;
        VkAccelerationStructureGeometryKHR* geometry = &geometries[0];
        geometry->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
        geometry->pNext = nullptr;
        geometry->flags = 0;
        geometry->geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;

        VkAccelerationStructureGeometryInstancesDataKHR* data = &geometry->geometry.instances;
        data->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        data->pNext = nullptr;
        data->arrayOfPointers = VK_FALSE;
        data->data.deviceAddress = info->instanceBufferAddress;

        if (getBuildSize) {
            uint32_t* maxPrimitives = outData;
            maxPrimitives[0] = info->count;
        } else {
            VkAccelerationStructureBuildRangeInfoKHR* range = outData;
            range[0].primitiveCount = info->count;
            range[0].firstVertex = 0;
            range[0].primitiveOffset = 0;
            range[0].transformOffset = 0;
        }
    } else {
        for (uint32_t i = 0; i < info->count; i++) {
            VkAccelerationStructureGeometryKHR* geometry = &geometries[i];
            geometry->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
            geometry->pNext = nullptr;
            geometry->flags = 0;

            if (info->geometries[i].flags & PAL_GEOMETRY_FLAG_OPAQUE) {
                geometry->flags |= VK_GEOMETRY_OPAQUE_BIT_KHR;
            }

            if (info->geometries[i].flags & PAL_GEOMETRY_FLAG_NO_DUPLICATE_ANYHIT) {
                geometry->flags |= VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR;
            }

            if (getBuildSize) {
                uint32_t* maxPrimitives = outData;
                maxPrimitives[i] = (uint32_t)info->geometries[i].primitiveCount;
            } else {
                VkAccelerationStructureBuildRangeInfoKHR* ranges = outData;
                ranges[i].primitiveCount = (uint32_t)info->geometries[i].primitiveCount;
                ranges[i].firstVertex = 0;
                ranges[i].primitiveOffset = 0;
                ranges[i].transformOffset = 0;
            }

            if (info->geometries[i].type == PAL_GEOMETRY_TYPE_TRIANGLE) {
                geometry->geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
                VkAccelerationStructureGeometryTrianglesDataKHR* data = &geometry->geometry.triangles;
                data->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
                data->pNext = nullptr;

                const PalGeometryDataTriangle* tmpData = info->geometries[i].data;
                data->vertexData.deviceAddress = tmpData->vertexBufferAddress;
                data->maxVertex = tmpData->vertexCount ? tmpData->vertexCount - 1 : 0;
                data->vertexFormat = vertexTypeToVk(tmpData->vertexType);
                data->vertexStride = tmpData->vertexStride;
                data->transformData.deviceAddress = tmpData->transformBufferAddress;
                data->indexData.deviceAddress = tmpData->indexBufferAddress;

                if (!tmpData->indexBufferAddress) {
                    data->indexType = VK_INDEX_TYPE_NONE_KHR;
                } else if (tmpData->indexType == PAL_INDEX_TYPE_UINT32) {
                    data->indexType = VK_INDEX_TYPE_UINT32;
                } else {
                    data->indexType = VK_INDEX_TYPE_UINT16;
                }

            } else if (info->geometries[i].type == PAL_GEOMETRY_TYPE_AABBS) {
                geometry->geometryType = VK_GEOMETRY_TYPE_AABBS_KHR;
                VkAccelerationStructureGeometryAabbsDataKHR* data = &geometry->geometry.aabbs;
                data->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_AABBS_DATA_KHR;
                data->pNext = nullptr;

                const PalGeometryDataAABBS* tmpData = info->geometries[i].data;
                data->data.deviceAddress = tmpData->bufferAddress;
                data->stride = tmpData->stride;
            }
        }
    }

    outBuildInfo->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
    outBuildInfo->pNext = nullptr;

    if (info->type == PAL_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL) {
        outBuildInfo->type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    } else {
        outBuildInfo->type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    }

    if (info->buildMode == PAL_ACCELERATION_STRUCTURE_BUILD_MODE_BUILD) {
        outBuildInfo->mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    } else {
        outBuildInfo->mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;
    }

    outBuildInfo->flags = 0;
    if (info->buildHints & PAL_ACCELERATION_STRUCTURE_BUILD_HINT_FAST_BUILD) {
        outBuildInfo->flags |= VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR;
    }

    if (info->buildHints & PAL_ACCELERATION_STRUCTURE_BUILD_HINT_ALLOW_UPDATE) {
        outBuildInfo->flags |= VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
    }

    if (info->buildHints & PAL_ACCELERATION_STRUCTURE_BUILD_HINT_FAST_TRACE) {
        outBuildInfo->flags |= VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    }

    if (info->buildHints & PAL_ACCELERATION_STRUCTURE_BUILD_HINT_LOW_MEMORY) {
        outBuildInfo->flags |= VK_BUILD_ACCELERATION_STRUCTURE_LOW_MEMORY_BIT_KHR;
    }

    AccelerationStructureVk* dstAs = (AccelerationStructureVk*)info->dst;
    AccelerationStructureVk* srcAs = (AccelerationStructureVk*)info->src;

    outBuildInfo->geometryCount = geometryCount;
    outBuildInfo->dstAccelerationStructure = dstAs ? dstAs->handle : VK_NULL_HANDLE;
    outBuildInfo->srcAccelerationStructure = srcAs ? srcAs->handle : VK_NULL_HANDLE;
    outBuildInfo->pGeometries = geometries;
    outBuildInfo->ppGeometries = nullptr;
    outBuildInfo->scratchData.deviceAddress = info->scratchBufferAddress;
}

VkPipelineStageFlags2 pipelineStagesToVk(PalPipelineStages stages)
{
    if (stages == PAL_PIPELINE_STAGE_NONE) {
        return VK_PIPELINE_STAGE_2_NONE;
    }

    VkPipelineStageFlags2 vkStages = 0;
    if (stages & PAL_PIPELINE_STAGE_VERTEX_SHADER) {
        vkStages |= VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_FRAGMENT_SHADER) {
        vkStages |= VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_COMPUTE_SHADER) {
        vkStages |= VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_GEOMETRY_SHADER) {
        vkStages |= VK_PIPELINE_STAGE_2_GEOMETRY_SHADER_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_TESSELLATION_CONTROL_SHADER) {
        vkStages |= VK_PIPELINE_STAGE_2_TESSELLATION_CONTROL_SHADER_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_TESSELLATION_EVALUATION_SHADER) {
        vkStages |= VK_PIPELINE_STAGE_2_TESSELLATION_EVALUATION_SHADER_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_RAY_TRACING_SHADER) {
        vkStages |= VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
    }

    if (stages & PAL_PIPELINE_STAGE_TASK_SHADER) {
        vkStages |= VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT;
    }

    if (stages & PAL_PIPELINE_STAGE_MESH_SHADER) {
        vkStages |= VK_PIPELINE_STAGE_2_MESH_SHADER_BIT_EXT;
    }

    if (stages & PAL_PIPELINE_STAGE_VERTEX_INPUT) {
        vkStages |= VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_INDEX_INPUT) {
        vkStages |= VK_PIPELINE_STAGE_2_INDEX_INPUT_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_EARLY_DEPTH_STENCIL) {
        vkStages |= VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_LATE_DEPTH_STENCIL) {
        vkStages |= VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_TRANSFER) {
        vkStages |= VK_PIPELINE_STAGE_2_TRANSFER_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_HOST) {
        vkStages |= VK_PIPELINE_STAGE_2_HOST_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_COLOR_ATTACHMENT) {
        vkStages |= VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_FRAGMENT_SHADING_RATE_ATTACHMENT) {
        vkStages |= VK_PIPELINE_STAGE_2_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR;
    }

    if (stages & PAL_PIPELINE_STAGE_INDIRECT_INPUT) {
        vkStages |= VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
    }

    if (stages & PAL_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD) {
        vkStages |= VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
    }

    return vkStages;
}