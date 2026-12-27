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

#define STAGE_BIT(stage) (1U << (stage))

#define TESSELLATION_STAGES                                                                                            \
    (STAGE_BIT(PAL_SHADER_STAGE_TESSELLATION_CONTROL) | STAGE_BIT(PAL_SHADER_STAGE_TESSELLATION_EVALUATION))

#define MESH_STAGES (STAGE_BIT(PAL_SHADER_STAGE_MESH) | STAGE_BIT(PAL_SHADER_STAGE_TASK))

#define RAY_TRACING_STAGES                                                                                             \
    (STAGE_BIT(PAL_SHADER_STAGE_RAYGEN) | STAGE_BIT(PAL_SHADER_STAGE_ANY_HIT) |                                        \
     STAGE_BIT(PAL_SHADER_STAGE_CLOSEST_HIT) | STAGE_BIT(PAL_SHADER_STAGE_MISS) |                                      \
     STAGE_BIT(PAL_SHADER_STAGE_INTERSECTION) | STAGE_BIT(PAL_SHADER_STAGE_CALLABLE))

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

static void freeShaderReflections(
    PalShaderReflectionInfo* reflections,
    PalBool* hasReflections,
    uint32_t entryCount)
{
    if (reflections) {
        for (uint32_t i = 0; i < entryCount; i++) {
            palFree(g_Debug.allocator, reflections[i].bindings);
            palFree(g_Debug.allocator, reflections[i].inputs);
            palFree(g_Debug.allocator, reflections[i].outputs);
        }
        palFree(g_Debug.allocator, reflections);
    }

    if (hasReflections) {
        palFree(g_Debug.allocator, hasReflections);
    }
}

static PalResult reflectDebugShaderEntries(
    PalAdapter* innerAdapter,
    const PalShaderCreateInfo* info,
    PalShaderReflectionInfo* reflections,
    PalBool* hasReflections)
{
    for (uint32_t i = 0; i < info->entryCount; i++) {
        const PalShaderEntryInfo* entry = &info->entries[i];

        PalShaderReflectionInfo reflectionInfo = {0};
        PalResult result = palReflectShader(
            innerAdapter,
            info->code,
            info->codeSize,
            entry->entryName,
            entry->stage,
            &reflectionInfo);

        if (palGetResultCode(result) == PAL_RESULT_CODE_INVALID_OPERATION) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_SHADER_SHADER_ENTRY_POINT_NOT_FOUND,
                "\n  [entryIndex=%u]\n  [entryName=%s]\n  [stage=%u]",
                i,
                entry->entryName,
                entry->stage);
            return result;
        }

        if (palGetResultCode(result) == PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED) {
            hasReflections[i] = PAL_FALSE;
            continue;
        }

        if (result != PAL_RESULT_SUCCESS) {
            return result;
        }

        if (reflectionInfo.bindingCount > 0) {
            reflectionInfo.bindings = (PalShaderBindingInfo*)
                palAllocate(g_Debug.allocator, sizeof(PalShaderBindingInfo) * reflectionInfo.bindingCount, 0);

            if (!reflectionInfo.bindings) {
                return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
            }
        }

        if (reflectionInfo.inputCount > 0) {
            reflectionInfo.inputs = (PalShaderVariable*)
                palAllocate(g_Debug.allocator, sizeof(PalShaderVariable) * reflectionInfo.inputCount, 0);

            if (!reflectionInfo.inputs) {
                palFree(g_Debug.allocator, reflectionInfo.bindings);
                return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
            }
        }

        if (reflectionInfo.outputCount > 0) {
            reflectionInfo.outputs = (PalShaderVariable*)
                palAllocate(g_Debug.allocator, sizeof(PalShaderVariable) * reflectionInfo.outputCount, 0);

            if (!reflectionInfo.outputs) {
                palFree(g_Debug.allocator, reflectionInfo.bindings);
                palFree(g_Debug.allocator, reflectionInfo.inputs);
                return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
            }
        }

        result = palReflectShader(
            innerAdapter,
            info->code,
            info->codeSize,
            entry->entryName,
            entry->stage,
            &reflectionInfo);

        if (result != PAL_RESULT_SUCCESS) {
            palFree(g_Debug.allocator, reflectionInfo.bindings);
            palFree(g_Debug.allocator, reflectionInfo.inputs);
            palFree(g_Debug.allocator, reflectionInfo.outputs);
            return result;
        }

        reflections[i] = reflectionInfo;
        hasReflections[i] = PAL_TRUE;
    }

    return PAL_RESULT_SUCCESS;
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
        uint32_t stageBit = STAGE_BIT(entry->stage);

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

        if ((stageBit & TESSELLATION_STAGES) != 0 &&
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

        if (entry->stage == PAL_SHADER_STAGE_GEOMETRY &&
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

        if ((stageBit & MESH_STAGES) != 0 && (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_MESH_SHADER) == 0) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_SHADER_MESH_SHADER_NOT_ENABLED,
                "\n  [device=%p]\n  [entryIndex=%u]\n  [stage=0x%x]",
                (const void*)device,
                i,
                entry->stage);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
        }

        if ((stageBit & RAY_TRACING_STAGES) != 0 &&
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

    PalShaderReflectionInfo* reflections = nullptr;
    PalBool* hasReflections = nullptr;

    if (g_Debug.debugger.enableGPUValidation) {
        reflections = palAllocate(g_Debug.allocator, sizeof(PalShaderReflectionInfo) * info->entryCount, 0);
        hasReflections = palAllocate(g_Debug.allocator, sizeof(PalBool) * info->entryCount, 0);
        if (!reflections || !hasReflections) {
            palFree(g_Debug.allocator, shaderDebug);
            palFree(g_Debug.allocator, entries);
            palFree(g_Debug.allocator, reflections);
            palFree(g_Debug.allocator, hasReflections);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
        }

        memset(reflections, 0, sizeof(PalShaderReflectionInfo) * info->entryCount);
        memset(hasReflections, 0, sizeof(PalBool) * info->entryCount);

        PalResult reflResult = reflectDebugShaderEntries(
            deviceDebug->adapter->base.inner,
            info,
            reflections,
            hasReflections);

        if (reflResult != PAL_RESULT_SUCCESS) {
            freeShaderReflections(reflections, hasReflections, info->entryCount);
            palFree(g_Debug.allocator, shaderDebug);
            palFree(g_Debug.allocator, entries);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return reflResult;
        }
    }

    memset(shaderDebug, 0, sizeof(ShaderDebug));
    memset(entries, 0, sizeof(PalShaderEntryInfo) * info->entryCount);

    PalShader* tmpShader = nullptr;
    PalResult result = inner->backend->vtbl1->createShader(inner, info, &tmpShader);
    if (result != PAL_RESULT_SUCCESS) {
        freeShaderReflections(reflections, hasReflections, info->entryCount);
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
    shaderDebug->reflections = reflections;
    shaderDebug->hasReflections = hasReflections;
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
    freeShaderReflections(shaderDebug->reflections, shaderDebug->hasReflections, shaderDebug->entryCount);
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

PalResult PAL_CALL reflectShaderDebug(
    PalAdapter* adapter,
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info)
{
    if (isEntryNameTooLong(entryName)) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_REFLECT_SHADER_SHADER_ENTRY_NAME_TOO_LONG,
            "\n  [adapter=%p]\n  [maxLength=%u]",
            (const void*)adapter,
            PAL_SHADER_ENTRY_NAME_SIZE);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    PalAdapter* inner = adapterDebug->base.inner;

    PalResult result = palReflectShader(inner, code, codeSize, entryName, stage, info);
    if (palGetResultCode(result) == PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_REFLECT_SHADER_SHADER_REFLECTION_NOT_SUPPORTED,
            "\n  [adapter=%p]\n  [entryName=%s]\n  [stage=%u]",
            (const void*)adapter,
            entryName,
            stage);
    }

    return result;
}