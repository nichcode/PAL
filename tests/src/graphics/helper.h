#ifndef GRAPHICS_TEST_HELPERS_H
#define GRAPHICS_TEST_HELPERS_H

#include "pal2/core/base.h"
#include "pal2/core/log.h"
#include "pal2/core/result.h"

#include "pal2/graphics/adapter.h"
#include "pal2/graphics/buffer.h"
#include "pal2/graphics/cmd.h"
#include "pal2/graphics/cmdbuffer.h"
#include "pal2/graphics/device.h"
#include "pal2/graphics/init.h"
#include "pal2/graphics/memory.h"
#include "pal2/graphics/queue.h"
#include "pal2/graphics/sync.h"

#include <stdio.h>
#include <string.h>

#define MAX_TEST_ADAPTERS 16

typedef struct TestBackendConfig {
    char pluginPath[512];
    char backendName[PAL_ADAPTER_BACKEND_NAME_SIZE];
} TestBackendConfig;

typedef struct GraphicsTestEnv {
    PalAdapter* adapter;
    PalDevice* device;
    PalQueue* queue;
    PalCommandPool* cmdPool;
    PalCommandBuffer* cmdBuffer;
    PalFence* fence;
    PalBool supported;
} GraphicsTestEnv;

static inline void logResultError(
    const char* message,
    PalResult result)
{
    char formatted[256] = {0};
    palFormatResult(result, sizeof(formatted), formatted);
    palLog(nullptr, "%s: %s", message, formatted);
}

static inline void PAL_CALL onGraphicsDebug(
    void* userData,
    PalDebugMessageSeverity severity,
    PalDebugMessageType type,
    const char* msg)
{
    (void)userData;
    (void)severity;
    (void)type;

    palLog(nullptr, msg);
}

static inline uint32_t findSupportedMemoryTypeMask(
    uint32_t supportedTypesMask,
    PalMemoryType desiredType)
{
    if (palIsSupported(supportedTypesMask, desiredType)) {
        return 1U << desiredType;
    }
    return 0;
}

static inline void destroyGraphicsTestEnv(GraphicsTestEnv* env)
{
    if (!env) {
        return;
    }

    if (env->device) {
        if (env->queue) {
            palWaitQueue(env->queue);
        }

        if (env->fence) {
            palDestroyFence(env->fence);
        }

        if (env->cmdBuffer) {
            palFreeCommandBuffer(env->cmdBuffer);
        }

        if (env->cmdPool) {
            palDestroyCommandPool(env->cmdPool);
        }

        if (env->queue) {
            palDestroyQueue(env->queue);
        }
        palDestroyDevice(env->device);
    }

    palShutdownGraphics();
    memset(env, 0, sizeof(*env));
}

static inline PalBool createGraphicsTestEnv(
    PalAdapterFeatures requiredFeatures,
    PalQueueType preferredQueueType,
    PalBool createCommandResources,
    PalBool enableDebugging,
    GraphicsTestEnv* env)
{
    memset(env, 0, sizeof(*env));
    PalGraphicsDebugger debugger = {0};
    debugger.callback = onGraphicsDebug;
    debugger.enableGPUValidation = PAL_TRUE;

    PalResult result = PAL_RESULT_SUCCESS;
    if (enableDebugging) {
        result = palInitGraphics(&debugger, nullptr, 0, nullptr);
    } else {
        result = palInitGraphics(nullptr, nullptr, 0, nullptr);
    }

    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to initialize graphics system", result);
        return PAL_FALSE;
    }

    uint32_t adapterCount = 0;
    result = palEnumerateAdapters(&adapterCount, nullptr);
    if (result != PAL_RESULT_SUCCESS || adapterCount == 0) {
        palLog(nullptr, "No graphics adapters available");
        palShutdownGraphics();
        return PAL_FALSE;
    }

    if (adapterCount > MAX_TEST_ADAPTERS) {
        adapterCount = MAX_TEST_ADAPTERS;
    }

    PalAdapter* adapters[MAX_TEST_ADAPTERS] = {0};
    result = palEnumerateAdapters(&adapterCount, adapters);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to enumerate adapters", result);
        palShutdownGraphics();
        return PAL_FALSE;
    }

    PalAdapter* firstAdapter = nullptr;
    for (uint32_t i = 0; i < adapterCount; i++) {
        PalAdapterFeatures features = palGetAdapterFeatures(adapters[i]);
        if ((features & requiredFeatures) == requiredFeatures) {
            if (!firstAdapter) {
                firstAdapter = adapters[i];
                continue;
            } else {
                PalAdapterInfo adapterInfo = {0};
                palGetAdapterInfo(adapters[i], &adapterInfo);
                if (adapterInfo.type != PAL_ADAPTER_TYPE_CPU) {
                    env->adapter = adapters[i];
                    break;
                }
            }
        }
    }

    if (!env->adapter) {
        env->adapter = firstAdapter;
    }

    if (!env->adapter) {
        palLog(
            nullptr,
            "Skipping test: no adapter supports required features (0x%llx)",
            (unsigned long long)requiredFeatures);

        palShutdownGraphics();
        return PAL_TRUE;
    }

    env->supported = PAL_TRUE;

    result = palCreateDevice(env->adapter, requiredFeatures, &env->device);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create device", result);
        destroyGraphicsTestEnv(env);
        return PAL_FALSE;
    }

    if (createCommandResources) {
        PalAdapterCapabilities caps = {0};
        palGetAdapterCapabilities(env->adapter, &caps);

        PalQueueType queueType = preferredQueueType;
        if (queueType == PAL_QUEUE_TYPE_GRAPHICS && caps.maxGraphicsQueues == 0) {
            queueType = (caps.maxComputeQueues > 0) ? PAL_QUEUE_TYPE_COMPUTE : PAL_QUEUE_TYPE_COPY;
        } else if (queueType == PAL_QUEUE_TYPE_COMPUTE && caps.maxComputeQueues == 0) {
            queueType = (caps.maxGraphicsQueues > 0) ? PAL_QUEUE_TYPE_GRAPHICS : PAL_QUEUE_TYPE_COPY;
        }

        result = palCreateQueue(env->device, queueType, &env->queue);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to create queue", result);
            destroyGraphicsTestEnv(env);
            return PAL_FALSE;
        }

        result = palCreateCommandPool(env->device, env->queue, &env->cmdPool);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to create command pool", result);
            destroyGraphicsTestEnv(env);
            return PAL_FALSE;
        }

        result = palAllocateCommandBuffer(env->device, env->cmdPool, PAL_COMMAND_BUFFER_TYPE_PRIMARY, &env->cmdBuffer);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to allocate command buffer", result);
            destroyGraphicsTestEnv(env);
            return PAL_FALSE;
        }

        result = palCreateFence(env->device, PAL_FALSE, &env->fence);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to create fence", result);
            destroyGraphicsTestEnv(env);
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static inline PalBool beginOneTimeCommands(GraphicsTestEnv* env)
{
    PalResult result = palResetCommandBuffer(env->cmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to reset command buffer", result);
        return PAL_FALSE;
    }

    result = palCmdBegin(env->cmdBuffer, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to begin command buffer", result);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static inline PalBool submitAndWaitCommands(GraphicsTestEnv* env)
{
    PalResult result = palCmdEnd(env->cmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to end command buffer", result);
        return PAL_FALSE;
    }

    PalCommandBufferSubmitInfo submitInfo = {0};
    submitInfo.cmdBuffer = env->cmdBuffer;
    submitInfo.fence = env->fence;

    result = palSubmitCommandBuffer(env->queue, &submitInfo);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to submit command buffer", result);
        return PAL_FALSE;
    }

    result = palWaitFence(env->fence, PAL_INFINITE);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed waiting on fence", result);
        return PAL_FALSE;
    }

    PalAdapterFeatures enabledFeatures = palGetAdapterFeatures(env->adapter);
    if (enabledFeatures & PAL_ADAPTER_FEATURE_FENCE_RESET) {
        palResetFence(env->fence);
    }

    return PAL_TRUE;
}

static inline PalBool uploadToTestBuffer(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    const void* data)
{
    void* mapped = nullptr;
    PalResult result = palMapBuffer(buffer, offset, size, &mapped);
    if (result != PAL_RESULT_SUCCESS || !mapped) {
        logResultError("Failed to map buffer", result);
        return PAL_FALSE;
    }

    memcpy(mapped, data, (size_t)size);
    palUnmapBuffer(buffer);
    return PAL_TRUE;
}

static inline PalBool createTestBuffer(
    PalDevice* device,
    uint64_t size,
    PalBufferUsages usages,
    PalBufferMemoryUsage memoryUsage,
    const void* initialData,
    PalBuffer** buffer,
    PalDeviceAddress* outAddress)
{
    *buffer = nullptr;
    if (outAddress) {
        *outAddress = 0;
    }

    PalBufferCreateInfo createInfo = {0};
    createInfo.size = size;
    createInfo.usages = usages;
    createInfo.memoryUsage = memoryUsage;

    PalResult result = palCreateBuffer(device, &createInfo, buffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create buffer", result);
        return PAL_FALSE;
    }

    if (initialData) {
        if (!uploadToTestBuffer(*buffer, 0, size, initialData)) {
            palDestroyBuffer(*buffer);
            *buffer = nullptr;
            return PAL_FALSE;
        }
    }

    if (outAddress) {
        *outAddress = palGetBufferDeviceAddress(*buffer);
        if (*outAddress == 0) {
            palLog(nullptr, "palGetBufferDeviceAddress returned 0");
            palDestroyBuffer(*buffer);
            *buffer = nullptr;
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static inline void* loadTestShaderFile(
    const char* path,
    uint32_t* size)
{
    if (!path || !size) {
        return nullptr;
    }

    *size = 0;
    char fullpath[128] = {0};
    const char* basepath = "tests/src/graphics/";
    strcpy(fullpath, basepath);
    strncat(fullpath, path, 100);

    FILE* file = fopen(fullpath, "rb");
    if (!file) {
        palLog(nullptr, "Failed to open shader file: %s", fullpath);
        return nullptr;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return nullptr;
    }

    long fileSize = ftell(file);
    if (fileSize <= 0) {
        fclose(file);
        return nullptr;
    }

    clearerr(file);
    if (fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file);
        return nullptr;
    }

    void* buffer = palAllocate(nullptr, (size_t)fileSize, 0);
    if (!buffer) {
        fclose(file);
        return nullptr;
    }

    size_t bytesRead = fread(buffer, 1, (size_t)fileSize, file);
    fclose(file);

    if (bytesRead != (size_t)fileSize) {
        palFree(nullptr, buffer);
        return nullptr;
    }

    *size = (uint32_t)fileSize;
    return buffer;
}

static inline PalBool createTestShaderFromFile(
    PalDevice* device,
    const char* path,
    const char* entryName,
    PalShaderStage stage,
    PalShader** shader)
{
    uint32_t codeSize = 0;
    void* code = loadTestShaderFile(path, &codeSize);
    if (!code) {
        return PAL_FALSE;
    }

    PalShaderEntryInfo entry = {0};
    entry.entryName = entryName;
    entry.stage = stage;
    entry.patchControlPoints = 0;

    PalShaderCreateInfo createInfo = {0};
    createInfo.code = code;
    createInfo.entries = &entry;
    createInfo.codeSize = codeSize;
    createInfo.entryCount = 1;

    PalResult result = palCreateShader(device, &createInfo, shader);
    palFree(nullptr, code);

    if (result != PAL_RESULT_SUCCESS || !*shader) {
        logResultError("Failed to create shader from file", result);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

#endif // GRAPHICS_TEST_HELPERS_H