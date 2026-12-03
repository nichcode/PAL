#include "helper.h"

static PalBool createTestRayTracingPipeline(
    GraphicsTestEnv* env,
    PalPipelineLayout** outLayout,
    PalShader** outShaders,
    PalPipeline** pipeline)
{
    *outLayout = nullptr;
    *pipeline = nullptr;
    outShaders[0] = nullptr;
    outShaders[1] = nullptr;
    outShaders[2] = nullptr;

    PalAdapterInfo adapterInfo = {0};
    palGetAdapterInfo(env->adapter, &adapterInfo);

    const char* raygenPath = nullptr;
    const char* missPath = nullptr;
    const char* closestHitPath = nullptr;

    if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_SPIRV) {
        raygenPath = "shaders/raygen.spv";
        missPath = "shaders/miss.spv";
        closestHitPath = "shaders/closesthit.spv";

    } else if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_DXIL) {
        raygenPath = "shaders/raygen.dxil";
        missPath = "shaders/miss.dxil";
        closestHitPath = "shaders/closesthit.dxil";

    } else {
        return PAL_FALSE;
    }

    PalPipelineLayoutCreateInfo layoutInfo = {0};
    PalResult result = palCreatePipelineLayout(env->device, &layoutInfo, outLayout);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create pipeline layout for SBT test", result);
        return PAL_FALSE;
    }

    if (!createTestShaderFromFile(env->device, raygenPath, "main", PAL_SHADER_STAGE_RAYGEN, &outShaders[0])) {
        palDestroyPipelineLayout(*outLayout);
        *outLayout = nullptr;
        return PAL_FALSE;
    }

    if (!createTestShaderFromFile(env->device, missPath, "main", PAL_SHADER_STAGE_MISS, &outShaders[1])) {
        palDestroyShader(outShaders[0]);
        palDestroyPipelineLayout(*outLayout);
        outShaders[0] = nullptr;
        *outLayout = nullptr;
        return PAL_FALSE;
    }

    if (!createTestShaderFromFile(env->device, closestHitPath, "main", PAL_SHADER_STAGE_CLOSEST_HIT, &outShaders[2])) {
        palDestroyShader(outShaders[1]);
        palDestroyShader(outShaders[0]);
        palDestroyPipelineLayout(*outLayout);
        outShaders[1] = nullptr;
        outShaders[0] = nullptr;
        *outLayout = nullptr;
        return PAL_FALSE;
    }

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
    groups[1].generalShaderIndex = 1;
    groups[1].generalShaderEntryIndex = 0;
    groups[1].closestHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[1].anyHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[1].intersectionShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[1].maxDataSize = 0;

    // group 2: Triangles Hit Group
    groups[2].type = PAL_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT;
    groups[2].generalShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[2].closestHitShaderIndex = 2;
    groups[2].closestHitShaderEntryIndex = 0;
    groups[2].anyHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[2].intersectionShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[2].maxDataSize = 16;

    PalRayTracingCapabilities rtCaps = {0};
    palQueryRayTracingCapabilities(env->device, &rtCaps);

    PalRayTracingPipelineCreateInfo rtInfo = {0};
    rtInfo.pipelineLayout = *outLayout;
    rtInfo.shaderGroups = groups;
    rtInfo.shaders = outShaders;
    rtInfo.shaderGroupCount = 3;
    rtInfo.shaderCount = 3;
    rtInfo.maxRecursionDepth = (rtCaps.maxRecursionDepth > 0) ? 1 : 0;
    rtInfo.maxAttributeSize = (rtCaps.maxHitAttributeSize >= 8) ? 8 : rtCaps.maxHitAttributeSize;
    rtInfo.maxPayloadSize = (rtCaps.maxPayloadSize >= 16) ? 16 : rtCaps.maxPayloadSize;
    rtInfo.reserved = 0;

    result = palCreateRayTracingPipeline(env->device, &rtInfo, pipeline);
    if (result != PAL_RESULT_SUCCESS || !*pipeline) {
        logResultError("Failed to create ray tracing pipeline for SBT test", result);
        palDestroyShader(outShaders[2]);
        palDestroyShader(outShaders[1]);
        palDestroyShader(outShaders[0]);
        palDestroyPipelineLayout(*outLayout);
        outShaders[2] = nullptr;
        outShaders[1] = nullptr;
        outShaders[0] = nullptr;
        *outLayout = nullptr;
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static void destroyTestRayTracingPipeline(
    PalPipelineLayout* layout,
    PalShader** shaders,
    PalPipeline* pipeline)
{
    if (pipeline) {
        palDestroyPipeline(pipeline);
    }

    for (uint32_t i = 0; i < 3; i++) {
        if (shaders[i]) {
            palDestroyShader(shaders[i]);
        }
    }

    if (layout) {
        palDestroyPipelineLayout(layout);
    }
}

static PalBool testCreateUpdateAndDestroySBT(GraphicsTestEnv* env)
{
    PalPipelineLayout* layout = nullptr;
    PalShader* shaders[3] = {0};
    PalPipeline* pipeline = nullptr;

    if (!createTestRayTracingPipeline(env, &layout, shaders, &pipeline)) {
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
        destroyTestRayTracingPipeline(layout, shaders, pipeline);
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
    destroyTestRayTracingPipeline(layout, shaders, pipeline);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalPipelineLayout* layout = nullptr;
    PalShader* shaders[3] = {0};
    PalPipeline* pipeline = nullptr;

    if (!createTestRayTracingPipeline(env, &layout, shaders, &pipeline)) {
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
        destroyTestRayTracingPipeline(layout, shaders, pipeline);
        return PAL_FALSE;
    }

    result = palCreateShaderBindingTable(env->device, nullptr, &sbt);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateShaderBindingTable");
        destroyTestRayTracingPipeline(layout, shaders, pipeline);
        return PAL_FALSE;
    }

    result = palCreateShaderBindingTable(env->device, &createInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr sbt output");
        destroyTestRayTracingPipeline(layout, shaders, pipeline);
        return PAL_FALSE;
    }

    // missing rayTracingPipeline
    createInfo.rayTracingPipeline = nullptr;
    result = palCreateShaderBindingTable(env->device, &createInfo, &sbt);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr rayTracingPipeline");
        destroyTestRayTracingPipeline(layout, shaders, pipeline);
        return PAL_FALSE;
    }
    createInfo.rayTracingPipeline = pipeline;

    // missing records
    createInfo.records = nullptr;
    result = palCreateShaderBindingTable(env->device, &createInfo, &sbt);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr records");
        destroyTestRayTracingPipeline(layout, shaders, pipeline);
        return PAL_FALSE;
    }
    createInfo.records = records;

    // mismatched recordCount (pipeline has 3 shader groups)
    createInfo.recordCount = 2;
    result = palCreateShaderBindingTable(env->device, &createInfo, &sbt);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for mismatched recordCount");
        destroyTestRayTracingPipeline(layout, shaders, pipeline);
        return PAL_FALSE;
    }
    createInfo.recordCount = 3;

    // non-zero reserved field
    createInfo.reserved = 1;
    result = palCreateShaderBindingTable(env->device, &createInfo, &sbt);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for non-zero reserved field");
        destroyTestRayTracingPipeline(layout, shaders, pipeline);
        return PAL_FALSE;
    }

    destroyTestRayTracingPipeline(layout, shaders, pipeline);
    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running sbt test...");

    GraphicsTestEnv env;
    if (!createGraphicsTestEnv(PAL_ADAPTER_FEATURE_RAY_TRACING, PAL_QUEUE_TYPE_GRAPHICS, PAL_FALSE, PAL_FALSE, &env)) {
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