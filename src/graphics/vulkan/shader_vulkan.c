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

#include "pal2/graphics/shader.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static VkShaderStageFlags shaderStageToVK(PalShaderStage stage)
{
    switch (stage) {
    case PAL_SHADER_STAGE_VERTEX:
        return VK_SHADER_STAGE_VERTEX_BIT;

    case PAL_SHADER_STAGE_FRAGMENT:
        return VK_SHADER_STAGE_FRAGMENT_BIT;

    case PAL_SHADER_STAGE_COMPUTE:
        return VK_SHADER_STAGE_COMPUTE_BIT;

    case PAL_SHADER_STAGE_GEOMETRY:
        return VK_SHADER_STAGE_GEOMETRY_BIT;

    case PAL_SHADER_STAGE_MESH:
        return VK_SHADER_STAGE_MESH_BIT_EXT;

    case PAL_SHADER_STAGE_TASK:
        return VK_SHADER_STAGE_TASK_BIT_EXT;

    case PAL_SHADER_STAGE_TESSELLATION_CONTROL:
        return VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;

    case PAL_SHADER_STAGE_TESSELLATION_EVALUATION:
        return VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;

    case PAL_SHADER_STAGE_RAYGEN:
        return VK_SHADER_STAGE_RAYGEN_BIT_KHR;

    case PAL_SHADER_STAGE_CLOSEST_HIT:
        return VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;

    case PAL_SHADER_STAGE_ANY_HIT:
        return VK_SHADER_STAGE_ANY_HIT_BIT_KHR;

    case PAL_SHADER_STAGE_MISS:
        return VK_SHADER_STAGE_MISS_BIT_KHR;

    case PAL_SHADER_STAGE_INTERSECTION:
        return VK_SHADER_STAGE_INTERSECTION_BIT_KHR;

    case PAL_SHADER_STAGE_CALLABLE:
        return VK_SHADER_STAGE_CALLABLE_BIT_KHR;
    }

    return 0;
}

static PalBool checkShaderStageSupport(
    DeviceVk* device,
    const PalShaderCreateInfo* info)
{
    PalAdapterFeatures features = device->features;

    for (uint32_t i = 0; i < info->entryCount; i++) {
        PalShaderEntryInfo* entry = &info->entries[i];

        switch (entry->stage) {
        case PAL_SHADER_STAGE_GEOMETRY: {
            if (!(features & PAL_ADAPTER_FEATURE_GEOMETRY_SHADER)) {
                return PAL_FALSE;
            }
            break;
        }

        case PAL_SHADER_STAGE_MESH:
        case PAL_SHADER_STAGE_TASK: {
            if (!(features & PAL_ADAPTER_FEATURE_MESH_SHADER)) {
                return PAL_FALSE;
            }
            break;
        }

        case PAL_SHADER_STAGE_TESSELLATION_CONTROL:
        case PAL_SHADER_STAGE_TESSELLATION_EVALUATION: {
            if (!(features & PAL_ADAPTER_FEATURE_TESSELLATION_SHADER)) {
                return PAL_FALSE;
            }
            break;
        }

        case PAL_SHADER_STAGE_RAYGEN:
        case PAL_SHADER_STAGE_CLOSEST_HIT:
        case PAL_SHADER_STAGE_ANY_HIT:
        case PAL_SHADER_STAGE_MISS:
        case PAL_SHADER_STAGE_INTERSECTION:
        case PAL_SHADER_STAGE_CALLABLE: {
            if (!(features & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
                return PAL_FALSE;
            }
            break;
        }
        }
    }

    return PAL_TRUE;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createShaderVk(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** shader)
{
    DeviceVk* deviceVk = (DeviceVk*)device;

    if (!checkShaderStageSupport(deviceVk, info)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    ShaderVk* shaderVk = palAllocate(g_Vk.allocator, sizeof(ShaderVk), 0);
    if (!shaderVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    memset(shaderVk, 0, sizeof(ShaderVk));

    if (info->entryCount > 0) {
        shaderVk->entries = palAllocate(g_Vk.allocator, sizeof(ShaderEntry) * (size_t)info->entryCount, 0);
        if (!shaderVk->entries) {
            palFree(g_Vk.allocator, shaderVk);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        }
        memset(shaderVk->entries, 0, sizeof(ShaderEntry) * (size_t)info->entryCount);

        for (uint32_t i = 0; i < info->entryCount; i++) {
            ShaderEntry* entry = &shaderVk->entries[i];
            size_t nameLen = strlen(info->entries[i].entryName);

            if (nameLen >= PAL_SHADER_ENTRY_NAME_SIZE) {
                nameLen = PAL_SHADER_ENTRY_NAME_SIZE - 1;
            }

            memcpy(entry->entryName, info->entries[i].entryName, nameLen);
            entry->entryName[nameLen] = '\0';
            entry->patchControlPoints = info->entries[i].patchControlPoints;
            entry->stage = shaderStageToVK(info->entries[i].stage);
        }
    }

    VkShaderModuleCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = info->codeSize;
    createInfo.pCode = (const uint32_t*)info->code;

    VkResult result = g_Vk.createShader(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &shaderVk->handle);
    if (result != VK_SUCCESS) {
        if (shaderVk->entries) {
            palFree(g_Vk.allocator, shaderVk->entries);
        }

        palFree(g_Vk.allocator, shaderVk);
        return makeResultVk(result);
    }

    shaderVk->device = deviceVk;
    shaderVk->entryCount = info->entryCount;
    *shader = (PalShader*)shaderVk;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyShaderVk(PalShader* shader)
{
    ShaderVk* shaderVk = (ShaderVk*)shader;
    g_Vk.destroyShader(shaderVk->device->handle, shaderVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, shaderVk->entries);
    palFree(g_Vk.allocator, shaderVk);
}

void PAL_CALL queryMeshShaderCapabilitiesVk(
    PalDevice* device,
    PalMeshShaderCapabilities* caps)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPhysicalDeviceProperties2 properties2 = {0};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;

    VkPhysicalDeviceMeshShaderPropertiesEXT props = {0};
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_PROPERTIES_EXT;
    properties2.pNext = &props;
    g_Vk.getPhysicalDeviceProperties2(deviceVk->phyDevice, &properties2);

    caps->maxOutputPrimitives = props.maxMeshOutputPrimitives;
    caps->maxOutputVertices = props.maxMeshOutputVertices;
    caps->maxTaskWorkGroupInvocations = props.maxTaskWorkGroupInvocations;
    caps->maxWorkGroupInvocations = props.maxMeshWorkGroupInvocations;

    caps->maxTaskWorkGroupCount[0] = props.maxTaskWorkGroupCount[0];
    caps->maxTaskWorkGroupCount[1] = props.maxTaskWorkGroupCount[1];
    caps->maxTaskWorkGroupCount[2] = props.maxTaskWorkGroupCount[2];

    caps->maxWorkGroupCount[0] = props.maxMeshWorkGroupCount[0];
    caps->maxWorkGroupCount[1] = props.maxMeshWorkGroupCount[1];
    caps->maxWorkGroupCount[2] = props.maxMeshWorkGroupCount[2];
}

#endif // PAL_HAS_VULKAN_BACKEND