#include "helper.h"

typedef struct ShaderFormatInfo {
    PalShaderFormats format;
    const char* name;
} ShaderFormatInfo;

static PalBool testShaderTargetMacros(void)
{
    uint32_t target = PAL_MAKE_SHADER_TARGET(6, 5);
    if (PAL_SHADER_TARGET_MAJOR(target) != 6 || PAL_SHADER_TARGET_MINOR(target) != 5) {
        palLog(nullptr, "Shader target encode/decode macros failed");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testPreInitEnumerateAdapters(void)
{
    uint32_t count = 0;
    PalResult result = palEnumerateAdapters(&count, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_OPERATION before palInitGraphics");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testNativeHandleValidation(PalAdapter* adapter)
{
    PalNativeHandle nativeHandle = 0;

    if (palGetNativeHandleCapabilities(nullptr) != 0) {
        palLog(nullptr, "Expected 0 for null adapter in palGetNativeHandleCapabilities");
        return PAL_FALSE;
    }

    PalResult result = palGetNativeHandle(PAL_NATIVE_HANDLE_TYPE_ADAPTER, nullptr, &nativeHandle);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT for null handle");
        return PAL_FALSE;
    }

    result = palGetNativeHandle(PAL_NATIVE_HANDLE_TYPE_ADAPTER, adapter, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT for null nativeHandle");
        return PAL_FALSE;
    }

    result = palGetNativeHandle(PAL_NATIVE_HANDLE_TYPE_COUNT, adapter, &nativeHandle);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT for invalid handle type");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testEnumerateAdapters(void)
{
    PalResult result = palEnumerateAdapters(nullptr, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT when count is nullptr");
        return PAL_FALSE;
    }

    uint32_t zeroCount = 0;
    PalAdapter* dummyAdapter = nullptr;
    result = palEnumerateAdapters(&zeroCount, &dummyAdapter);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT when adapters is non-null and *count is 0");
        return PAL_FALSE;
    }

    uint32_t count = 0;
    result = palEnumerateAdapters(&count, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to query adapters", result);
        return PAL_FALSE;
    }

    if (count > 1) {
        uint32_t partialCount = 1;
        PalAdapter* partialAdapters[2] = {nullptr, (PalAdapter*)(uintptr_t)0xDEADBEEF};
        result = palEnumerateAdapters(&partialCount, partialAdapters);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed partial adapter enumeration", result);
            return PAL_FALSE;
        }

        if (partialCount != 1 || partialAdapters[0] == nullptr ||
            partialAdapters[1] != (PalAdapter*)(uintptr_t)0xDEADBEEF) {
            palLog(nullptr, "Partial adapter enumeration overwrote beyond requested capacity");
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static PalBool verifyAndLogAdapter(PalAdapter* adapter)
{
    PalAdapterInfo info = {0};
    PalAdapterCapabilities caps = {0};
    palGetAdapterInfo(adapter, &info);
    palGetAdapterCapabilities(adapter, &caps);

    PalAdapterFeatures features = palGetAdapterFeatures(adapter);

    if (palGetHighestSupportedShaderTarget(adapter, PAL_SHADER_FORMAT_UNKNOWN) != 0) {
        palLog(nullptr, "Expected 0 shader target for PAL_SHADER_FORMAT_UNKNOWN");
        return PAL_FALSE;
    }

    PalShaderFormats multiBits = PAL_SHADER_FORMAT_SPIRV | PAL_SHADER_FORMAT_DXIL;
    if (palGetHighestSupportedShaderTarget(adapter, multiBits) != 0) {
        palLog(nullptr, "Expected 0 shader target when multiple shader format bits are set");
        return PAL_FALSE;
    }

    uint64_t vramMib = info.vram / (1024ULL * 1024ULL);
    uint64_t sharedMemMib = info.sharedMemory / (1024ULL * 1024ULL);

    palLog(nullptr, "");
    palLog(nullptr, "GPU Name: %s", info.name);
    palLog(nullptr, " Backend Name: %s", info.backendName);
    palLog(nullptr, " Driver Version: %llu", (unsigned long long)info.driverVersion);
    palLog(nullptr, " Vram: %llu MIB", (unsigned long long)vramMib);
    palLog(nullptr, " Shared Memory: %llu MIB", (unsigned long long)sharedMemMib);
    palLog(nullptr, " Device Id: %u", info.deviceId);
    palLog(nullptr, " Vendor Id: %u", info.vendorId);

    const char* typeString = "Unknown";
    switch (info.type) {
    case PAL_ADAPTER_TYPE_INTEGRATED:
        typeString = "Integrated";
        break;

    case PAL_ADAPTER_TYPE_VIRTUAL:
        typeString = "Virtual";
        break;

    case PAL_ADAPTER_TYPE_DISCRETE:
        typeString = "Discrete";
        break;

    case PAL_ADAPTER_TYPE_CPU:
        typeString = "CPU";
        break;
    }
    palLog(nullptr, " Type: %s", typeString);

    const char* apiTypeString = "Unknown";
    switch (info.apiType) {
    case PAL_ADAPTER_API_TYPE_D3D12:
        apiTypeString = "D3D12";
        break;

    case PAL_ADAPTER_API_TYPE_VULKAN:
        apiTypeString = "Vulkan";
        break;

    case PAL_ADAPTER_API_TYPE_METAL:
        apiTypeString = "Metal";
        break;

    case PAL_ADAPTER_API_TYPE_D3D11:
        apiTypeString = "D3D11";
        break;

    case PAL_ADAPTER_API_TYPE_D3D9:
        apiTypeString = "D3D9";
        break;

    case PAL_ADAPTER_API_TYPE_OPENGL:
        apiTypeString = "OpenGL";
        break;

    case PAL_ADAPTER_API_TYPE_OPENGLES:
        apiTypeString = "OpenGL ES";
        break;

    case PAL_ADAPTER_API_TYPE_WEBGPU:
        apiTypeString = "WebGPU";
        break;
    }

    palLog(nullptr, " API Type: %s", apiTypeString);
    palLog(nullptr, " Features Mask: 0x%016llX", (unsigned long long)features);

    palLog(nullptr, "");
    palLog(nullptr, " Shader Targets:");

    static const ShaderFormatInfo shaderFormats[] = {
        {.format = PAL_SHADER_FORMAT_SPIRV, .name = "SPIR-V"},
        {.format = PAL_SHADER_FORMAT_DXIL, .name = "DXIL"},
        {.format = PAL_SHADER_FORMAT_DXBC, .name = "DXBC"},
        {.format = PAL_SHADER_FORMAT_METALLIB, .name = "MetalLib"},
        {.format = PAL_SHADER_FORMAT_MSL, .name = "MSL"},
        {.format = PAL_SHADER_FORMAT_GLSL, .name = "GLSL"},
        {.format = PAL_SHADER_FORMAT_HLSL, .name = "HLSL"},
        {.format = PAL_SHADER_FORMAT_WGSL, .name = "WGSL"},
    };

    const uint32_t shaderFormatCount = sizeof(shaderFormats) / sizeof(shaderFormats[0]);
    for (uint32_t i = 0; i < shaderFormatCount; i++) {
        PalShaderFormats format = shaderFormats[i].format;
        const char* name = shaderFormats[i].name;
        uint32_t target = palGetHighestSupportedShaderTarget(adapter, format);

        if (info.shaderFormats & format) {
            uint32_t major = PAL_SHADER_TARGET_MAJOR(target);
            uint32_t minor = PAL_SHADER_TARGET_MINOR(target);
            palLog(nullptr, "  %s: %u.%u", name, major, minor);

        } else if (target != 0) {
            palLog(nullptr, "Unsupported shader format %s returned non-zero target 0x%x", name, target);
            return PAL_FALSE;
        }
    }

    palLog(nullptr, "");
    palLog(nullptr, " Capabilities:");
    palLog(nullptr, "  Max compute queue: %u", caps.maxComputeQueues);
    palLog(nullptr, "  Max graphics queue: %u", caps.maxGraphicsQueues);
    palLog(nullptr, "  Max copy queue: %u", caps.maxCopyQueues);
    palLog(nullptr, "  Max color attachments: %u", caps.maxColorAttachments);
    palLog(nullptr, "  Max uniform buffer size: %u Bytes", caps.maxUniformBufferSize);
    palLog(nullptr, "  Max storage buffer size: %u Bytes", caps.maxStorageBufferSize);
    palLog(nullptr, "  Max push constant size: %u Bytes", caps.maxPushConstantSize);
    palLog(nullptr, "  Max vertex layouts: %u", caps.maxVertexLayouts);
    palLog(nullptr, "  Max vertex attributes: %u", caps.maxVertexAttributes);
    palLog(nullptr, "  Max tessellation patch point: %u", caps.maxTessellationPatchPoint);

    palLog(nullptr, "");
    palLog(nullptr, "  Viewport Capabilities:");
    palLog(nullptr, "   Max width: %u", caps.viewportCaps.maxWidth);
    palLog(nullptr, "   Max height: %u", caps.viewportCaps.maxHeight);
    palLog(nullptr, "   Min bounds range: %.1f", caps.viewportCaps.minBoundsRange);
    palLog(nullptr, "   Max bounds range: %.1f", caps.viewportCaps.maxBoundsRange);

    palLog(nullptr, "");
    palLog(nullptr, "  Image Capabilities:");
    palLog(nullptr, "   Max width: %u", caps.imageCaps.maxWidth);
    palLog(nullptr, "   Max height: %u", caps.imageCaps.maxHeight);
    palLog(nullptr, "   Max depth: %u", caps.imageCaps.maxDepth);
    palLog(nullptr, "   Max array layers: %u", caps.imageCaps.maxArrayLayers);
    palLog(nullptr, "   Max mip levels: %u", caps.imageCaps.maxMipLevels);

    palLog(nullptr, "");
    palLog(nullptr, "  Resource Capabilities:");
    PalResourceCapabilities* resourceCaps = &caps.resourceCaps;
    palLog(nullptr, "   Max per stage sampled images: %u", resourceCaps->maxPerStageSampledImages);
    palLog(nullptr, "   Max per set sampled images: %u", resourceCaps->maxPerSetSampledImages);
    palLog(nullptr, "   Max per stage storage images: %u", resourceCaps->maxPerStageStorageImages);
    palLog(nullptr, "   Max per set storage images: %u", resourceCaps->maxPerSetStorageImages);
    palLog(nullptr, "   Max per stage samplers: %u", resourceCaps->maxPerStageSamplers);
    palLog(nullptr, "   Max per set samplers: %u", resourceCaps->maxPerSetSamplers);
    palLog(nullptr, "   Max per stage storage buffers: %u", resourceCaps->maxPerStageStorageBuffers);
    palLog(nullptr, "   Max per set storage buffers: %u", resourceCaps->maxPerSetStorageBuffers);
    palLog(nullptr, "   Max per stage uniform buffers: %u", resourceCaps->maxPerStageUniformBuffers);
    palLog(nullptr, "   Max per set uniform buffers: %u", resourceCaps->maxPerSetUniformBuffers);
    palLog(nullptr, "   Max per stage acceleration structures: %u", resourceCaps->maxPerStageAccelerationStructure);
    palLog(nullptr, "   Max per set acceleration structures: %u", resourceCaps->maxPerSetAccelerationStructure);
    palLog(nullptr, "   Max bound sets: %u", resourceCaps->maxBoundSets);

    palLog(nullptr, "");
    palLog(nullptr, "  Compute Capabilities:");
    palLog(nullptr, "   Max invocations: %u", caps.computeCaps.maxWorkGroupInvocations);

    palLog(
        nullptr,
        "   Max work group count: [%u, %u, %u]",
        caps.computeCaps.maxWorkGroupCount[0],
        caps.computeCaps.maxWorkGroupCount[1],
        caps.computeCaps.maxWorkGroupCount[2]);

    palLog(
        nullptr,
        "   Max work group size: [%u, %u, %u]",
        caps.computeCaps.maxWorkGroupSize[0],
        caps.computeCaps.maxWorkGroupSize[1],
        caps.computeCaps.maxWorkGroupSize[2]);

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running adapter itest...");

    if (!testShaderTargetMacros()) {
        return -1;
    }

    if (!testPreInitEnumerateAdapters()) {
        return -1;
    }

    const char* requestedBackend = getNonEmptyEnv("PAL_TEST_BACKEND");
    PalLibrary* customLib = nullptr;
    PalGraphicsBackendInfo customInfo = {0};
    uint32_t customCount = 0;
    const PalGraphicsBackendInfo* customBackends = nullptr;

    if (requestedBackend && findCustomBackendEntry(requestedBackend)) {
        if (!loadCustomBackend(requestedBackend, &customLib, &customInfo)) {
            return -1;
        }
        customCount = 1;
        customBackends = &customInfo;
    }

    PalResult result = palInitGraphics(nullptr, nullptr, customCount, customBackends);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to initialize graphics system", result);
        if (customLib) {
            palFreeLibrary(customLib);
        }
        return -1;
    }

    int ret = 0;
    PalAdapter** adapters = nullptr;

    if (!testEnumerateAdapters()) {
        ret = -1;
        goto cleanup;
    }

    uint32_t count = 0;
    result = palEnumerateAdapters(&count, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to query adapters", result);
        ret = -1;
        goto cleanup;
    }

    palLog(nullptr, "Adapter count: %u", count);
    if (count == 0) {
        goto cleanup;
    }

    adapters = palAllocate(nullptr, sizeof(PalAdapter*) * count, 0);
    if (!adapters) {
        palLog(nullptr, "Failed to allocate memory");
        ret = -1;
        goto cleanup;
    }

    result = palEnumerateAdapters(&count, adapters);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to enumerate adapters", result);
        ret = -1;
        goto cleanup;
    }

    for (uint32_t i = 0; i < count; i++) {
        if (!testNativeHandleValidation(adapters[i])) {
            ret = -1;
            goto cleanup;
        }

        uint64_t caps = palGetNativeHandleCapabilities(adapters[i]);
        if (caps == 0) {
            return PAL_TRUE;
        }

        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_ADAPTER, adapters[i], "Adapter")) {
            ret = -1;
            goto cleanup;
        }

        if (!verifyAndLogAdapter(adapters[i])) {
            ret = -1;
            goto cleanup;
        }
    }

cleanup:
    if (adapters) {
        palFree(nullptr, adapters);
    }

    palShutdownGraphics();

    if (customLib) {
        palFreeLibrary(customLib);
    }

    return ret;
}