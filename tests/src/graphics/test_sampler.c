#include "helper.h"

static PalBool testCreateAndDestroySampler(GraphicsTestEnv* env)
{
    PalSamplerCreateInfo createInfo = {0};
    createInfo.enableCompare = PAL_FALSE;
    createInfo.enableAnisotropy = PAL_FALSE;
    createInfo.mipLodBias = 0.0f;
    createInfo.minLod = 0.0f;
    createInfo.maxLod = 1.0f;
    createInfo.maxAnisotropy = 1.0f;
    createInfo.minFilterMode = PAL_FILTER_MODE_LINEAR;
    createInfo.magFilterMode = PAL_FILTER_MODE_LINEAR;
    createInfo.mipmapMode = PAL_SAMPLER_MIPMAP_MODE_LINEAR;
    createInfo.addressModeU = PAL_SAMPLER_ADDRESS_MODE_REPEAT;
    createInfo.addressModeV = PAL_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    createInfo.addressModeW = PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    createInfo.compareOp = PAL_COMPARE_OP_ALWAYS;
    createInfo.borderColor = PAL_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;

    PalSampler* sampler = nullptr;
    PalResult result = palCreateSampler(env->device, &createInfo, &sampler);
    if (result != PAL_RESULT_SUCCESS || !sampler) {
        logResultError("Failed to create basic sampler", result);
        return PAL_FALSE;
    }

    palDestroySampler(sampler);
    return PAL_TRUE;
}

static PalBool testCompareAndBorderColorModes(GraphicsTestEnv* env)
{
    const PalBorderColor borderColors[] = {
        PAL_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK,
        PAL_BORDER_COLOR_INT_TRANSPARENT_BLACK,
        PAL_BORDER_COLOR_FLOAT_OPAQUE_BLACK,
        PAL_BORDER_COLOR_INT_OPAQUE_BLACK,
        PAL_BORDER_COLOR_FLOAT_OPAQUE_WHITE,
        PAL_BORDER_COLOR_INT_OPAQUE_WHITE,
    };

    const uint32_t borderCount = sizeof(borderColors) / sizeof(borderColors[0]);

    for (uint32_t i = 0; i < borderCount; i++) {
        PalSamplerCreateInfo createInfo = {0};
        createInfo.enableCompare = PAL_TRUE;
        createInfo.enableAnisotropy = PAL_FALSE;
        createInfo.mipLodBias = 0.0f;
        createInfo.minLod = 0.0f;
        createInfo.maxLod = 4.0f;
        createInfo.maxAnisotropy = 1.0f;
        createInfo.minFilterMode = PAL_FILTER_MODE_NEAREST;
        createInfo.magFilterMode = PAL_FILTER_MODE_NEAREST;
        createInfo.mipmapMode = PAL_SAMPLER_MIPMAP_MODE_NEAREST;
        createInfo.addressModeU = PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
        createInfo.addressModeV = PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
        createInfo.addressModeW = PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
        createInfo.compareOp = PAL_COMPARE_OP_LESS_OR_EQUAL;
        createInfo.borderColor = borderColors[i];

        PalSampler* sampler = nullptr;
        PalResult result = palCreateSampler(env->device, &createInfo, &sampler);
        if (result != PAL_RESULT_SUCCESS || !sampler) {
            logResultError("Failed to create compare/border sampler", result);
            return PAL_FALSE;
        }

        palDestroySampler(sampler);
    }

    return PAL_TRUE;
}

static PalBool testAnisotropyCapabilitiesAndSampler(GraphicsTestEnv* env)
{
    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);
    if (!(features & PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY)) {
        return PAL_TRUE;
    }

    PalSamplerAnisotropyCapabilities caps = {0};
    palQuerySamplerAnisotropyCapabilities(env->device, &caps);

    if (caps.maxAnisotropy == 0) {
        return PAL_TRUE;
    }

    PalSamplerCreateInfo createInfo = {0};
    createInfo.enableCompare = PAL_FALSE;
    createInfo.enableAnisotropy = PAL_TRUE;
    createInfo.mipLodBias = 0.0f;
    createInfo.minLod = 0.0f;
    createInfo.maxLod = 8.0f;
    createInfo.maxAnisotropy = (float)caps.maxAnisotropy;
    createInfo.minFilterMode = PAL_FILTER_MODE_LINEAR;
    createInfo.magFilterMode = PAL_FILTER_MODE_LINEAR;
    createInfo.mipmapMode = PAL_SAMPLER_MIPMAP_MODE_LINEAR;
    createInfo.addressModeU = PAL_SAMPLER_ADDRESS_MODE_REPEAT;
    createInfo.addressModeV = PAL_SAMPLER_ADDRESS_MODE_REPEAT;
    createInfo.addressModeW = PAL_SAMPLER_ADDRESS_MODE_REPEAT;
    createInfo.compareOp = PAL_COMPARE_OP_ALWAYS;
    createInfo.borderColor = PAL_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;

    PalSampler* sampler = nullptr;
    PalResult result = palCreateSampler(env->device, &createInfo, &sampler);
    if (result != PAL_RESULT_SUCCESS || !sampler) {
        logResultError("Failed to create anisotropic sampler", result);
        return PAL_FALSE;
    }

    palDestroySampler(sampler);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalSamplerCreateInfo createInfo = {0};
    createInfo.minFilterMode = PAL_FILTER_MODE_NEAREST;
    createInfo.magFilterMode = PAL_FILTER_MODE_NEAREST;
    createInfo.mipmapMode = PAL_SAMPLER_MIPMAP_MODE_NEAREST;
    createInfo.addressModeU = PAL_SAMPLER_ADDRESS_MODE_REPEAT;
    createInfo.addressModeV = PAL_SAMPLER_ADDRESS_MODE_REPEAT;
    createInfo.addressModeW = PAL_SAMPLER_ADDRESS_MODE_REPEAT;
    createInfo.compareOp = PAL_COMPARE_OP_ALWAYS;
    createInfo.borderColor = PAL_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;

    PalSampler* sampler = nullptr;

    PalResult result = palCreateSampler(nullptr, &createInfo, &sampler);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateSampler");
        return PAL_FALSE;
    }

    result = palCreateSampler(env->device, nullptr, &sampler);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateSampler");
        return PAL_FALSE;
    }

    result = palCreateSampler(env->device, &createInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr sampler output");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running sampler test...");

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

    PalAdapterFeatures supportedFeatures = palGetAdapterFeatures(env.adapter) & PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY;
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

    if (!testCreateAndDestroySampler(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testCompareAndBorderColorModes(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testAnisotropyCapabilitiesAndSampler(&env)) {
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