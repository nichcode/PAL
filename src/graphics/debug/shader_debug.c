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

#include "debug_helper.h"
#include "pal2/graphics/shader.h"
#include <string.h>

#define PAL_SHADER_TESSELLATION_STAGES                                                                                 \
    (PAL_SHADER_STAGE_TESSELLATION_CONTROL | PAL_SHADER_STAGE_TESSELLATION_EVALUATION)

#define PAL_SHADER_MESH_STAGES (PAL_SHADER_STAGE_MESH | PAL_SHADER_STAGE_TASK)

#define PAL_SHADER_RT_STAGES                                                                                           \
    (PAL_SHADER_STAGE_RAYGEN | PAL_SHADER_STAGE_ANY_HIT | PAL_SHADER_STAGE_CLOSEST_HIT | PAL_SHADER_STAGE_MISS |       \
     PAL_SHADER_STAGE_INTERSECTION | PAL_SHADER_STAGE_CALLABLE)

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalBool isEntryNameTooLong(const char* name)
{
    if (!name) {
        return PAL_FALSE;
    }

    for (size_t i = 0; i < PAL_SHADER_ENTRY_NAME_SIZE; i++) {
        if (name[i] == '\0') {
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createShaderDebug(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** shader)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_SHADER_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;

    for (uint32_t i = 0; i < info->entryCount; i++) {
        const PalShaderEntryInfo* entry = &info->entries[i];

        if (isEntryNameTooLong(entry->entryName)) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_SHADER_SHADER_ENTRY_NAME_TOO_LONG,
                "\n  [device=%p]\n  [entryIndex=%u]\n  [maxLength=%u]",
                (const void*)device,
                i,
                PAL_SHADER_ENTRY_NAME_SIZE);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }

        if ((entry->stage & PAL_SHADER_TESSELLATION_STAGES) != 0 &&
            (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_TESSELLATION_SHADER) == 0) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_SHADER_TESSELLATION_SHADER_NOT_ENABLED,
                "\n  [device=%p]\n  [entryIndex=%u]\n  [stage=0x%x]",
                (const void*)device,
                i,
                entry->stage);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
        }

        if ((entry->stage & PAL_SHADER_STAGE_GEOMETRY) != 0 &&
            (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_GEOMETRY_SHADER) == 0) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_SHADER_GEOMETRY_SHADER_NOT_ENABLED,
                "\n  [device=%p]\n  [entryIndex=%u]\n  [stage=0x%x]",
                (const void*)device,
                i,
                entry->stage);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
        }

        if ((entry->stage & PAL_SHADER_MESH_STAGES) != 0 &&
            (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_MESH_SHADER) == 0) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_SHADER_MESH_SHADER_NOT_ENABLED,
                "\n  [device=%p]\n  [entryIndex=%u]\n  [stage=0x%x]",
                (const void*)device,
                i,
                entry->stage);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
        }

        if ((entry->stage & PAL_SHADER_RT_STAGES) != 0 &&
            (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING) == 0) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_SHADER_RAY_TRACING_NOT_ENABLED,
                "\n  [device=%p]\n  [entryIndex=%u]\n  [stage=0x%x]",
                (const void*)device,
                i,
                entry->stage);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    ShaderDebug* shaderDebug = palAllocate(g_Debug.allocator, sizeof(ShaderDebug), 0);
    if (!shaderDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalShaderEntryInfo* entries = palAllocate(g_Debug.allocator, sizeof(PalShaderEntryInfo) * info->entryCount, 0);
    if (!entries) {
        palFree(g_Debug.allocator, shaderDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(shaderDebug, 0, sizeof(ShaderDebug));
    memset(entries, 0, sizeof(PalShaderEntryInfo) * info->entryCount);

    PalShader* tmpShader = nullptr;
    PalResult result = inner->backend->vtbl1->createShader(inner, info, &tmpShader);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, shaderDebug);
        palFree(g_Debug.allocator, entries);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpShader->backend = inner->backend;
    shaderDebug->base.backend = deviceDebug->base.backend;
    shaderDebug->base.device = deviceDebug;
    shaderDebug->base.inner = tmpShader;
    shaderDebug->base.type = PAL_NATIVE_HANDLE_TYPE_SHADER;

    for (uint32_t i = 0; i < info->entryCount; i++) {
        entries[i] = info->entries[i];
    }

    shaderDebug->entries = entries;
    shaderDebug->entryCount = info->entryCount;

    incrementCounter(&deviceDebug->childObjectCount);
    *shader = (PalShader*)shaderDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyShaderDebug(PalShader* shader)
{
    ShaderDebug* shaderDebug = (ShaderDebug*)shader;
    PalShader* inner = shaderDebug->base.inner;
    DeviceDebug* deviceDebug = shaderDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_SHADER_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyShader(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, shaderDebug->entries);
    palFree(g_Debug.allocator, shaderDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

void PAL_CALL queryMeshShaderCapabilitiesDebug(
    PalDevice* device,
    PalMeshShaderCapabilities* caps)
{
    if (!device || !caps) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_MESH_SHADER_CAPABILITIES_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [caps=%p]",
            (const void*)device,
            (const void*)caps);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_MESH_SHADER) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_MESH_SHADER_CAPABILITIES_MESH_SHADER_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    inner->backend->vtbl1->queryMeshShaderCapabilities(inner, caps);
}