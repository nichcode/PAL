#include "debug_helper.h"
#include "pal2/graphics/sbt.h"
#include <string.h>

PalResult PAL_CALL createShaderBindingTableDebug(
    PalDevice* device,
    const PalShaderBindingTableCreateInfo* info,
    PalShaderBindingTable** sbt)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;
    PipelineDebug* pipelineDebug = (PipelineDebug*)info->rayTracingPipeline;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_SHADER_BINDING_TABLE_RAY_TRACING_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (pipelineDebug->bindPoint != PIPELINE_BIND_POINT_RAY_TRACING) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_SHADER_BINDING_TABLE_SBT_PIPELINE_NOT_RAY_TRACING,
            "\n  [rayTracingPipeline=%p]",
            (const void*)info->rayTracingPipeline);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->recordCount != pipelineDebug->shaderGroupCount) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_SHADER_BINDING_TABLE_SBT_RECORD_COUNT_MISMATCH,
            "\n  [rayTracingPipeline=%p]\n  [recordCount=%u]\n  [shaderGroupCount=%u]",
            (const void*)info->rayTracingPipeline,
            info->recordCount,
            pipelineDebug->shaderGroupCount);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    for (uint32_t i = 0; i < info->recordCount; i++) {
        uint32_t groupIndex = info->records[i].groupIndex;
        if (groupIndex >= pipelineDebug->shaderGroupCount) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_SHADER_BINDING_TABLE_SBT_GROUP_INDEX_OUT_OF_BOUNDS,
                "\n  [rayTracingPipeline=%p]\n  [recordIndex=%u]\n  [groupIndex=%u]\n  [shaderGroupCount=%u]",
                (const void*)info->rayTracingPipeline,
                i,
                groupIndex,
                pipelineDebug->shaderGroupCount);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }

        uint32_t maxDataSize = pipelineDebug->shaderGroupMaxDataSizes[groupIndex];
        if (info->records[i].localDataSize > maxDataSize) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_SHADER_BINDING_TABLE_SBT_RECORD_DATA_SIZE_EXCEEDED,
                "\n  [rayTracingPipeline=%p]\n  [recordIndex=%u]\n  [groupIndex=%u]\n  [localDataSize=%u]\n  "
                "[maxDataSize=%u]",
                (const void*)info->rayTracingPipeline,
                i,
                groupIndex,
                info->records[i].localDataSize,
                maxDataSize);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    ShaderBindingTableDebug* sbtDebug = palAllocate(g_Debug.allocator, sizeof(ShaderBindingTableDebug), 0);
    if (!sbtDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(sbtDebug, 0, sizeof(ShaderBindingTableDebug));

    PalShaderBindingTableCreateInfo innerCreateInfo = {0};
    innerCreateInfo.rayTracingPipeline = pipelineDebug->base.inner;
    innerCreateInfo.recordCount = info->recordCount;
    innerCreateInfo.records = info->records;

    PalShaderBindingTable* tmpSbt = nullptr;
    PalResult result = inner->backend->vtbl1->createShaderBindingTable(inner, &innerCreateInfo, &tmpSbt);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, sbtDebug);
        return result;
    }

    sbtDebug->base.backend = deviceDebug->base.backend;
    sbtDebug->base.device = deviceDebug;
    sbtDebug->base.inner = tmpSbt;
    sbtDebug->base.type = PAL_NATIVE_HANDLE_TYPE_SHADER_BINDING_TABLE;
    sbtDebug->pipeline = pipelineDebug;

    deviceDebug->childObjectCount++;
    *sbt = (PalShaderBindingTable*)sbtDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyShaderBindingTableDebug(PalShaderBindingTable* sbt)
{
    ShaderBindingTableDebug* sbtDebug = (ShaderBindingTableDebug*)sbt;
    PalShaderBindingTable* inner = sbtDebug->base.inner;
    DeviceDebug* deviceDebug = sbtDebug->base.device;

    inner->backend->vtbl1->destroyShaderBindingTable(inner);
    deviceDebug->childObjectCount--;
    palFree(g_Debug.allocator, sbtDebug);
}

void PAL_CALL updateShaderBindingTableDebug(
    PalShaderBindingTable* sbt,
    uint32_t count,
    const PalShaderBindingTableRecordInfo* infos)
{
    ShaderBindingTableDebug* sbtDebug = (ShaderBindingTableDebug*)sbt;
    PipelineDebug* pipelineDebug = sbtDebug->pipeline;
    PalShaderBindingTable* inner = sbtDebug->base.inner;

    for (uint32_t i = 0; i < count; i++) {
        uint32_t groupIndex = infos[i].groupIndex;
        if (groupIndex >= pipelineDebug->shaderGroupCount) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_UPDATE_SHADER_BINDING_TABLE_SBT_GROUP_INDEX_OUT_OF_BOUNDS,
                "\n  [sbt=%p]\n  [recordIndex=%u]\n  [groupIndex=%u]\n  [shaderGroupCount=%u]",
                (const void*)sbt,
                i,
                groupIndex,
                pipelineDebug->shaderGroupCount);
            return;
        }

        uint32_t maxDataSize = pipelineDebug->shaderGroupMaxDataSizes[groupIndex];
        if (infos[i].localDataSize > maxDataSize) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_UPDATE_SHADER_BINDING_TABLE_SBT_RECORD_DATA_SIZE_EXCEEDED,
                "\n  [sbt=%p]\n  [recordIndex=%u]\n  [groupIndex=%u]\n  [localDataSize=%u]\n  [maxDataSize=%u]",
                (const void*)sbt,
                i,
                groupIndex,
                infos[i].localDataSize,
                maxDataSize);
            return;
        }
    }

    inner->backend->vtbl1->updateShaderBindingTable(inner, count, infos);
}
