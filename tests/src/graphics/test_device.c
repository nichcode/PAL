#include "helper.h"

static PalBool testIsSupportedHelper(void)
{
    uint32_t mask = (1U << 0) | (1U << 2) | (1U << 5);

    if (!palIsSupported(mask, 0) || !palIsSupported(mask, 2) || !palIsSupported(mask, 5)) {
        palLog(nullptr, "palIsSupported returned PAL_FALSE for bits set in mask");
        return PAL_FALSE;
    }

    if (palIsSupported(mask, 1) || palIsSupported(mask, 3) || palIsSupported(mask, 31)) {
        palLog(nullptr, "palIsSupported returned PAL_TRUE for bits not set in mask");
        return PAL_FALSE;
    }

    if (palIsSupported(0, 0)) {
        palLog(nullptr, "palIsSupported returned PAL_TRUE for empty mask");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testCreateAndDestroyDevice(PalAdapter* adapter)
{
    // create a device with no optional features enabled
    PalDevice* basicDevice = nullptr;
    PalResult result = palCreateDevice(adapter, PAL_ADAPTER_FEATURE_NONE, &basicDevice);
    if (result != PAL_RESULT_SUCCESS || !basicDevice) {
        logResultError("Failed to create device with no features", result);
        return PAL_FALSE;
    }

    uint32_t lostReason = palGetDeviceLostReason(basicDevice);
    (void)lostReason;

    palDestroyDevice(basicDevice);

    // Create a device enabling all features supported by this adapter
    PalAdapterFeatures supportedFeatures = palGetAdapterFeatures(adapter);
    PalDevice* fullDevice = nullptr;
    result = palCreateDevice(adapter, supportedFeatures, &fullDevice);
    if (result != PAL_RESULT_SUCCESS || !fullDevice) {
        logResultError("Failed to create device with all supported features", result);
        return PAL_FALSE;
    }

    palDestroyDevice(fullDevice);
    return PAL_TRUE;
}

static PalBool testUnsupportedFeatureRejected(PalAdapter* adapter)
{
    PalAdapterFeatures supportedFeatures = palGetAdapterFeatures(adapter);

    // find an unsupported feature bit (including bits beyond defined features)
    PalAdapterFeatures unsupportedBit = 0;
    for (uint32_t bit = 1; bit < 64; bit++) {
        PalAdapterFeatures candidate = (1ULL << bit);
        if (!(supportedFeatures & candidate)) {
            unsupportedBit = candidate;
            break;
        }
    }

    if (unsupportedBit == 0) {
        return PAL_TRUE;
    }

    PalDevice* device = nullptr;
    PalResult result = palCreateDevice(adapter, unsupportedBit, &device);
    if (palGetResultCode(result) != PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED when requesting unsupported feature");
        if (device) {
            palDestroyDevice(device);
        }
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testInvalidArguments(PalAdapter* adapter)
{
    PalDevice* device = nullptr;

    PalResult result = palCreateDevice(nullptr, PAL_ADAPTER_FEATURE_NONE, &device);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr adapter");
        return PAL_FALSE;
    }

    result = palCreateDevice(adapter, PAL_ADAPTER_FEATURE_NONE, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device output");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running device test...");

    if (!testIsSupportedHelper()) {
        return -1;
    }

    PalResult result = palInitGraphics(nullptr, nullptr, 0, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to initialize graphics system", result);
        return -1;
    }

    int ret = 0;

    uint32_t count = 0;
    result = palEnumerateAdapters(&count, nullptr);
    if (result != PAL_RESULT_SUCCESS || count == 0) {
        palLog(nullptr, "No graphics adapters available");
        ret = -1;
        goto cleanup;
    }

    if (count > MAX_TEST_ADAPTERS) {
        count = MAX_TEST_ADAPTERS;
    }

    PalAdapter* adapters[MAX_TEST_ADAPTERS] = {0};
    result = palEnumerateAdapters(&count, adapters);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to enumerate adapters", result);
        ret = -1;
        goto cleanup;
    }

    PalAdapter* adapter = adapters[0];

    if (!testCreateAndDestroyDevice(adapter)) {
        ret = -1;
        goto cleanup;
    }

    if (!testUnsupportedFeatureRejected(adapter)) {
        ret = -1;
        goto cleanup;
    }

    if (!testInvalidArguments(adapter)) {
        ret = -1;
        goto cleanup;
    }

cleanup:
    palShutdownGraphics();
    return ret;
}