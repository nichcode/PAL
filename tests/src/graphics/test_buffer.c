#include "helper.h"

static PalBool testCreateAndDestroyAutoBuffers(GraphicsTestEnv* env)
{
    const PalBufferMemoryUsage autoUsages[] = {
        PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY,
        PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD,
        PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_READBACK,
    };

    const PalBufferUsages bufferUsages[] = {
        PAL_BUFFER_USAGE_TRANSFER_SRC | PAL_BUFFER_USAGE_TRANSFER_DST,
        PAL_BUFFER_USAGE_TRANSFER_SRC,
        PAL_BUFFER_USAGE_TRANSFER_DST,
    };

    const uint32_t usageCount = sizeof(autoUsages) / sizeof(autoUsages[0]);
    for (uint32_t i = 0; i < usageCount; i++) {
        PalBufferCreateInfo createInfo = {0};
        createInfo.size = 256;
        createInfo.usages = bufferUsages[i];
        createInfo.memoryUsage = autoUsages[i];

        PalBuffer* buffer = nullptr;
        PalResult result = palCreateBuffer(env->device, &createInfo, &buffer);
        if (result != PAL_RESULT_SUCCESS || !buffer) {
            logResultError("Failed to create auto-managed buffer", result);
            return PAL_FALSE;
        }

        palDestroyBuffer(buffer);
    }

    return PAL_TRUE;
}

static PalBool testManualBufferMemoryBinding(GraphicsTestEnv* env)
{
    PalBufferCreateInfo createInfo = {0};
    createInfo.size = 1024;
    createInfo.usages = PAL_BUFFER_USAGE_STORAGE | PAL_BUFFER_USAGE_TRANSFER_DST;
    createInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_MANUAL;

    PalBuffer* buffer = nullptr;
    PalResult result = palCreateBuffer(env->device, &createInfo, &buffer);
    if (result != PAL_RESULT_SUCCESS || !buffer) {
        logResultError("Failed to create manual buffer", result);
        return PAL_FALSE;
    }

    PalMemoryRequirements reqs = {0};
    palGetBufferMemoryRequirements(buffer, &reqs);

    if (reqs.size == 0 || reqs.alignment == 0) {
        palLog(nullptr, "Buffer memory requirements reported zero size or alignment");
        palDestroyBuffer(buffer);
        return PAL_FALSE;
    }

    PalMemoryType selectedType = PAL_MEMORY_TYPE_COUNT;
    for (PalMemoryType type = 0; type < PAL_MEMORY_TYPE_COUNT; type++) {
        if (palIsSupported(reqs.supportedMemoryTypes, type)) {
            selectedType = type;
            break;
        }
    }

    if (selectedType == PAL_MEMORY_TYPE_COUNT) {
        palLog(nullptr, "Buffer reported no supported memory types");
        palDestroyBuffer(buffer);
        return PAL_FALSE;
    }

    PalMemory* memory = nullptr;
    result = palAllocateMemory(env->device, selectedType, reqs.memoryMask, reqs.size, &memory);
    if (result != PAL_RESULT_SUCCESS || !memory) {
        logResultError("Failed to allocate memory for manual buffer", result);
        palDestroyBuffer(buffer);
        return PAL_FALSE;
    }

    result = palBindBufferMemory(buffer, memory, 0);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to bind memory to buffer", result);
        palDestroyBuffer(buffer);
        palFreeMemory(memory);
        return PAL_FALSE;
    }

    palDestroyBuffer(buffer);
    palFreeMemory(memory);
    return PAL_TRUE;
}

static PalBool testMapAndUnmapBuffer(GraphicsTestEnv* env)
{
    const uint64_t bufferSize = 64;

    PalBufferCreateInfo uploadInfo = {0};
    uploadInfo.size = bufferSize;
    uploadInfo.usages = PAL_BUFFER_USAGE_TRANSFER_SRC;
    uploadInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD;

    PalBuffer* uploadBuffer = nullptr;
    PalResult result = palCreateBuffer(env->device, &uploadInfo, &uploadBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create CPU upload buffer", result);
        return PAL_FALSE;
    }

    // map partial range at non-zero offset
    const uint64_t mapOffset = 16;
    const uint64_t mapSize = 32;
    void* mappedPtr = nullptr;

    result = palMapBuffer(uploadBuffer, mapOffset, mapSize, &mappedPtr);
    if (result != PAL_RESULT_SUCCESS || !mappedPtr) {
        logResultError("Failed to map CPU upload buffer", result);
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    uint8_t* bytes = (uint8_t*)mappedPtr;
    for (uint64_t i = 0; i < mapSize; i++) {
        bytes[i] = (uint8_t)(i + 1);
    }

    palUnmapBuffer(uploadBuffer);

    // Mapping PAL_MEMORY_TYPE_GPU_ONLY must fail with PAL_RESULT_CODE_INVALID_OPERATION
    PalBufferCreateInfo gpuInfo = {0};
    gpuInfo.size = bufferSize;
    gpuInfo.usages = PAL_BUFFER_USAGE_STORAGE;
    gpuInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalBuffer* gpuBuffer = nullptr;
    result = palCreateBuffer(env->device, &gpuInfo, &gpuBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create GPU-only buffer", result);
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    void* gpuMappedPtr = nullptr;
    result = palMapBuffer(gpuBuffer, 0, bufferSize, &gpuMappedPtr);
    if (result == PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Mapping GPU-only buffer unexpectedly succeeded");
        palUnmapBuffer(gpuBuffer);
        palDestroyBuffer(gpuBuffer);
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    palDestroyBuffer(gpuBuffer);
    palDestroyBuffer(uploadBuffer);
    return PAL_TRUE;
}

static PalBool testBufferDeviceAddress(GraphicsTestEnv* env)
{
    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);
    if (!(features & PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS)) {
        return PAL_TRUE;
    }

    PalBufferCreateInfo createInfo = {0};
    createInfo.size = 128;
    createInfo.usages = PAL_BUFFER_USAGE_STORAGE | PAL_BUFFER_USAGE_DEVICE_ADDRESS;
    createInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalBuffer* buffer = nullptr;
    PalResult result = palCreateBuffer(env->device, &createInfo, &buffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create device address buffer", result);
        return PAL_FALSE;
    }

    PalDeviceAddress address = palGetBufferDeviceAddress(buffer);
    if (address == 0) {
        palLog(nullptr, "palGetBufferDeviceAddress returned 0 for buffer with PAL_BUFFER_USAGE_DEVICE_ADDRESS");
        palDestroyBuffer(buffer);
        return PAL_FALSE;
    }

    palDestroyBuffer(buffer);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalBufferCreateInfo createInfo = {0};
    createInfo.size = 64;
    createInfo.usages = PAL_BUFFER_USAGE_VERTEX;
    createInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalBuffer* buffer = nullptr;

    PalResult result = palCreateBuffer(nullptr, &createInfo, &buffer);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device");
        return PAL_FALSE;
    }

    result = palCreateBuffer(env->device, nullptr, &buffer);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info");
        return PAL_FALSE;
    }

    result = palCreateBuffer(env->device, &createInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr buffer output");
        return PAL_FALSE;
    }

    createInfo.size = 0;
    result = palCreateBuffer(env->device, &createInfo, &buffer);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for zero buffer size");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running buffer test...");

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS,
        .preferredQueueType = PAL_QUEUE_TYPE_GRAPHICS,
        .createCommandResources = PAL_FALSE,
        .enableDebugging = PAL_FALSE,
    };

    GraphicsTestEnv env = {0};
    if (!createGraphicsTestEnv(&createInfo, &env)) {
        return -1;
    }

    if (!env.supported) {
        createInfo.requiredFeatures = 0;
        if (!createGraphicsTestEnv(&createInfo, &env) || !env.supported) {
            return env.supported ? -1 : 0;
        }
    }

    int ret = 0;

    if (!testCreateAndDestroyAutoBuffers(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testManualBufferMemoryBinding(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testMapAndUnmapBuffer(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testBufferDeviceAddress(&env)) {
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