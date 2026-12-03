#include "helper.h"

typedef struct ShaderFileConfig {
    const char* spvPath;
    const char* dxilPath;
    const char* entryName;
    PalShaderStage stage;
    PalAdapterFeatures requiredFeature;
} ShaderFileConfig;

static const ShaderFileConfig s_ShaderConfigs[] = {
    {
        .spvPath = "shaders/compute.spv",
        .dxilPath = "shaders/compute.dxil",
        .entryName = "main",
        .stage = PAL_SHADER_STAGE_COMPUTE,
        .requiredFeature = PAL_ADAPTER_FEATURE_NONE,
    },
    {
        .spvPath = "shaders/triangle.vert.spv",
        .dxilPath = "shaders/triangle.vert.dxil",
        .entryName = "main",
        .stage = PAL_SHADER_STAGE_VERTEX,
        .requiredFeature = PAL_ADAPTER_FEATURE_NONE,
    },
    {
        .spvPath = "shaders/triangle.frag.spv",
        .dxilPath = "shaders/triangle.frag.dxil",
        .entryName = "main",
        .stage = PAL_SHADER_STAGE_FRAGMENT,
        .requiredFeature = PAL_ADAPTER_FEATURE_NONE,
    },
    {
        .spvPath = "shaders/raygen.spv",
        .dxilPath = "shaders/raygen.dxil",
        .entryName = "main",
        .stage = PAL_SHADER_STAGE_RAYGEN,
        .requiredFeature = PAL_ADAPTER_FEATURE_RAY_TRACING,
    },
    {
        .spvPath = "shaders/miss.spv",
        .dxilPath = "shaders/miss.dxil",
        .entryName = "main",
        .stage = PAL_SHADER_STAGE_MISS,
        .requiredFeature = PAL_ADAPTER_FEATURE_RAY_TRACING,
    },
    {
        .spvPath = "shaders/closesthit.spv",
        .dxilPath = "shaders/closesthit.dxil",
        .entryName = "main",
        .stage = PAL_SHADER_STAGE_CLOSEST_HIT,
        .requiredFeature = PAL_ADAPTER_FEATURE_RAY_TRACING,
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

        PalShaderEntryInfo entry = {0};
        entry.entryName = config->entryName;
        entry.stage = config->stage;
        entry.patchControlPoints = 0;

        PalShaderCreateInfo createInfo = {0};
        createInfo.code = code;
        createInfo.entries = &entry;
        createInfo.codeSize = codeSize;
        createInfo.entryCount = 1;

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

    // entry name exceeding PAL_SHADER_ENTRY_NAME_SIZE (32 bytes including null terminator)
    char longEntryName[PAL_SHADER_ENTRY_NAME_SIZE + 8];
    memset(longEntryName, 'a', sizeof(longEntryName) - 1);
    longEntryName[sizeof(longEntryName) - 1] = '\0';

    entry.entryName = longEntryName;
    result = palCreateShader(env->device, &createInfo, &shader);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for entryName exceeding PAL_SHADER_ENTRY_NAME_SIZE");
        return PAL_FALSE;
    }
    entry.entryName = "main";

    // undefined shader stage
    entry.stage = PAL_SHADER_STAGE_UNDEFINED;
    result = palCreateShader(env->device, &createInfo, &shader);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for PAL_SHADER_STAGE_UNDEFINED");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running shader test...");

    const PalAdapterFeatures desiredFeatures = PAL_ADAPTER_FEATURE_RAY_TRACING | PAL_ADAPTER_FEATURE_MESH_SHADER;

    GraphicsTestEnv env;
    if (!createGraphicsTestEnv(0, PAL_QUEUE_TYPE_GRAPHICS, PAL_FALSE, PAL_FALSE, &env)) {
        return -1;
    }

    if (!env.supported) {
        return 0;
    }

    PalAdapterFeatures supportedFeatures = palGetAdapterFeatures(env.adapter) & desiredFeatures;
    if (supportedFeatures != 0) {
        destroyGraphicsTestEnv(&env);
        if (!createGraphicsTestEnv(supportedFeatures, PAL_QUEUE_TYPE_GRAPHICS, PAL_FALSE, PAL_FALSE, &env)) {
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

cleanup:
    destroyGraphicsTestEnv(&env);
    return ret;
}