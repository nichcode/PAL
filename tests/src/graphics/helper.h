#ifndef GRAPHICS_TEST_HELPER_H
#define GRAPHICS_TEST_HELPER_H

#include "pal2/core/library.h"
#include "pal2/core/log.h"
#include "pal2/core/result.h"

#include "pal2/graphics/cmd.h"
#include "pal2/graphics/device.h"
#include "pal2/graphics/init.h"
#include "pal2/graphics/memory.h"
#include "pal2/graphics/queue.h"
#include "pal2/graphics/shader.h"
#include "pal2/graphics/sync.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_MSC_VER)
#include <intrin.h>
#endif // _MSC_VER

#define TEST_BACKEND_PATH "custom_backends"

typedef struct GraphicsTestCreateInfo {
    PalAdapterFeatures requiredFeatures;
    PalQueueType preferredQueueType;
    PalBool createCommandResources;
    PalBool enableDebugging;
} GraphicsTestCreateInfo;

typedef struct GraphicsTestEnv {
    PalLibrary* customBackendLibrary;
    PalAdapter* adapter;
    PalDevice* device;
    PalQueue* queue;
    PalCommandPool* cmdPool;
    PalCommandBuffer* cmdBuffer;
    PalFence* fence;
    PalAdapterFeatures enabledFeatures;
    PalBool supported;
    PalBool suppressDebugLog;
    const char* expectedVuid;
    uint32_t debugLock;
    uint32_t debugErrorCount;
    uint32_t matchedVuidCount;
} GraphicsTestEnv;

static inline void spinLock(uint32_t* lock)
{
#if defined(_MSC_VER)
    while (_InterlockedExchange((volatile long*)lock, 1) != 0) {
    }
#else
    while (__atomic_exchange_n(lock, 1, __ATOMIC_ACQUIRE) != 0) {
    }
#endif // _MSC_VER
}

static inline void spinUnlock(uint32_t* lock)
{
#if defined(_MSC_VER)
    _InterlockedExchange((volatile long*)lock, 0);
#else
    __atomic_store_n(lock, 0, __ATOMIC_RELEASE);
#endif // _MSC_VER
}

static inline void logResultError(
    const char* message,
    PalResult result)
{
    char formatted[256] = {0};
    palFormatResult(result, sizeof(formatted), formatted);
    palLog(nullptr, "%s: %s", message, formatted);
}

static void PAL_CALL onGraphicsDebug(
    void* userData,
    PalDebugMessageSeverity severity,
    PalDebugMessageType type,
    const char* msg)
{
    (void)type;

    GraphicsTestEnv* env = (GraphicsTestEnv*)userData;
    spinLock(&env->debugLock);

    if (severity == PAL_DEBUG_MESSAGE_SEVERITY_ERROR) {
        env->debugErrorCount++;
        if (env->expectedVuid && strstr(msg, env->expectedVuid) != nullptr) {
            env->matchedVuidCount++;
        }
    }

    if (!env->suppressDebugLog) {
        palLog(nullptr, "%s", msg);
    }

    spinUnlock(&env->debugLock);
}

static inline void beginDebugExpectation(
    GraphicsTestEnv* env,
    const char* expectedVuid)
{
    spinLock(&env->debugLock);
    env->expectedVuid = expectedVuid;
    env->debugErrorCount = 0;
    env->matchedVuidCount = 0;
    env->suppressDebugLog = PAL_TRUE;
    spinUnlock(&env->debugLock);
}

static inline PalBool verifyDebugExpectation(GraphicsTestEnv* env)
{
    spinLock(&env->debugLock);
    const char* expected = env->expectedVuid;
    uint32_t totalErrors = env->debugErrorCount;
    uint32_t matchedErrors = env->matchedVuidCount;
    env->suppressDebugLog = PAL_FALSE;
    env->expectedVuid = nullptr;
    spinUnlock(&env->debugLock);

    if (totalErrors != 1 || matchedErrors != 1) {
        palLog(
            nullptr,
            "Debug validation expectation failed for '%s' (totalErrors=%u, matchedErrors=%u)",
            expected ? expected : "NONE",
            totalErrors,
            matchedErrors);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static inline PalBool verifyDebugExpectationConcurrent(GraphicsTestEnv* env)
{
    spinLock(&env->debugLock);
    const char* expected = env->expectedVuid;
    uint32_t totalErrors = env->debugErrorCount;
    uint32_t matchedErrors = env->matchedVuidCount;
    env->suppressDebugLog = PAL_FALSE;
    env->expectedVuid = nullptr;
    spinUnlock(&env->debugLock);

    if (totalErrors == 0 || matchedErrors != totalErrors) {
        palLog(
            nullptr,
            "Concurrent debug expectation failed for '%s' (totalErrors=%u, matchedErrors=%u)",
            expected ? expected : "NONE",
            totalErrors,
            matchedErrors);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static inline const char* getNonEmptyEnv(const char* name)
{
    const char* val = getenv(name); // NOLINT(concurrency-mt-unsafe)
    if (!val || val[0] == '\0') {
        return nullptr;
    }

    return val;
}

static inline PalBool getRequestedAdapterIndex(uint32_t* outIndex)
{
    const char* adapterStr = getNonEmptyEnv("PAL_TEST_ADAPTER");
    if (!adapterStr) {
        return PAL_FALSE;
    }

    char* endPtr = nullptr;
    unsigned long parsed = strtoul(adapterStr, &endPtr, 10);
    if (endPtr != adapterStr && *endPtr == '\0') {
        *outIndex = (uint32_t)parsed;
        return PAL_TRUE;
    }

    palLog(nullptr, "Invalid PAL_TEST_ADAPTER, ignoring override");
    return PAL_FALSE;
}

static inline void trimLine(char* line)
{
    char* comment = strchr(line, '#');
    if (comment) {
        *comment = '\0';
    }

    size_t len = strlen(line);
    while (len > 0 && isspace((unsigned char)line[len - 1])) {
        line[--len] = '\0';
    }

    char* start = line;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }

    if (start != line) {
        memmove(line, start, strlen(start) + 1);
    }
}

static inline PalBool findCustomBackendEntry(const char* name)
{
    char configPath[512];
    snprintf(configPath, sizeof(configPath), "%s/backends.txt", TEST_BACKEND_PATH);

    FILE* file = fopen(configPath, "r");
    if (!file) {
        return PAL_FALSE;
    }

    char line[256];
    PalBool found = PAL_FALSE;
    while (fgets(line, sizeof(line), file)) {
        trimLine(line);
        if (line[0] != '\0' && strcmp(line, name) == 0) {
            found = PAL_TRUE;
            break;
        }
    }

    fclose(file);
    return found;
}

static inline PalBool loadCustomBackend(
    const char* name,
    PalLibrary** library,
    PalGraphicsBackendInfo* info)
{
    char libPath[512];
#if defined(_WIN32)
    int written = snprintf(libPath, sizeof(libPath), "%s/%s/%s.dll", TEST_BACKEND_PATH, name, name);
#else
    int written = snprintf(libPath, sizeof(libPath), "%s/%s/lib%s.so", TEST_BACKEND_PATH, name, name);
#endif

    if (written < 0 || (size_t)written >= sizeof(libPath)) {
        palLog(nullptr, "Path too long for custom backend '%s'", name);
        return PAL_FALSE;
    }

    PalLibrary* lib = palLoadLibrary(libPath);
    if (!lib) {
        palLog(nullptr, "Failed to load custom backend library: %s", libPath);
        return PAL_FALSE;
    }

    PalGetGraphicsBackendInfoFn getBackendInfo = (PalGetGraphicsBackendInfoFn)palGetSymbol(
        lib,
        PAL_GRAPHICS_BACKEND_ENTRY_NAME);

    if (!getBackendInfo) {
        palLog(nullptr, "Missing '%s' in %s", PAL_GRAPHICS_BACKEND_ENTRY_NAME, libPath);
        palFreeLibrary(lib);
        return PAL_FALSE;
    }

    getBackendInfo(info);
    *library = lib;
    return PAL_TRUE;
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

    if (env->customBackendLibrary) {
        palFreeLibrary(env->customBackendLibrary);
    }

    memset(env, 0, sizeof(*env));
}

static inline PalBool createGraphicsTestEnv(
    const GraphicsTestCreateInfo* info,
    GraphicsTestEnv* env)
{
    if (!info || !env) {
        return PAL_FALSE;
    }

    memset(env, 0, sizeof(*env));

    const char* requestedBackend = getNonEmptyEnv("PAL_TEST_BACKEND");
    PalGraphicsBackendInfo customInfo = {0};
    uint32_t customCount = 0;
    const PalGraphicsBackendInfo* customBackends = nullptr;

    if (requestedBackend && findCustomBackendEntry(requestedBackend)) {
        if (!loadCustomBackend(requestedBackend, &env->customBackendLibrary, &customInfo)) {
            return PAL_FALSE;
        }
        customCount = 1;
        customBackends = &customInfo;
    }

    PalGraphicsDebugger debugger = {0};
    debugger.callback = onGraphicsDebug;
    debugger.userData = env;
    debugger.enableGPUValidation = PAL_TRUE;
    debugger.disableDriverValidation = PAL_TRUE;

    PalResult result = palInitGraphics(
        info->enableDebugging ? &debugger : nullptr,
        nullptr,
        customCount,
        customBackends);

    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to initialize graphics system", result);
        destroyGraphicsTestEnv(env);
        return PAL_FALSE;
    }

    uint32_t adapterCount = 0;
    result = palEnumerateAdapters(&adapterCount, nullptr);
    if (result != PAL_RESULT_SUCCESS || adapterCount == 0) {
        palLog(nullptr, "No graphics adapters available");
        destroyGraphicsTestEnv(env);
        return PAL_FALSE;
    }

    if (adapterCount > PAL_MAX_CUSTOM_BACKENDS) {
        adapterCount = PAL_MAX_CUSTOM_BACKENDS;
    }

    PalAdapter* adapters[PAL_MAX_CUSTOM_BACKENDS] = {0};
    result = palEnumerateAdapters(&adapterCount, adapters);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to enumerate adapters", result);
        destroyGraphicsTestEnv(env);
        return PAL_FALSE;
    }

    PalAdapter* matchingAdapters[PAL_MAX_CUSTOM_BACKENDS] = {0};
    uint32_t matchingCount = 0;

    for (uint32_t i = 0; i < adapterCount; i++) {
        if (requestedBackend) {
            PalAdapterInfo adapterInfo = {0};
            palGetAdapterInfo(adapters[i], &adapterInfo);
            if (strcmp(adapterInfo.backendName, requestedBackend) != 0) {
                continue;
            }
        }
        matchingAdapters[matchingCount++] = adapters[i];
    }

    if (matchingCount == 0) {
        palLog(nullptr, "No graphics adapters found for backend '%s'", requestedBackend ? requestedBackend : "Default");
        destroyGraphicsTestEnv(env);
        return PAL_FALSE;
    }

    uint32_t requestedAdapterIdx = 0;
    if (getRequestedAdapterIndex(&requestedAdapterIdx)) {
        if (requestedAdapterIdx >= matchingCount) {
            palLog(
                nullptr,
                "Requested PAL_TEST_ADAPTER=%u out of range (available: %u)",
                requestedAdapterIdx,
                matchingCount);

            destroyGraphicsTestEnv(env);
            return PAL_FALSE;
        }

        PalAdapter* candidate = matchingAdapters[requestedAdapterIdx];
        PalAdapterFeatures features = palGetAdapterFeatures(candidate);
        if ((features & info->requiredFeatures) != info->requiredFeatures) {
            palLog(
                nullptr,
                "Skipping test: adapter %u does not support required features (0x%llx)",
                requestedAdapterIdx,
                (unsigned long long)info->requiredFeatures);

            destroyGraphicsTestEnv(env);
            return PAL_TRUE;
        }

        env->adapter = candidate;

    } else {
        PalAdapter* fallbackCpuAdapter = nullptr;
        for (uint32_t i = 0; i < matchingCount; i++) {
            PalAdapterFeatures features = palGetAdapterFeatures(matchingAdapters[i]);
            if ((features & info->requiredFeatures) == info->requiredFeatures) {
                PalAdapterInfo adapterInfo = {0};
                palGetAdapterInfo(matchingAdapters[i], &adapterInfo);
                if (adapterInfo.type != PAL_ADAPTER_TYPE_CPU) {
                    env->adapter = matchingAdapters[i];
                    break;
                }

                if (!fallbackCpuAdapter) {
                    fallbackCpuAdapter = matchingAdapters[i];
                }
            }
        }

        if (!env->adapter) {
            env->adapter = fallbackCpuAdapter;
        }

        if (!env->adapter) {
            palLog(
                nullptr,
                "Skipping test: no adapter supports required features (0x%llx)",
                (unsigned long long)info->requiredFeatures);

            destroyGraphicsTestEnv(env);
            return PAL_TRUE;
        }
    }

    env->supported = PAL_TRUE;

    result = palCreateDevice(env->adapter, info->requiredFeatures, &env->device);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create device", result);
        destroyGraphicsTestEnv(env);
        return PAL_FALSE;
    }

    env->enabledFeatures = info->requiredFeatures;
    env->supported = PAL_TRUE;

    if (info->createCommandResources) {
        PalAdapterCapabilities caps = {0};
        palGetAdapterCapabilities(env->adapter, &caps);
        PalQueueType queueType = info->preferredQueueType;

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

    if (env->enabledFeatures & PAL_ADAPTER_FEATURE_FENCE_RESET) {
        result = palResetFence(env->fence);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to reset fence", result);
            return PAL_FALSE;
        }
    } else {
        palDestroyFence(env->fence);
        env->fence = nullptr;

        result = palCreateFence(env->device, PAL_FALSE, &env->fence);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to recreate fence", result);
            return PAL_FALSE;
        }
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
    PalDeviceAddress* address)
{
    *buffer = nullptr;
    if (address) {
        *address = 0;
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

    if (address) {
        *address = palGetBufferDeviceAddress(*buffer);
        if (*address == 0) {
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

    char fullpath[512];
    int written = snprintf(fullpath, sizeof(fullpath), "tests/src/graphics/%s", path);
    if (written < 0 || (size_t)written >= sizeof(fullpath)) {
        palLog(nullptr, "Shader path too long: %s", path);
        return nullptr;
    }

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

PalBool verifyNativeHandle(
    uint64_t caps,
    PalNativeHandleType type,
    const void* handle,
    const char* label)
{
    if (!(caps & (1ULL << type)) || !handle) {
        return PAL_TRUE;
    }

    PalNativeHandle native = 0;
    PalResult result = palGetNativeHandle(type, handle, &native);
    if (result != PAL_RESULT_SUCCESS || native == 0) {
        palLog(nullptr, "Failed to extract native handle: %s", label);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

#undef TEST_BACKEND_PATH
#endif // GRAPHICS_TEST_HELPER_H