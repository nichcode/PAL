#include "helper_graphics_test.h"
#include "pal2/core/log.h"
#include "pal2/graphics/memory.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BACKEND_PATH "custom_backends"
#define MAX_TEST_ADAPTERS 16

static void logResultError(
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
    (void)userData;
    (void)severity;
    (void)type;

    palLog(nullptr, msg);
}

static const char* getNonEmptyEnv(const char* name)
{
    const char* val = getenv(name);
    if (!val || val[0] == '\0') {
        return nullptr;
    }

    return val;
}

static PalBool getRequestedAdapterIndex(uint32_t* outIndex)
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

static void trimLine(char* line)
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

static PalBool findCustomBackendEntry(const char* name)
{
    char configPath[512];
    snprintf(configPath, sizeof(configPath), "%s/backends.txt", BACKEND_PATH);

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

static PalBool loadCustomBackend(
    const char* name,
    PalLibrary** library,
    PalGraphicsBackendInfo* info)
{
    char libPath[512];
#if defined(_WIN32)
    int written = snprintf(libPath, sizeof(libPath), "%s/%s/%s.dll", BACKEND_PATH, name, name);
#else
    int written = snprintf(libPath, sizeof(libPath), "%s/%s/lib%s.so", BACKEND_PATH, name, name);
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

void destroyGraphicsTestEnv(GraphicsTestEnv* env)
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

PalBool createGraphicsTestEnv(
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
    debugger.enableGPUValidation = PAL_TRUE;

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

    if (adapterCount > MAX_TEST_ADAPTERS) {
        adapterCount = MAX_TEST_ADAPTERS;
    }

    PalAdapter* adapters[MAX_TEST_ADAPTERS] = {0};
    result = palEnumerateAdapters(&adapterCount, adapters);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to enumerate adapters", result);
        destroyGraphicsTestEnv(env);
        return PAL_FALSE;
    }

    PalAdapter* matchingAdapters[MAX_TEST_ADAPTERS] = {0};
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
        PalAdapter* firstAdapter = nullptr;
        for (uint32_t i = 0; i < matchingCount; i++) {
            PalAdapterFeatures features = palGetAdapterFeatures(matchingAdapters[i]);
            if ((features & info->requiredFeatures) == info->requiredFeatures) {
                if (!firstAdapter) {
                    firstAdapter = matchingAdapters[i];
                    continue;

                } else {
                    PalAdapterInfo adapterInfo = {0};
                    palGetAdapterInfo(matchingAdapters[i], &adapterInfo);
                    if (adapterInfo.type != PAL_ADAPTER_TYPE_CPU) {
                        env->adapter = matchingAdapters[i];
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

PalBool beginOneTimeCommands(GraphicsTestEnv* env)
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

PalBool submitAndWaitCommands(GraphicsTestEnv* env)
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

PalBool uploadToTestBuffer(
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

PalBool createTestBuffer(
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

void* loadTestShaderFile(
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

PalBool createTestShaderFromFile(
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