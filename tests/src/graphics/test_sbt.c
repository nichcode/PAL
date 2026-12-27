#include "helper.h"

static PalBool createTestRayTracingPipeline(
    GraphicsTestEnv* env,
    PalPipelineLayout** layout,
    PalShader** outShader,
    PalPipeline** pipeline)
{
    *layout = nullptr;
    *outShader = nullptr;
    *pipeline = nullptr;

    PalAdapterInfo adapterInfo = {0};
    palGetAdapterInfo(env->adapter, &adapterInfo);

    const char* path = nullptr;
    if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_SPIRV) {
        path = "shaders/spirv/ray_tracing.spv";
    } else if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_DXIL) {
        path = "shaders/dxil/ray_tracing.dxil";
    } else {
        return PAL_FALSE;
    }

    PalPipelineLayoutCreateInfo layoutInfo = {0};
    PalResult result = palCreatePipelineLayout(env->device, &layoutInfo, layout);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create pipeline layout for SBT test", result);
        return PAL_FALSE;
    }

    uint32_t codeSize = 0;
    void* code = loadTestShaderFile(path, &codeSize);
    if (!code) {
        palDestroyPipelineLayout(*layout);
        *layout = nullptr;
        return PAL_FALSE;
    }

    PalShaderEntryInfo entries[3] = {0};
    entries[0].entryName = "rayGenMain";
    entries[0].stage = PAL_SHADER_STAGE_RAYGEN;
    entries[0].patchControlPoints = 0;

    entries[1].entryName = "missMain";
    entries[1].stage = PAL_SHADER_STAGE_MISS;
    entries[1].patchControlPoints = 0;

    entries[2].entryName = "closestHitMain";
    entries[2].stage = PAL_SHADER_STAGE_CLOSEST_HIT;
    entries[2].patchControlPoints = 0;

    PalShaderCreateInfo createInfo = {0};
    createInfo.code = code;
    createInfo.entries = entries;
    createInfo.codeSize = codeSize;
    createInfo.entryCount = 3;

    result = palCreateShader(env->device, &createInfo, outShader);
    palFree(nullptr, code);
    if (result != PAL_RESULT_SUCCESS) {
        palDestroyPipelineLayout(*layout);
        *layout = nullptr;
        logResultError("Failed to create ray tracing shader", result);
        return PAL_FALSE;
    }

    // Shader group array must follow order [raygen][miss][hitgroup][callable]
    // All 3 stages live inside `outShader` (shaderIndex = 0) at entry indices 0, 1, 2
    PalRayTracingShaderGroupCreateInfo groups[3] = {0};

    // group 0: Raygen
    groups[0].type = PAL_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL;
    groups[0].generalShaderIndex = 0;
    groups[0].generalShaderEntryIndex = 0;
    groups[0].closestHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[0].anyHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[0].intersectionShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[0].maxDataSize = 16;

    // group 1: Miss
    groups[1].type = PAL_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL;
    groups[1].generalShaderIndex = 0;
    groups[1].generalShaderEntryIndex = 1;
    groups[1].closestHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[1].anyHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[1].intersectionShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[1].maxDataSize = 0;

    // group 2: Triangles Hit Group
    groups[2].type = PAL_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT;
    groups[2].generalShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[2].closestHitShaderIndex = 0;
    groups[2].closestHitShaderEntryIndex = 2;
    groups[2].anyHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[2].intersectionShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[2].maxDataSize = 16;

    PalRayTracingCapabilities rtCaps = {0};
    palQueryRayTracingCapabilities(env->device, &rtCaps);

    PalRayTracingPipelineCreateInfo rtInfo = {0};
    rtInfo.pipelineLayout = *layout;
    rtInfo.shaderGroups = groups;
    rtInfo.shaders = outShader;
    rtInfo.shaderGroupCount = 3;
    rtInfo.shaderCount = 1;
    rtInfo.maxRecursionDepth = (rtCaps.maxRecursionDepth > 0) ? 1 : 0;
    rtInfo.maxAttributeSize = (rtCaps.maxHitAttributeSize >= 8) ? 8 : rtCaps.maxHitAttributeSize;
    rtInfo.maxPayloadSize = (rtCaps.maxPayloadSize >= 16) ? 16 : rtCaps.maxPayloadSize;

    result = palCreateRayTracingPipeline(env->device, &rtInfo, pipeline);
    if (result != PAL_RESULT_SUCCESS || !*pipeline) {
        logResultError("Failed to create ray tracing pipeline for SBT test", result);
        palDestroyShader(*outShader);
        palDestroyPipelineLayout(*layout);
        *outShader = nullptr;
        *layout = nullptr;
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static void destroyTestRayTracingPipeline(
    PalPipelineLayout* layout,
    PalShader* shader,
    PalPipeline* pipeline)
{
    if (pipeline) {
        palDestroyPipeline(pipeline);
    }

    if (shader) {
        palDestroyShader(shader);
    }

    if (layout) {
        palDestroyPipelineLayout(layout);
    }
}

static PalBool testCreateUpdateAndDestroySBT(GraphicsTestEnv* env)
{
    PalPipelineLayout* layout = nullptr;
    PalShader* rayTracingShader = nullptr;
    PalPipeline* pipeline = nullptr;

    if (!createTestRayTracingPipeline(env, &layout, &rayTracingShader, &pipeline)) {
        return PAL_FALSE;
    }

    float raygenData[4] = {
        1.0f,
        2.0f,
        3.0f,
        4.0f,
    };

    uint32_t hitData[4] = {
        10,
        20,
        30,
        40,
    };

    PalShaderBindingTableRecordInfo records[3] = {0};
    records[0].localData = raygenData;
    records[0].groupIndex = 0;
    records[0].localDataSize = sizeof(raygenData);

    records[1].localData = nullptr;
    records[1].groupIndex = 1;
    records[1].localDataSize = 0;

    records[2].localData = hitData;
    records[2].groupIndex = 2;
    records[2].localDataSize = sizeof(hitData);

    PalShaderBindingTableCreateInfo createInfo = {0};
    createInfo.records = records;
    createInfo.rayTracingPipeline = pipeline;
    createInfo.recordCount = 3;
    createInfo.reserved = 0;

    PalShaderBindingTable* sbt = nullptr;
    PalResult result = palCreateShaderBindingTable(env->device, &createInfo, &sbt);
    if (result != PAL_RESULT_SUCCESS || !sbt) {
        logResultError("Failed to create shader binding table", result);
        destroyTestRayTracingPipeline(layout, rayTracingShader, pipeline);
        return PAL_FALSE;
    }

    // update record payloads
    raygenData[0] = 5.0f;
    hitData[0] = 99;

    PalShaderBindingTableRecordInfo updates[2] = {0};
    updates[0].localData = raygenData;
    updates[0].groupIndex = 0;
    updates[0].localDataSize = sizeof(raygenData);

    updates[1].localData = hitData;
    updates[1].groupIndex = 2;
    updates[1].localDataSize = sizeof(hitData);

    palUpdateShaderBindingTable(sbt, 2, updates);

    palDestroyShaderBindingTable(sbt);
    destroyTestRayTracingPipeline(layout, rayTracingShader, pipeline);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalPipelineLayout* layout = nullptr;
    PalShader* rayTracingShader = nullptr;
    PalPipeline* pipeline = nullptr;

    if (!createTestRayTracingPipeline(env, &layout, &rayTracingShader, &pipeline)) {
        return PAL_FALSE;
    }

    PalShaderBindingTableRecordInfo records[3] = {0};
    records[0].groupIndex = 0;
    records[1].groupIndex = 1;
    records[2].groupIndex = 2;

    PalShaderBindingTableCreateInfo createInfo = {0};
    createInfo.records = records;
    createInfo.rayTracingPipeline = pipeline;
    createInfo.recordCount = 3;
    createInfo.reserved = 0;

    PalShaderBindingTable* sbt = nullptr;

    PalResult result = palCreateShaderBindingTable(nullptr, &createInfo, &sbt);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateShaderBindingTable");
        destroyTestRayTracingPipeline(layout, rayTracingShader, pipeline);
        return PAL_FALSE;
    }

    result = palCreateShaderBindingTable(env->device, nullptr, &sbt);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateShaderBindingTable");
        destroyTestRayTracingPipeline(layout, rayTracingShader, pipeline);
        return PAL_FALSE;
    }

    result = palCreateShaderBindingTable(env->device, &createInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr sbt output");
        destroyTestRayTracingPipeline(layout, rayTracingShader, pipeline);
        return PAL_FALSE;
    }

    // missing rayTracingPipeline
    createInfo.rayTracingPipeline = nullptr;
    result = palCreateShaderBindingTable(env->device, &createInfo, &sbt);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr rayTracingPipeline");
        destroyTestRayTracingPipeline(layout, rayTracingShader, pipeline);
        return PAL_FALSE;
    }
    createInfo.rayTracingPipeline = pipeline;

    // missing records
    createInfo.records = nullptr;
    result = palCreateShaderBindingTable(env->device, &createInfo, &sbt);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr records");
        destroyTestRayTracingPipeline(layout, rayTracingShader, pipeline);
        return PAL_FALSE;
    }
    createInfo.records = records;

    destroyTestRayTracingPipeline(layout, rayTracingShader, pipeline);
    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running sbt test...");

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = PAL_ADAPTER_FEATURE_RAY_TRACING | PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS,
        .preferredQueueType = PAL_QUEUE_TYPE_GRAPHICS,
        .createCommandResources = PAL_FALSE,
        .enableDebugging = PAL_FALSE,
    };

    GraphicsTestEnv env = {0};
    if (!createGraphicsTestEnv(&createInfo, &env)) {
        return -1;
    }

    if (!env.supported) {
        return 0;
    }

    int ret = 0;

    if (!testCreateUpdateAndDestroySBT(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testInvalidArguments(&env)) {
        ret = -1;
        goto cleanup;
    }

cleanup:
    destroyGraphicsTestEnv(&env);
    return ret;
}