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
#include "pal2/graphics/sbt.h"

PalResult PAL_CALL createShaderBindingTableDebug(
    PalDevice* device,
    const PalShaderBindingTableCreateInfo* info,
    PalShaderBindingTable** sbt)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PipelineDebug* pipelineDebug = (PipelineDebug*)info->rayTracingPipeline;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_SBT_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->recordCount != pipelineDebug->shaderGroupCount) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_CREATE_SBT_RECORD_COUNT_MISMATCH,
            info->recordCount,
            (void*)info->rayTracingPipeline,
            pipelineDebug->shaderGroupCount);

        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    ShaderBindingTableDebug* sbtDebug = palAllocate(g_Debug.allocator, sizeof(ShaderBindingTableDebug), 0);
    if (!sbtDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalShaderBindingTableCreateInfo unwrappedInfo = *info;
    unwrappedInfo.rayTracingPipeline = pipelineDebug->base;

    PalShaderBindingTable* baseSbt = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createShaderBindingTable(
        deviceDebug->base,
        &unwrappedInfo,
        &baseSbt);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, sbtDebug);
        return result;
    }

    sbtDebug->backend = &g_DebugBackend;
    sbtDebug->adapter = deviceDebug->adapter;
    sbtDebug->base = baseSbt;
    sbtDebug->device = deviceDebug;
    sbtDebug->pipeline = pipelineDebug;
    sbtDebug->recordCount = info->recordCount;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *sbt = (PalShaderBindingTable*)sbtDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyShaderBindingTableDebug(PalShaderBindingTable* sbt)
{
    ShaderBindingTableDebug* sbtDebug = (ShaderBindingTableDebug*)sbt;
    DeviceDebug* deviceDebug = sbtDebug->device;

    deviceDebug->base->backend->vtbl1->destroyShaderBindingTable(sbtDebug->base);

    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, sbtDebug);
}

void PAL_CALL updateShaderBindingTableDebug(
    PalShaderBindingTable* sbt,
    uint32_t count,
    const PalShaderBindingTableRecordInfo* infos)
{
    ShaderBindingTableDebug* sbtDebug = (ShaderBindingTableDebug*)sbt;
    sbtDebug->device->base->backend->vtbl1->updateShaderBindingTable(sbtDebug->base, count, infos);
}