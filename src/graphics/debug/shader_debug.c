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

PalResult PAL_CALL createShaderDebug(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** shader)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!checkShaderStageSupport(deviceDebug->enabledFeatures, info)) {
        for (uint32_t i = 0; i < info->entryCount; i++) {
            PalShaderStage stage = info->entries[i].stage;
            PalAdapterFeatures requiredFeature = 0;

            if (stage == PAL_SHADER_STAGE_GEOMETRY) {
                requiredFeature = PAL_ADAPTER_FEATURE_GEOMETRY_SHADER;
            } else if (stage == PAL_SHADER_STAGE_MESH || stage == PAL_SHADER_STAGE_TASK) {
                requiredFeature = PAL_ADAPTER_FEATURE_MESH_SHADER;
            } else if (stage == PAL_SHADER_STAGE_TESSELLATION_CONTROL ||
                       stage == PAL_SHADER_STAGE_TESSELLATION_EVALUATION) {
                requiredFeature = PAL_ADAPTER_FEATURE_TESSELLATION_SHADER;
            } else if (stage >= PAL_SHADER_STAGE_RAYGEN && stage <= PAL_SHADER_STAGE_CALLABLE) {
                requiredFeature = PAL_ADAPTER_FEATURE_RAY_TRACING;
            }

            if (requiredFeature != 0 && !(deviceDebug->enabledFeatures & requiredFeature)) {
                LOG_VALIDATION_ERROR(
                    DEBUG_VUID_CREATE_SHADER_FEATURE_REQUIRED,
                    (unsigned long long)requiredFeature,
                    (void*)device,
                    (uint32_t)stage);
                break;
            }
        }
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    ShaderDebug* shaderDebug = palAllocate(g_Debug.allocator, sizeof(ShaderDebug), 0);
    if (!shaderDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalShader* baseShader = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createShader(deviceDebug->base, info, &baseShader);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, shaderDebug);
        return result;
    }

    shaderDebug->backend = &g_DebugBackend;
    shaderDebug->adapter = deviceDebug->adapter;
    shaderDebug->base = baseShader;
    shaderDebug->device = deviceDebug;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *shader = (PalShader*)shaderDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyShaderDebug(PalShader* shader)
{
    ShaderDebug* shaderDebug = (ShaderDebug*)shader;
    DeviceDebug* deviceDebug = shaderDebug->device;

    deviceDebug->base->backend->vtbl1->destroyShader(shaderDebug->base);

    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, shaderDebug);
}

void PAL_CALL queryMeshShaderCapabilitiesDebug(
    PalDevice* device,
    PalMeshShaderCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_MESH_SHADER)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUERY_MESH_SHADER_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->queryMeshShaderCapabilities(deviceDebug->base, caps);
}