#include "helper.h"

static PalBool testAllocateAndFreeMemoryTypes(GraphicsTestEnv* env)
{
    const PalMemoryType memoryTypes[] = {
        PAL_MEMORY_TYPE_GPU_ONLY,
        PAL_MEMORY_TYPE_CPU_UPLOAD,
        PAL_MEMORY_TYPE_CPU_READBACK,
    };

    const PalBufferUsages usagesForType[] = {
        PAL_BUFFER_USAGE_STORAGE,
        PAL_BUFFER_USAGE_TRANSFER_SRC,
        PAL_BUFFER_USAGE_TRANSFER_DST,
    };

    const uint32_t typeCount = sizeof(memoryTypes) / sizeof(memoryTypes[0]);

    for (uint32_t i = 0; i < typeCount; i++) {
        PalMemoryType targetType = memoryTypes[i];

        PalBufferCreateInfo bufferInfo = {0};
        bufferInfo.size = 256;
        bufferInfo.usages = usagesForType[i];
        bufferInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_MANUAL;

        PalBuffer* buffer = nullptr;
        PalResult result = palCreateBuffer(env->device, &bufferInfo, &buffer);
        if (result != PAL_RESULT_SUCCESS || !buffer) {
            logResultError("Failed to create manual buffer for memory type query", result);
            return PAL_FALSE;
        }

        PalMemoryRequirements reqs = {0};
        palGetBufferMemoryRequirements(buffer, &reqs);
        palDestroyBuffer(buffer);

        if (!palIsSupported(reqs.supportedMemoryTypes, targetType)) {
            if (targetType == PAL_MEMORY_TYPE_GPU_ONLY) {
                palLog(nullptr, "PAL_MEMORY_TYPE_GPU_ONLY must always be available");
                return PAL_FALSE;
            }
            continue;
        }

        PalMemory* memory = nullptr;
        result = palAllocateMemory(env->device, targetType, reqs.memoryMask, reqs.size, &memory);
        if (result != PAL_RESULT_SUCCESS || !memory) {
            logResultError("Failed to allocate device memory", result);
            return PAL_FALSE;
        }

        palFreeMemory(memory);
    }

    return PAL_TRUE;
}

static PalBool testNullFreeMemory(void)
{
    // If memory is nullptr, palFreeMemory returns silently
    palFreeMemory(nullptr);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalBufferCreateInfo bufferInfo = {0};
    bufferInfo.size = 256;
    bufferInfo.usages = PAL_BUFFER_USAGE_STORAGE;
    bufferInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_MANUAL;

    PalBuffer* buffer = nullptr;
    PalResult result = palCreateBuffer(env->device, &bufferInfo, &buffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create manual buffer for invalid argument test", result);
        return PAL_FALSE;
    }

    PalMemoryRequirements reqs = {0};
    palGetBufferMemoryRequirements(buffer, &reqs);
    palDestroyBuffer(buffer);

    PalMemory* memory = nullptr;

    result = palAllocateMemory(nullptr, PAL_MEMORY_TYPE_GPU_ONLY, reqs.memoryMask, reqs.size, &memory);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device");
        return PAL_FALSE;
    }

    result = palAllocateMemory(env->device, PAL_MEMORY_TYPE_GPU_ONLY, reqs.memoryMask, 0, &memory);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for zero allocation size");
        return PAL_FALSE;
    }

    result = palAllocateMemory(env->device, PAL_MEMORY_TYPE_GPU_ONLY, reqs.memoryMask, reqs.size, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr memory output");
        return PAL_FALSE;
    }

    result = palAllocateMemory(env->device, PAL_MEMORY_TYPE_COUNT, reqs.memoryMask, reqs.size, &memory);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for invalid memory type");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running graphics memory test...");

    if (!testNullFreeMemory()) {
        return -1;
    }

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

    int ret = 0;

    if (!testAllocateAndFreeMemoryTypes(&env)) {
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
