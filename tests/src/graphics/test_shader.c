#include "helper.h"

typedef struct ShaderFileConfig {
    const char* spvPath;
    const char* dxilPath;
    PalAdapterFeatures requiredFeature;
    uint32_t entryCount;
    PalShaderEntryInfo entries[3];
} ShaderFileConfig;

typedef struct ExpectedShaderReflection {
    const char* spvPath;
    const char* dxilPath;
    const char* entryName;
    PalShaderStage stage;
    uint32_t expectedBindingCount;
    const PalShaderBindingInfo* expectedBindings;
    uint32_t expectedInputCount;
    const PalShaderVariable* expectedInputs;
    uint32_t expectedOutputCount;
    const PalShaderVariable* expectedOutputs;
    uint32_t expectedPushOffset;
    uint32_t expectedPushSize;
    uint32_t expectedLocalSize[3];
} ExpectedShaderReflection;

static const ShaderFileConfig s_ShaderConfigs[] = {
    {
        .spvPath = "shaders/spirv/compute.spv",
        .dxilPath = "shaders/dxil/compute.dxil",
        .requiredFeature = PAL_ADAPTER_FEATURE_NONE,
        .entryCount = 1,
        .entries[0] =
            {
                .entryName = "main",
                .patchControlPoints = 0,
                .stage = PAL_SHADER_STAGE_COMPUTE,
            },
    },
    {
        .spvPath = "shaders/spirv/triangle.vert.spv",
        .dxilPath = "shaders/dxil/triangle.vert.dxil",
        .requiredFeature = PAL_ADAPTER_FEATURE_NONE,
        .entryCount = 1,
        .entries[0] =
            {
                .entryName = "main",
                .patchControlPoints = 0,
                .stage = PAL_SHADER_STAGE_VERTEX,
            },
    },
    {
        .spvPath = "shaders/spirv/triangle.frag.spv",
        .dxilPath = "shaders/dxil/triangle.frag.dxil",
        .requiredFeature = PAL_ADAPTER_FEATURE_NONE,
        .entryCount = 1,
        .entries[0] =
            {
                .entryName = "main",
                .patchControlPoints = 0,
                .stage = PAL_SHADER_STAGE_FRAGMENT,
            },
    },
    {
        .spvPath = "shaders/spirv/ray_tracing.spv",
        .dxilPath = "shaders/dxil/ray_tracing.dxil",
        .requiredFeature = PAL_ADAPTER_FEATURE_RAY_TRACING,
        .entryCount = 3,
        .entries[0] =
            {
                .entryName = "raygenMain",
                .patchControlPoints = 0,
                .stage = PAL_SHADER_STAGE_RAYGEN,
            },
        .entries[1] =
            {
                .entryName = "missMain",
                .patchControlPoints = 0,
                .stage = PAL_SHADER_STAGE_MISS,
            },
        .entries[2] =
            {
                .entryName = "closestHitMain",
                .patchControlPoints = 0,
                .stage = PAL_SHADER_STAGE_CLOSEST_HIT,
            },
    },
};

static const PalShaderBindingInfo s_ExpectedVsBindings[] = {
    {
        .set = 0,
        .binding = 0,
        .type = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .blockSize = 76,
    },
    {
        .set = 1,
        .binding = 0,
        .type = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .descriptorCount = 1,
        .blockSize = 0,
    },
};

static const PalShaderVariable s_ExpectedVsInputs[] = {
    {
        .location = 0,
        .type = PAL_VERTEX_TYPE_FLOAT3,
    },
    {
        .location = 1,
        .type = PAL_VERTEX_TYPE_FLOAT2,
    },
    {
        .location = 2,
        .type = PAL_VERTEX_TYPE_UINT32,
    },
};

static const PalShaderVariable s_ExpectedVsOutputs[] = {
    {
        .location = 0,
        .type = PAL_VERTEX_TYPE_FLOAT2,
    },
    {
        .location = 1,
        .type = PAL_VERTEX_TYPE_UINT32,
    },
};

static const PalShaderBindingInfo s_ExpectedPsBindings[] = {
    {
        .set = 0,
        .binding = 1,
        .type = PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
        .descriptorCount = 4,
        .blockSize = 0,
    },
    {
        .set = 0,
        .binding = 2,
        .type = PAL_DESCRIPTOR_TYPE_SAMPLER,
        .descriptorCount = 1,
        .blockSize = 0,
    },
};

static const PalShaderVariable s_ExpectedPsInputs[] = {
    {
        .location = 0,
        .type = PAL_VERTEX_TYPE_FLOAT2,
    },
    {
        .location = 1,
        .type = PAL_VERTEX_TYPE_UINT32,
    },
};

static const PalShaderVariable s_ExpectedPsOutputs[] = {
    {
        .location = 0,
        .type = PAL_VERTEX_TYPE_FLOAT4,
    },
};

static const PalShaderBindingInfo s_ExpectedCsBindings[] = {
    {
        .set = 0,
        .binding = 0,
        .type = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .blockSize = 76,
    },
    {
        .set = 1,
        .binding = 1,
        .type = PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE,
        .descriptorCount = 1,
        .blockSize = 0,
    },
};

static const PalShaderBindingInfo s_ExpectedRayGenBindings[] = {
    {
        .set = 0,
        .binding = 0,
        .type = PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE,
        .descriptorCount = 1,
        .blockSize = 0,
    },
    {
        .set = 0,
        .binding = 1,
        .type = PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE,
        .descriptorCount = 1,
        .blockSize = 0,
    },
};

static const PalShaderBindingInfo s_ExpectedMissBindings[] = {
    {
        .set = 0,
        .binding = 2,
        .type = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .blockSize = 16,
    },
};

static const PalShaderBindingInfo s_ExpectedClosestHitBindings[] = {
    {
        .set = 1,
        .binding = 0,
        .type = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .descriptorCount = 1,
        .blockSize = 0,
    },
};

static const ExpectedShaderReflection s_ExpectedReflections[] = {
    {
        .spvPath = "shaders/spirv/vertex_reflection.spv",
        .dxilPath = "shaders/dxil/vertex_reflection.dxil",
        .entryName = "vertexMain",
        .stage = PAL_SHADER_STAGE_VERTEX,
        .expectedBindingCount = 2,
        .expectedBindings = s_ExpectedVsBindings,
        .expectedInputCount = 3,
        .expectedInputs = s_ExpectedVsInputs,
        .expectedOutputCount = 2,
        .expectedOutputs = s_ExpectedVsOutputs,
        .expectedPushOffset = 0,
        .expectedPushSize = 68,
        .expectedLocalSize = {0, 0, 0},
    },
    {
        .spvPath = "shaders/spirv/fragment_reflection.spv",
        .dxilPath = "shaders/dxil/fragment_reflection.dxil",
        .entryName = "fragmentMain",
        .stage = PAL_SHADER_STAGE_FRAGMENT,
        .expectedBindingCount = 2,
        .expectedBindings = s_ExpectedPsBindings,
        .expectedInputCount = 2,
        .expectedInputs = s_ExpectedPsInputs,
        .expectedOutputCount = 1,
        .expectedOutputs = s_ExpectedPsOutputs,
        .expectedPushOffset = 0,
        .expectedPushSize = 0,
        .expectedLocalSize = {0, 0, 0},
    },
    {
        .spvPath = "shaders/spirv/compute_reflection.spv",
        .dxilPath = "shaders/dxil/compute_reflection.dxil",
        .entryName = "computeMain",
        .stage = PAL_SHADER_STAGE_COMPUTE,
        .expectedBindingCount = 2,
        .expectedBindings = s_ExpectedCsBindings,
        .expectedInputCount = 0,
        .expectedInputs = nullptr,
        .expectedOutputCount = 0,
        .expectedOutputs = nullptr,
        .expectedPushOffset = 0,
        .expectedPushSize = 0,
        .expectedLocalSize = {8, 8, 1},
    },
    {
        .spvPath = "shaders/spirv/ray_tracing_reflection.spv",
        .dxilPath = "shaders/dxil/ray_tracing_reflection.dxil",
        .entryName = "rayGenMain",
        .stage = PAL_SHADER_STAGE_RAYGEN,
        .expectedBindingCount = 2,
        .expectedBindings = s_ExpectedRayGenBindings,
        .expectedInputCount = 0,
        .expectedInputs = nullptr,
        .expectedOutputCount = 0,
        .expectedOutputs = nullptr,
        .expectedPushOffset = 0,
        .expectedPushSize = 0,
        .expectedLocalSize = {0, 0, 0},
    },
    {
        .spvPath = "shaders/spirv/ray_tracing_reflection.spv",
        .dxilPath = "shaders/dxil/ray_tracing_reflection.dxil",
        .entryName = "missMain",
        .stage = PAL_SHADER_STAGE_MISS,
        .expectedBindingCount = 1,
        .expectedBindings = s_ExpectedMissBindings,
        .expectedInputCount = 0,
        .expectedInputs = nullptr,
        .expectedOutputCount = 0,
        .expectedOutputs = nullptr,
        .expectedPushOffset = 0,
        .expectedPushSize = 0,
        .expectedLocalSize = {0, 0, 0},
    },
    {
        .spvPath = "shaders/spirv/ray_tracing_reflection.spv",
        .dxilPath = "shaders/dxil/ray_tracing_reflection.dxil",
        .entryName = "closestHitMain",
        .stage = PAL_SHADER_STAGE_CLOSEST_HIT,
        .expectedBindingCount = 1,
        .expectedBindings = s_ExpectedClosestHitBindings,
        .expectedInputCount = 0,
        .expectedInputs = nullptr,
        .expectedOutputCount = 0,
        .expectedOutputs = nullptr,
        .expectedPushOffset = 0,
        .expectedPushSize = 0,
        .expectedLocalSize = {0, 0, 0},
    },
};

static const char* getShaderPathForAdapter(
    PalShaderFormats supportedFormats,
    const ShaderFileConfig* config)
{
    if (supportedFormats & PAL_SHADER_FORMAT_SPIRV) {
        return config->spvPath;
    }

    if (supportedFormats & PAL_SHADER_FORMAT_DXIL) {
        return config->dxilPath;
    }

    return nullptr;
}

static PalBool matchReflectedBinding(
    const PalShaderBindingInfo* bindings,
    uint32_t count,
    const PalShaderBindingInfo* expected)
{
    for (uint32_t i = 0; i < count; i++) {
        if (bindings[i].set == expected->set && bindings[i].binding == expected->binding) {
            return (bindings[i].type == expected->type && bindings[i].descriptorCount == expected->descriptorCount &&
                    bindings[i].blockSize == expected->blockSize)
                       ? PAL_TRUE
                       : PAL_FALSE;
        }
    }
    return PAL_FALSE;
}

static PalBool matchReflectedVariable(
    const PalShaderVariable* vars,
    uint32_t count,
    const PalShaderVariable* expected)
{
    for (uint32_t i = 0; i < count; i++) {
        if (vars[i].location == expected->location) {
            return (vars[i].type == expected->type) ? PAL_TRUE : PAL_FALSE;
        }
    }
    return PAL_FALSE;
}

static PalBool testCreateAndDestroyShaders(GraphicsTestEnv* env)
{
    PalAdapterInfo adapterInfo = {0};
    palGetAdapterInfo(env->adapter, &adapterInfo);

    PalAdapterFeatures enabledFeatures = palGetAdapterFeatures(env->adapter);
    const uint32_t configCount = sizeof(s_ShaderConfigs) / sizeof(s_ShaderConfigs[0]);

    for (uint32_t i = 0; i < configCount; i++) {
        const ShaderFileConfig* config = &s_ShaderConfigs[i];

        if ((enabledFeatures & config->requiredFeature) != config->requiredFeature) {
            continue;
        }

        const char* path = getShaderPathForAdapter(adapterInfo.shaderFormats, config);
        if (!path) {
            continue;
        }

        uint32_t codeSize = 0;
        void* code = loadTestShaderFile(path, &codeSize);
        if (!code) {
            return PAL_FALSE;
        }

        PalShaderEntryInfo entries[3] = {0};
        for (uint32_t e = 0; e < config->entryCount; e++) {
            entries[e] = config->entries[e];
        }

        PalShaderCreateInfo createInfo = {0};
        createInfo.code = code;
        createInfo.entries = entries;
        createInfo.codeSize = codeSize;
        createInfo.entryCount = config->entryCount;

        PalShader* shader = nullptr;
        PalResult result = palCreateShader(env->device, &createInfo, &shader);
        palFree(nullptr, code);

        if (result != PAL_RESULT_SUCCESS || !shader) {
            palLog(nullptr, "Failed to create shader from %s", path);
            logResultError("palCreateShader failed", result);
            return PAL_FALSE;
        }

        palDestroyShader(shader);
    }

    return PAL_TRUE;
}

static PalBool testUnsupportedStageRejected(GraphicsTestEnv* env)
{
    PalAdapterInfo adapterInfo = {0};
    palGetAdapterInfo(env->adapter, &adapterInfo);

    PalAdapterFeatures supportedFeatures = palGetAdapterFeatures(env->adapter);

    // find an optional stage whose required adapter feature is NOT supported on this adapter
    PalShaderStage unsupportedStage = PAL_SHADER_STAGE_UNDEFINED;
    if (!(supportedFeatures & PAL_ADAPTER_FEATURE_MESH_SHADER)) {
        unsupportedStage = PAL_SHADER_STAGE_MESH;

    } else if (!(supportedFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        unsupportedStage = PAL_SHADER_STAGE_RAYGEN;

    } else if (!(supportedFeatures & PAL_ADAPTER_FEATURE_GEOMETRY_SHADER)) {
        unsupportedStage = PAL_SHADER_STAGE_GEOMETRY;

    } else if (!(supportedFeatures & PAL_ADAPTER_FEATURE_TESSELLATION_SHADER)) {
        unsupportedStage = PAL_SHADER_STAGE_TESSELLATION_CONTROL;
    }

    if (unsupportedStage == PAL_SHADER_STAGE_UNDEFINED) {
        return PAL_TRUE;
    }

    const char* basePath = getShaderPathForAdapter(adapterInfo.shaderFormats, &s_ShaderConfigs[0]);
    if (!basePath) {
        return PAL_TRUE;
    }

    uint32_t codeSize = 0;
    void* code = loadTestShaderFile(basePath, &codeSize);
    if (!code) {
        return PAL_FALSE;
    }

    PalShaderEntryInfo entry = {0};
    entry.entryName = "main";
    entry.stage = unsupportedStage;
    entry.patchControlPoints = 0;

    PalShaderCreateInfo createInfo = {0};
    createInfo.code = code;
    createInfo.entries = &entry;
    createInfo.codeSize = codeSize;
    createInfo.entryCount = 1;

    PalShader* shader = nullptr;
    PalResult result = palCreateShader(env->device, &createInfo, &shader);
    palFree(nullptr, code);

    if (palGetResultCode(result) != PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED) {
        palLog(
            nullptr,
            "Expected PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED for unsupported shader stage %u",
            unsupportedStage);

        if (shader) {
            palDestroyShader(shader);
        }
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testMeshShaderCapabilities(GraphicsTestEnv* env)
{
    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);
    if (!(features & PAL_ADAPTER_FEATURE_MESH_SHADER)) {
        return PAL_TRUE;
    }

    PalMeshShaderCapabilities caps = {0};
    palQueryMeshShaderCapabilities(env->device, &caps);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    const uint32_t dummyCode[4] = {0};

    PalShaderEntryInfo entry = {0};
    entry.entryName = "main";
    entry.stage = PAL_SHADER_STAGE_COMPUTE;
    entry.patchControlPoints = 0;

    PalShaderCreateInfo createInfo = {0};
    createInfo.code = dummyCode;
    createInfo.entries = &entry;
    createInfo.codeSize = sizeof(dummyCode);
    createInfo.entryCount = 1;

    PalShader* shader = nullptr;

    PalResult result = palCreateShader(nullptr, &createInfo, &shader);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateShader");
        return PAL_FALSE;
    }

    result = palCreateShader(env->device, nullptr, &shader);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateShader");
        return PAL_FALSE;
    }

    result = palCreateShader(env->device, &createInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr shader output");
        return PAL_FALSE;
    }

    // missing code
    createInfo.code = nullptr;
    result = palCreateShader(env->device, &createInfo, &shader);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr code");
        return PAL_FALSE;
    }
    createInfo.code = dummyCode;

    // zero codeSize
    createInfo.codeSize = 0;
    result = palCreateShader(env->device, &createInfo, &shader);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for zero codeSize");
        return PAL_FALSE;
    }
    createInfo.codeSize = sizeof(dummyCode);

    // zero entryCount or nullptr entries
    createInfo.entryCount = 0;
    result = palCreateShader(env->device, &createInfo, &shader);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for zero entryCount");
        return PAL_FALSE;
    }
    createInfo.entryCount = 1;

    // undefined shader stage
    entry.stage = PAL_SHADER_STAGE_UNDEFINED;
    result = palCreateShader(env->device, &createInfo, &shader);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for PAL_SHADER_STAGE_UNDEFINED");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testShaderReflection(GraphicsTestEnv* env)
{
    if (palHasBuiltinShaderReflector(PAL_SHADER_FORMAT_UNKNOWN) ||
        palHasBuiltinShaderReflector(PAL_SHADER_FORMAT_SPIRV | PAL_SHADER_FORMAT_DXIL)) {
        palLog(nullptr, "Expected PAL_FALSE for 0 or multiple shader format bits");
        return PAL_FALSE;
    }

    PalAdapterInfo adapterInfo = {0};
    palGetAdapterInfo(env->adapter, &adapterInfo);

    const PalShaderFormats supportedFormats = adapterInfo.shaderFormats &
                                              (PAL_SHADER_FORMAT_SPIRV | PAL_SHADER_FORMAT_DXIL);
    if (supportedFormats == 0) {
        return PAL_TRUE;
    }

    const uint32_t testCount = sizeof(s_ExpectedReflections) / sizeof(s_ExpectedReflections[0]);
    for (uint32_t i = 0; i < testCount; i++) {
        const ExpectedShaderReflection* expected = &s_ExpectedReflections[i];

        const char* path = (supportedFormats & PAL_SHADER_FORMAT_SPIRV) ? expected->spvPath : expected->dxilPath;
        if (!path) {
            continue;
        }

        uint32_t codeSize = 0;
        void* code = loadTestShaderFile(path, &codeSize);
        if (!code) {
            return PAL_FALSE;
        }

        PalShaderReflectionInfo info = {0};
        PalResult result = palReflectShader(env->adapter, code, codeSize, expected->entryName, expected->stage, &info);

        if (result != PAL_RESULT_SUCCESS) {
            palFree(nullptr, code);
            palLog(nullptr, "Pass 1 palReflectShader failed for %s", path);
            logResultError("palReflectShader failed", result);
            return PAL_FALSE;
        }

        if (info.bindingCount != expected->expectedBindingCount || info.inputCount != expected->expectedInputCount ||
            info.outputCount != expected->expectedOutputCount ||
            info.pushConstantOffset != expected->expectedPushOffset ||
            info.pushConstantSize != expected->expectedPushSize ||
            info.localSize[0] != expected->expectedLocalSize[0] ||
            info.localSize[1] != expected->expectedLocalSize[1] ||
            info.localSize[2] != expected->expectedLocalSize[2]) {
            palFree(nullptr, code);
            palLog(nullptr, "Reflection scalar/count mismatch for %s", path);
            return PAL_FALSE;
        }

        if (info.bindingCount > 0) {
            info.bindings = (PalShaderBindingInfo*)
                palAllocate(nullptr, sizeof(PalShaderBindingInfo) * info.bindingCount, 0);
        }

        if (info.inputCount > 0) {
            info.inputs = (PalShaderVariable*)palAllocate(nullptr, sizeof(PalShaderVariable) * info.inputCount, 0);
        }

        if (info.outputCount > 0) {
            info.outputs = (PalShaderVariable*)palAllocate(nullptr, sizeof(PalShaderVariable) * info.outputCount, 0);
        }

        result = palReflectShader(env->adapter, code, codeSize, expected->entryName, expected->stage, &info);
        palFree(nullptr, code);

        PalBool passed = (result == PAL_RESULT_SUCCESS) ? PAL_TRUE : PAL_FALSE;
        if (!passed) {
            palLog(nullptr, "Pass 2 palReflectShader failed for %s", path);
            logResultError("palReflectShader failed", result);
        }

        for (uint32_t b = 0; passed && b < expected->expectedBindingCount; b++) {
            if (!matchReflectedBinding(info.bindings, info.bindingCount, &expected->expectedBindings[b])) {
                palLog(
                    nullptr,
                    "Binding mismatch in %s (set=%u, binding=%u)",
                    path,
                    expected->expectedBindings[b].set,
                    expected->expectedBindings[b].binding);
                passed = PAL_FALSE;
            }
        }

        for (uint32_t inIdx = 0; passed && inIdx < expected->expectedInputCount; inIdx++) {
            if (!matchReflectedVariable(info.inputs, info.inputCount, &expected->expectedInputs[inIdx])) {
                palLog(nullptr, "Input mismatch in %s (location=%u)", path, expected->expectedInputs[inIdx].location);
                passed = PAL_FALSE;
            }
        }

        for (uint32_t outIdx = 0; passed && outIdx < expected->expectedOutputCount; outIdx++) {
            if (!matchReflectedVariable(info.outputs, info.outputCount, &expected->expectedOutputs[outIdx])) {
                palLog(
                    nullptr,
                    "Output mismatch in %s (location=%u)",
                    path,
                    expected->expectedOutputs[outIdx].location);
                passed = PAL_FALSE;
            }
        }

        palFree(nullptr, info.bindings);
        palFree(nullptr, info.inputs);
        palFree(nullptr, info.outputs);

        if (!passed) {
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running shader test...");

    const PalAdapterFeatures desiredFeatures = PAL_ADAPTER_FEATURE_RAY_TRACING | PAL_ADAPTER_FEATURE_MESH_SHADER;

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = 0,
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

    PalAdapterFeatures supportedFeatures = palGetAdapterFeatures(env.adapter) & desiredFeatures;
    if (supportedFeatures != 0) {
        destroyGraphicsTestEnv(&env);

        createInfo.requiredFeatures = supportedFeatures;
        if (!createGraphicsTestEnv(&createInfo, &env)) {
            return -1;
        }

        if (!env.supported) {
            return 0;
        }
    }

    int ret = 0;

    if (!testCreateAndDestroyShaders(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testUnsupportedStageRejected(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testMeshShaderCapabilities(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testInvalidArguments(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testShaderReflection(&env)) {
        ret = -1;
        goto cleanup;
    }

cleanup:
    destroyGraphicsTestEnv(&env);
    return ret;
}