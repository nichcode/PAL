#include "helper.h"
#include "pal2/graphics/buffer.h"
#include "pal2/graphics/descriptor.h"
#include "pal2/graphics/image.h"
#include "pal2/graphics/pipeline.h"
#include <stdint.h>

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