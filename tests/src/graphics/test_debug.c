#include "helper.h"
#include "pal2/graphics/buffer.h"
#include "pal2/graphics/descriptor.h"
#include "pal2/graphics/image.h"
#include "pal2/graphics/pipeline.h"

#include "pal2/thread/thread.h"
#include <stdint.h>

typedef struct ConcurrentDeviceWorkerData {
    PalDevice* device;
    uint32_t* startLock;
    uint32_t iterations;
} ConcurrentDeviceWorkerData;

static void* concurrentDeviceWorker(void* userData)
{
    ConcurrentDeviceWorkerData* data = (ConcurrentDeviceWorkerData*)userData;

    // Wait until main thread releases startLock
    spinLock(data->startLock);
    spinUnlock(data->startLock);

    PalBufferCreateInfo info = {0};
    info.size = 64;
    info.usages = PAL_BUFFER_USAGE_TRANSFER_SRC;
    info.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY;

    for (uint32_t i = 0; i < data->iterations; i++) {
        PalBuffer* buffer = nullptr;
        if (palCreateBuffer(data->device, &info, &buffer) == PAL_RESULT_SUCCESS && buffer) {
            palDestroyBuffer(buffer);
        }
    }

    return nullptr;
}

static void* offMainThreadEnumerateWorker(void* userData)
{
    (void)userData;

    uint32_t adapterCount = 0;
    palEnumerateAdapters(&adapterCount, nullptr);
    return nullptr;
}

static PalBool testBufferDebugValidation(GraphicsTestEnv* env)
{
    PalBufferCreateInfo createInfo = {0};
    createInfo.size = 128;
    createInfo.usages = PAL_BUFFER_USAGE_STORAGE;
    createInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_MANUAL;

    PalBuffer* buffer = nullptr;
    PalResult result = palCreateBuffer(env->device, &createInfo, &buffer);
    if (result != PAL_RESULT_SUCCESS || !buffer) {
        logResultError("Failed to create manual buffer", result);
        return PAL_FALSE;
    }

    // Mapping an unbound buffer
    void* mapped = nullptr;
    beginDebugExpectation(env, "BUFFER_NOT_BOUND");
    palMapBuffer(buffer, 0, 128, &mapped);
    if (!verifyDebugExpectation(env)) {
        palDestroyBuffer(buffer);
        return PAL_FALSE;
    }

    PalMemoryRequirements reqs = {0};
    palGetBufferMemoryRequirements(buffer, &reqs);

    PalMemoryType selectedType = PAL_MEMORY_TYPE_COUNT;
    for (PalMemoryType type = 0; type < PAL_MEMORY_TYPE_COUNT; type++) {
        if (palIsSupported(reqs.supportedMemoryTypes, type)) {
            selectedType = type;
            break;
        }
    }

    PalMemory* memory = nullptr;
    result = palAllocateMemory(env->device, selectedType, reqs.memoryMask, reqs.size, &memory);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to allocate memory for buffer debug test", result);
        palDestroyBuffer(buffer);
        return PAL_FALSE;
    }

    result = palBindBufferMemory(buffer, memory, 0);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to bind buffer memory", result);
        palDestroyBuffer(buffer);
        palFreeMemory(memory);
        return PAL_FALSE;
    }

    // Binding an already-bound buffer
    beginDebugExpectation(env, "BUFFER_ALREADY_BOUND");
    palBindBufferMemory(buffer, memory, 0);
    if (!verifyDebugExpectation(env)) {
        palDestroyBuffer(buffer);
        palFreeMemory(memory);
        return PAL_FALSE;
    }

    palDestroyBuffer(buffer);
    palFreeMemory(memory);

    // Unmapping a buffer that is not mapped
    PalBufferCreateInfo uploadInfo = {0};
    uploadInfo.size = 64;
    uploadInfo.usages = PAL_BUFFER_USAGE_TRANSFER_SRC;
    uploadInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD;

    PalBuffer* uploadBuffer = nullptr;
    result = palCreateBuffer(env->device, &uploadInfo, &uploadBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create upload buffer", result);
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "BUFFER_NOT_MAPPED");
    palUnmapBuffer(uploadBuffer);
    if (!verifyDebugExpectation(env)) {
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "BUFFER_MAP_RANGE");
    palMapBuffer(uploadBuffer, 32, 64, &mapped);
    if (!verifyDebugExpectation(env)) {
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    // Double-mapping an already-mapped buffer
    result = palMapBuffer(uploadBuffer, 0, 64, &mapped);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to map upload buffer", result);
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "BUFFER_ALREADY_MAPPED");
    palMapBuffer(uploadBuffer, 0, 64, &mapped);
    if (!verifyDebugExpectation(env)) {
        palUnmapBuffer(uploadBuffer);
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    palUnmapBuffer(uploadBuffer);
    palDestroyBuffer(uploadBuffer);
    return PAL_TRUE;
}

static PalBool testImageDebugValidation(GraphicsTestEnv* env)
{
    // Image dimensions exceeding adapter limits
    PalImageCreateInfo badSizeInfo = {0};
    badSizeInfo.type = PAL_IMAGE_TYPE_2D;
    badSizeInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    badSizeInfo.width = UINT32_MAX;
    badSizeInfo.height = 1;
    badSizeInfo.depth = 1;
    badSizeInfo.mipLevelCount = 1;
    badSizeInfo.arrayLayerCount = 1;
    badSizeInfo.sampleCount = PAL_SAMPLE_COUNT_1;
    badSizeInfo.usages = PAL_IMAGE_USAGE_SAMPLED;
    badSizeInfo.memoryUsage = PAL_IMAGE_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalImage* badImage = nullptr;
    beginDebugExpectation(env, "IMAGE_DIMENSIONS_EXCEED_LIMIT");
    palCreateImage(env->device, &badSizeInfo, &badImage);
    if (!verifyDebugExpectation(env)) {
        if (badImage) {
            palDestroyImage(badImage);
        }
        return PAL_FALSE;
    }

    // Incompatible image view type (CUBE view on a 1D image)
    PalImageCreateInfo img1DInfo = {0};
    img1DInfo.type = PAL_IMAGE_TYPE_1D;
    img1DInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    img1DInfo.width = 16;
    img1DInfo.height = 1;
    img1DInfo.depth = 1;
    img1DInfo.mipLevelCount = 1;
    img1DInfo.arrayLayerCount = 1;
    img1DInfo.sampleCount = PAL_SAMPLE_COUNT_1;
    img1DInfo.usages = PAL_IMAGE_USAGE_SAMPLED;
    img1DInfo.memoryUsage = PAL_IMAGE_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalImage* img1D = nullptr;
    PalResult result = palCreateImage(env->device, &img1DInfo, &img1D);
    if (result != PAL_RESULT_SUCCESS || !img1D) {
        logResultError("Failed to create 1D image for view validation test", result);
        return PAL_FALSE;
    }

    PalImageViewCreateInfo badViewInfo = {0};
    badViewInfo.type = PAL_IMAGE_VIEW_TYPE_CUBE;
    badViewInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    badViewInfo.subresourceRange.aspect = PAL_IMAGE_ASPECT_COLOR;
    badViewInfo.subresourceRange.startMipLevel = 0;
    badViewInfo.subresourceRange.mipLevelCount = 1;
    badViewInfo.subresourceRange.startArrayLayer = 0;
    badViewInfo.subresourceRange.arrayLayerCount = 1;

    PalImageView* badView = nullptr;
    beginDebugExpectation(env, "IMAGE_VIEW_TYPE_INCOMPATIBLE");
    palCreateImageView(env->device, img1D, &badViewInfo, &badView);
    if (!verifyDebugExpectation(env)) {
        if (badView) {
            palDestroyImageView(badView);
        }
        palDestroyImage(img1D);
        return PAL_FALSE;
    }

    palDestroyImage(img1D);
    return PAL_TRUE;
}

static PalBool testSyncDebugValidation(GraphicsTestEnv* env)
{
    // Resetting a fence when PAL_ADAPTER_FEATURE_FENCE_RESET was not enabled on device
    beginDebugExpectation(env, "FENCE_RESET_NOT_ENABLED");
    palResetFence(env->fence);
    if (!verifyDebugExpectation(env)) {
        return PAL_FALSE;
    }

    // Timeline semaphore operations on a binary semaphore
    PalSemaphore* binarySemaphore = nullptr;
    PalResult result = palCreateSemaphore(env->device, PAL_FALSE, &binarySemaphore);
    if (result != PAL_RESULT_SUCCESS || !binarySemaphore) {
        logResultError("Failed to create binary semaphore", result);
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "SEMAPHORE_NOT_TIMELINE");
    palWaitSemaphore(binarySemaphore, 1, 0);
    if (!verifyDebugExpectation(env)) {
        palDestroySemaphore(binarySemaphore);
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "SEMAPHORE_NOT_TIMELINE");
    palSignalSemaphore(binarySemaphore, nullptr, 1);
    if (!verifyDebugExpectation(env)) {
        palDestroySemaphore(binarySemaphore);
        return PAL_FALSE;
    }

    uint64_t semValue = 0;
    beginDebugExpectation(env, "SEMAPHORE_NOT_TIMELINE");
    palGetSemaphoreValue(binarySemaphore, &semValue);
    if (!verifyDebugExpectation(env)) {
        palDestroySemaphore(binarySemaphore);
        return PAL_FALSE;
    }

    palDestroySemaphore(binarySemaphore);
    return PAL_TRUE;
}

static PalBool testCommandBufferDebugValidation(GraphicsTestEnv* env)
{
    // Calling palCmdEnd when not recording
    beginDebugExpectation(env, "CMDBUFFER_NOT_RECORDING");
    palCmdEnd(env->cmdBuffer);
    if (!verifyDebugExpectation(env)) {
        return PAL_FALSE;
    }

    // Drawing without a bound graphics pipeline
    if (!beginOneTimeCommands(env)) {
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "PIPELINE_NOT_BOUND");
    palCmdDraw(env->cmdBuffer, 3, 1, 0, 0);
    if (!verifyDebugExpectation(env)) {
        palCmdEnd(env->cmdBuffer);
        return PAL_FALSE;
    }

    // Submitting a command buffer that is still recording
    PalCommandBufferSubmitInfo submitInfo = {0};
    submitInfo.cmdBuffer = env->cmdBuffer;

    beginDebugExpectation(env, "CMDBUFFER_RECORDING");
    palSubmitCommandBuffer(env->queue, &submitInfo);
    if (!verifyDebugExpectation(env)) {
        palCmdEnd(env->cmdBuffer);
        return PAL_FALSE;
    }

    // Calling palCmdBegin while already recording
    beginDebugExpectation(env, "CMDBUFFER_NOT_INITIAL_OR_RESET");
    palCmdBegin(env->cmdBuffer, nullptr);
    if (!verifyDebugExpectation(env)) {
        palCmdEnd(env->cmdBuffer);
        return PAL_FALSE;
    }

    if (palCmdEnd(env->cmdBuffer) != PAL_RESULT_SUCCESS) {
        return PAL_FALSE;
    }

    // Secondary command buffer rules
    PalCommandBuffer* secondaryCmd = nullptr;
    PalResult result = palAllocateCommandBuffer(
        env->device,
        env->cmdPool,
        PAL_COMMAND_BUFFER_TYPE_SECONDARY,
        &secondaryCmd);

    if (result != PAL_RESULT_SUCCESS || !secondaryCmd) {
        logResultError("Failed to allocate secondary command buffer", result);
        return PAL_FALSE;
    }

    // Calling a primary-only command (palCmdBeginRendering) on a secondary command buffer
    result = palCmdBegin(secondaryCmd, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palFreeCommandBuffer(secondaryCmd);
        return PAL_FALSE;
    }

    PalRenderingInfo renderingInfo = {0};
    beginDebugExpectation(env, "CMDBUFFER_NOT_PRIMARY");
    palCmdBeginRendering(secondaryCmd, &renderingInfo);
    if (!verifyDebugExpectation(env)) {
        palCmdEnd(secondaryCmd);
        palFreeCommandBuffer(secondaryCmd);
        return PAL_FALSE;
    }

    // Executing a secondary command buffer that is not executable (still recording)
    if (!beginOneTimeCommands(env)) {
        palCmdEnd(secondaryCmd);
        palFreeCommandBuffer(secondaryCmd);
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "CMDBUFFER_NOT_EXECUTABLE");
    palCmdExecuteCommandBuffer(env->cmdBuffer, secondaryCmd);
    if (!verifyDebugExpectation(env)) {
        palCmdEnd(env->cmdBuffer);
        palCmdEnd(secondaryCmd);
        palFreeCommandBuffer(secondaryCmd);
        return PAL_FALSE;
    }

    palCmdEnd(env->cmdBuffer);
    palCmdEnd(secondaryCmd);
    palFreeCommandBuffer(secondaryCmd);
    return PAL_TRUE;
}

static PalBool testLifecycleLeakValidation(GraphicsTestEnv* env)
{
    // Destroying a command pool while a command buffer is still allocated
    PalCommandPool* tempPool = nullptr;
    PalResult result = palCreateCommandPool(env->device, env->queue, &tempPool);
    if (result != PAL_RESULT_SUCCESS || !tempPool) {
        logResultError("Failed to create temp command pool", result);
        return PAL_FALSE;
    }

    PalCommandBuffer* leakedCmd = nullptr;
    result = palAllocateCommandBuffer(env->device, tempPool, PAL_COMMAND_BUFFER_TYPE_PRIMARY, &leakedCmd);
    if (result != PAL_RESULT_SUCCESS || !leakedCmd) {
        logResultError("Failed to allocate temp command buffer", result);
        palDestroyCommandPool(tempPool);
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "COMMAND_POOL_BUFFERS_NOT_FREED");
    palDestroyCommandPool(tempPool);
    if (!verifyDebugExpectation(env)) {
        palFreeCommandBuffer(leakedCmd);
        palDestroyCommandPool(tempPool);
        return PAL_FALSE;
    }

    // Clean up properly afterward
    palFreeCommandBuffer(leakedCmd);
    palDestroyCommandPool(tempPool);

    // Destroying a device while a child object (buffer) is still alive
    PalDevice* tempDevice = nullptr;
    result = palCreateDevice(env->adapter, 0, &tempDevice);
    if (result != PAL_RESULT_SUCCESS || !tempDevice) {
        logResultError("Failed to create temp device", result);
        return PAL_FALSE;
    }

    PalBufferCreateInfo bufInfo = {0};
    bufInfo.size = 64;
    bufInfo.usages = PAL_BUFFER_USAGE_TRANSFER_SRC;
    bufInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalBuffer* leakedBuffer = nullptr;
    result = palCreateBuffer(tempDevice, &bufInfo, &leakedBuffer);
    if (result != PAL_RESULT_SUCCESS || !leakedBuffer) {
        logResultError("Failed to create temp buffer", result);
        palDestroyDevice(tempDevice);
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "DEVICE_CHILD_OBJECTS_ALIVE");
    palDestroyDevice(tempDevice);
    if (!verifyDebugExpectation(env)) {
        palDestroyBuffer(leakedBuffer);
        palDestroyDevice(tempDevice);
        return PAL_FALSE;
    }

    // Clean up properly afterward
    palDestroyBuffer(leakedBuffer);
    palDestroyDevice(tempDevice);
    return PAL_TRUE;
}

static PalBool testConcurrentAccessValidation(GraphicsTestEnv* env)
{
    const uint32_t threadCount = 2;
    const uint32_t iterations = 500;
    uint32_t startLock = 0;

    ConcurrentDeviceWorkerData workerData = {
        .device = env->device,
        .startLock = &startLock,
        .iterations = iterations,
    };

    beginDebugExpectation(env, "DEVICE_CONCURRENT_ACCESS");
    spinLock(&startLock);

    PalThread* threads[2] = {0};
    for (uint32_t i = 0; i < threadCount; i++) {
        PalThreadCreateInfo threadInfo = {
            .entry = concurrentDeviceWorker,
            .arg = &workerData,
        };

        PalResult res = palCreateThread(&threadInfo, &threads[i]);
        if (res != PAL_RESULT_SUCCESS) {
            logResultError("Failed to create worker thread", res);
            spinUnlock(&startLock);
            for (uint32_t j = 0; j < i; j++) {
                palJoinThread(threads[j], nullptr);
            }
            return PAL_FALSE;
        }
    }

    // Release both threads simultaneously
    spinUnlock(&startLock);

    for (uint32_t i = 0; i < threadCount; i++) {
        palJoinThread(threads[i], nullptr);
    }

    if (!verifyDebugExpectationConcurrent(env)) {
        return PAL_FALSE;
    }

    PalBufferCreateInfo info = {0};
    info.size = 64;
    info.usages = PAL_BUFFER_USAGE_TRANSFER_SRC;
    info.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalBuffer* checkBuffer = nullptr;
    PalResult result = palCreateBuffer(env->device, &info, &checkBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Sequential palCreateBuffer failed after concurrent access test", result);
        return PAL_FALSE;
    }

    palDestroyBuffer(checkBuffer);
    return PAL_TRUE;
}

static PalBool testMainThreadValidation(GraphicsTestEnv* env)
{
    beginDebugExpectation(env, "NOT_MAIN_THREAD");

    PalThread* worker = nullptr;
    PalThreadCreateInfo threadInfo = {
        .entry = offMainThreadEnumerateWorker,
        .arg = nullptr,
    };

    PalResult res = palCreateThread(&threadInfo, &worker);
    if (res != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create worker thread for main-thread validation test", res);
        return PAL_FALSE;
    }

    palJoinThread(worker, nullptr);

    return verifyDebugExpectation(env);
}

static PalBool testDescriptorAndPipelineDebugValidation(GraphicsTestEnv* env)
{
    PalDescriptorSetLayoutBinding bindingA = {
        .descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
    };

    PalDescriptorSetLayoutCreateInfo layoutInfoA = {
        .bindingCount = 1,
        .bindings = &bindingA,
    };

    PalDescriptorSetLayout* layoutA = nullptr;
    if (palCreateDescriptorSetLayout(env->device, &layoutInfoA, &layoutA) != PAL_RESULT_SUCCESS) {
        return PAL_FALSE;
    }

    PalDescriptorSetLayoutBinding bindingB = {
        .descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .descriptorCount = 1,
    };

    PalDescriptorSetLayoutCreateInfo layoutInfoB = {
        .bindingCount = 1,
        .bindings = &bindingB,
    };

    PalDescriptorSetLayout* layoutB = nullptr;
    if (palCreateDescriptorSetLayout(env->device, &layoutInfoB, &layoutB) != PAL_RESULT_SUCCESS) {
        palDestroyDescriptorSetLayout(layoutA);
        return PAL_FALSE;
    }

    PalPipelineLayoutCreateInfo pipeLayoutInfo = {
        .descriptorSetLayoutCount = 1,
        .descriptorSetLayouts = &layoutA,
    };

    PalPipelineLayout* pipeLayout = nullptr;
    if (palCreatePipelineLayout(env->device, &pipeLayoutInfo, &pipeLayout) != PAL_RESULT_SUCCESS) {
        palDestroyDescriptorSetLayout(layoutB);
        palDestroyDescriptorSetLayout(layoutA);
        return PAL_FALSE;
    }

    PalDescriptorPoolBindingSize poolSize = {
        .descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        .bindingCount = 1,
    };

    PalDescriptorPoolCreateInfo poolInfo = {
        .maxDescriptorSets = 1,
        .bindingSizeCount = 1,
        .bindingSizes = &poolSize,
    };

    PalDescriptorPool* descPool = nullptr;
    if (palCreateDescriptorPool(env->device, &poolInfo, &descPool) != PAL_RESULT_SUCCESS) {
        palDestroyPipelineLayout(pipeLayout);
        palDestroyDescriptorSetLayout(layoutB);
        palDestroyDescriptorSetLayout(layoutA);
        return PAL_FALSE;
    }

    PalDescriptorSet* descSetB = nullptr;
    if (palAllocateDescriptorSet(env->device, descPool, layoutB, &descSetB) != PAL_RESULT_SUCCESS) {
        palDestroyDescriptorPool(descPool);
        palDestroyPipelineLayout(pipeLayout);
        palDestroyDescriptorSetLayout(layoutB);
        palDestroyDescriptorSetLayout(layoutA);
        return PAL_FALSE;
    }

    // Binding descSetB when no pipeline is bound must trigger PIPELINE_NOT_BOUND
    if (!beginOneTimeCommands(env)) {
        palDestroyDescriptorPool(descPool);
        palDestroyPipelineLayout(pipeLayout);
        palDestroyDescriptorSetLayout(layoutB);
        palDestroyDescriptorSetLayout(layoutA);
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "PIPELINE_NOT_BOUND");
    palCmdBindDescriptorSet(env->cmdBuffer, 0, descSetB);
    PalBool ok = verifyDebugExpectation(env);

    palCmdEnd(env->cmdBuffer);
    palDestroyDescriptorPool(descPool);
    palDestroyPipelineLayout(pipeLayout);
    palDestroyDescriptorSetLayout(layoutB);
    palDestroyDescriptorSetLayout(layoutA);
    return ok;
}

static PalBool testShaderEntryValidation(GraphicsTestEnv* env)
{
    PalAdapterInfo adapterInfo = {0};
    palGetAdapterInfo(env->adapter, &adapterInfo);

    const char* path = nullptr;
    if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_SPIRV) {
        path = "shaders/spirv/compute_reflection.spv";
    } else if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_DXIL) {
        path = "shaders/dxil/compute_reflection.dxil";
    } else {
        return PAL_TRUE;
    }

    uint32_t codeSize = 0;
    void* code = loadTestShaderFile(path, &codeSize);
    if (!code) {
        return PAL_FALSE;
    }

    beginDebugExpectation(env, "SHADER_ENTRY_NAME_TOO_LONG");

    PalShaderEntryInfo longEntry = {0};
    longEntry.entryName = "this_entry_point_name_is_definitely_longer_than_thirty_two_bytes";
    longEntry.stage = PAL_SHADER_STAGE_COMPUTE;

    PalShaderCreateInfo createInfo = {0};
    createInfo.code = code;
    createInfo.entries = &longEntry;
    createInfo.codeSize = codeSize;
    createInfo.entryCount = 1;

    PalShader* shader = nullptr;
    PalResult result = palCreateShader(env->device, &createInfo, &shader);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palFree(nullptr, code);
        if (shader) {
            palDestroyShader(shader);
        }

        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for SHADER_ENTRY_NAME_TOO_LONG");
        return PAL_FALSE;
    }

    if (!verifyDebugExpectation(env)) {
        palFree(nullptr, code);
        return PAL_FALSE;
    }

    if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_SPIRV) {
        beginDebugExpectation(env, "SHADER_ENTRY_POINT_NOT_FOUND");

        PalShaderEntryInfo missingEntry = {0};
        missingEntry.entryName = "NonExistentEntry";
        missingEntry.stage = PAL_SHADER_STAGE_COMPUTE;

        createInfo.entries = &missingEntry;

        result = palCreateShader(env->device, &createInfo, &shader);
        if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
            palFree(nullptr, code);
            if (shader) {
                palDestroyShader(shader);
            }

            palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_OPERATION for SHADER_ENTRY_POINT_NOT_FOUND");
            return PAL_FALSE;
        }

        if (!verifyDebugExpectation(env)) {
            palFree(nullptr, code);
            return PAL_FALSE;
        }
    }

    palFree(nullptr, code);
    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running graphics debug test...");

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = 0,
        .preferredQueueType = PAL_QUEUE_TYPE_GRAPHICS,
        .createCommandResources = PAL_TRUE,
        .enableDebugging = PAL_TRUE,
    };

    GraphicsTestEnv env = {0};
    if (!createGraphicsTestEnv(&createInfo, &env)) {
        return -1;
    }

    if (!env.supported) {
        return 0;
    }

    int ret = 0;

    if (!testBufferDebugValidation(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testImageDebugValidation(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testSyncDebugValidation(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testCommandBufferDebugValidation(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testLifecycleLeakValidation(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testConcurrentAccessValidation(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testMainThreadValidation(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testDescriptorAndPipelineDebugValidation(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testShaderEntryValidation(&env)) {
        ret = -1;
        goto cleanup;
    }

cleanup:
    destroyGraphicsTestEnv(&env);
    return ret;
}