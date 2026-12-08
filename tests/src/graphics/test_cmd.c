#include "helper.h"
#include <string.h>

static PalBool testBuildWorkGroupInfo(void)
{
    PalWorkGroupBuildData buildData = {0};
    buildData.workCount[0] = 200;
    buildData.workCount[1] = 100;
    buildData.workCount[2] = 1;

    buildData.workGroupSize[0] = 8;
    buildData.workGroupSize[1] = 8;
    buildData.workGroupSize[2] = 1;

    buildData.workGroupCount[0] = 16;
    buildData.workGroupCount[1] = 16;
    buildData.workGroupCount[2] = 1;

    uint32_t count = 0;
    palBuildWorkGroupInfo(&buildData, &count, nullptr);
    if (count == 0) {
        palLog(nullptr, "palBuildWorkGroupInfo returned 0 work group infos");
        return PAL_FALSE;
    }

    PalWorkGroupInfo* infos = palAllocate(nullptr, sizeof(PalWorkGroupInfo) * count, 0);
    if (!infos) {
        palLog(nullptr, "Failed to allocate memory for PalWorkGroupInfo array");
        return PAL_FALSE;
    }

    uint32_t queriedCount = count;
    palBuildWorkGroupInfo(&buildData, &queriedCount, infos);
    if (queriedCount != count) {
        palLog(nullptr, "palBuildWorkGroupInfo count mismatch");
        palFree(nullptr, infos);
        return PAL_FALSE;
    }

    for (uint32_t i = 0; i < queriedCount; i++) {
        if (infos[i].workGroupCount[0] == 0 || infos[i].workGroupCount[1] == 0 || infos[i].workGroupCount[2] == 0) {
            palLog(nullptr, "palBuildWorkGroupInfo produced zero workGroupCount at index %u", i);
            palFree(nullptr, infos);
            return PAL_FALSE;
        }
    }

    // If count is 0 and infos is nullptr, the function does nothing
    uint32_t zeroCount = 0;
    palBuildWorkGroupInfo(&buildData, &zeroCount, nullptr);

    palFree(nullptr, infos);
    return PAL_TRUE;
}

static PalBool testBufferCopyAndReadback(GraphicsTestEnv* env)
{
    const uint32_t elementCount = 16;
    const uint64_t bufferSize = sizeof(uint32_t) * elementCount;

    uint32_t srcData[16] = {0};
    for (uint32_t i = 0; i < elementCount; i++) {
        srcData[i] = (i + 1) * 100U;
    }

    PalBuffer* uploadBuffer = nullptr;
    if (!createTestBuffer(
            env->device,
            bufferSize,
            PAL_BUFFER_USAGE_TRANSFER_SRC,
            PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD,
            srcData,
            &uploadBuffer,
            nullptr)) {
        return PAL_FALSE;
    }

    PalBuffer* gpuBuffer = nullptr;
    if (!createTestBuffer(
            env->device,
            bufferSize,
            PAL_BUFFER_USAGE_TRANSFER_SRC | PAL_BUFFER_USAGE_TRANSFER_DST,
            PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY,
            nullptr,
            &gpuBuffer,
            nullptr)) {
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    PalBuffer* readbackBuffer = nullptr;
    if (!createTestBuffer(
            env->device,
            bufferSize,
            PAL_BUFFER_USAGE_TRANSFER_DST,
            PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_READBACK,
            nullptr,
            &readbackBuffer,
            nullptr)) {
        palDestroyBuffer(gpuBuffer);
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    if (!beginOneTimeCommands(env)) {
        palDestroyBuffer(readbackBuffer);
        palDestroyBuffer(gpuBuffer);
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    PalBufferCopyInfo copyToGpu = {0};
    copyToGpu.size = bufferSize;
    copyToGpu.srcOffset = 0;
    copyToGpu.dstOffset = 0;
    palCmdCopyBuffer(env->cmdBuffer, gpuBuffer, uploadBuffer, &copyToGpu);

    PalBarrierInfo gpuBarrier = {0};
    gpuBarrier.oldState = PAL_USAGE_STATE_TRANSFER_WRITE;
    gpuBarrier.newState = PAL_USAGE_STATE_TRANSFER_READ;
    gpuBarrier.srcStages = PAL_PIPELINE_STAGE_TRANSFER;
    gpuBarrier.dstStages = PAL_PIPELINE_STAGE_TRANSFER;
    palCmdBufferBarrier(env->cmdBuffer, gpuBuffer, &gpuBarrier);

    PalBufferCopyInfo copyToReadback = {0};
    copyToReadback.size = bufferSize;
    copyToReadback.srcOffset = 0;
    copyToReadback.dstOffset = 0;
    palCmdCopyBuffer(env->cmdBuffer, readbackBuffer, gpuBuffer, &copyToReadback);

    PalBarrierInfo hostBarrier = {0};
    hostBarrier.oldState = PAL_USAGE_STATE_TRANSFER_WRITE;
    hostBarrier.newState = PAL_USAGE_STATE_HOST_READ;
    hostBarrier.srcStages = PAL_PIPELINE_STAGE_TRANSFER;
    hostBarrier.dstStages = PAL_PIPELINE_STAGE_HOST;
    palCmdBufferBarrier(env->cmdBuffer, readbackBuffer, &hostBarrier);

    if (!submitAndWaitCommands(env)) {
        palDestroyBuffer(readbackBuffer);
        palDestroyBuffer(gpuBuffer);
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    void* mapped = nullptr;
    PalResult result = palMapBuffer(readbackBuffer, 0, bufferSize, &mapped);
    if (result != PAL_RESULT_SUCCESS || !mapped) {
        logResultError("Failed to map readback buffer", result);
        palDestroyBuffer(readbackBuffer);
        palDestroyBuffer(gpuBuffer);
        palDestroyBuffer(uploadBuffer);
        return PAL_FALSE;
    }

    const uint32_t* readData = (const uint32_t*)mapped;
    for (uint32_t i = 0; i < elementCount; i++) {
        if (readData[i] != srcData[i]) {
            palLog(nullptr, "Buffer copy mismatch at index %u: expected %u, got %u", i, srcData[i], readData[i]);
            palUnmapBuffer(readbackBuffer);
            palDestroyBuffer(readbackBuffer);
            palDestroyBuffer(gpuBuffer);
            palDestroyBuffer(uploadBuffer);
            return PAL_FALSE;
        }
    }

    palUnmapBuffer(readbackBuffer);
    palDestroyBuffer(readbackBuffer);
    palDestroyBuffer(gpuBuffer);
    palDestroyBuffer(uploadBuffer);
    return PAL_TRUE;
}

static PalBool testImageCopyAndBarriers(GraphicsTestEnv* env)
{
    const PalFormat format = PAL_FORMAT_R8G8B8A8_UNORM;
    if (!palIsFormatSupported(env->adapter, format)) {
        return PAL_TRUE;
    }

    PalImageUsages supportedUsages = palQueryFormatImageUsages(env->adapter, format);
    const PalImageUsages requiredUsages = PAL_IMAGE_USAGE_TRANSFER_SRC | PAL_IMAGE_USAGE_TRANSFER_DST;
    if ((supportedUsages & requiredUsages) != requiredUsages) {
        return PAL_TRUE;
    }

    const uint32_t width = 4;
    const uint32_t height = 4;

    PalImageCreateInfo imageInfo = {0};
    imageInfo.usages = requiredUsages;
    imageInfo.width = width;
    imageInfo.height = height;
    imageInfo.depth = 1;
    imageInfo.arrayLayerCount = 1;
    imageInfo.mipLevelCount = 1;
    imageInfo.sampleCount = PAL_SAMPLE_COUNT_1;
    imageInfo.type = PAL_IMAGE_TYPE_2D;
    imageInfo.format = format;
    imageInfo.memoryUsage = PAL_IMAGE_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalImage* srcImage = nullptr;
    PalResult result = palCreateImage(env->device, &imageInfo, &srcImage);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create source image", result);
        return PAL_FALSE;
    }

    PalImage* dstImage = nullptr;
    result = palCreateImage(env->device, &imageInfo, &dstImage);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create destination image", result);
        palDestroyImage(srcImage);
        return PAL_FALSE;
    }

    PalBufferImageCopyInfo stagingCopyInfo = {0};
    stagingCopyInfo.bufferOffset = 0;
    stagingCopyInfo.imageAspect = PAL_IMAGE_ASPECT_COLOR;
    stagingCopyInfo.bufferRowLength = width;
    stagingCopyInfo.bufferImageHeight = height;
    stagingCopyInfo.ImageMipLevel = 0;
    stagingCopyInfo.ImageStartArrayLayer = 0;
    stagingCopyInfo.ImageArrayLayerCount = 1;
    stagingCopyInfo.imageOffsetX = 0;
    stagingCopyInfo.imageOffsetY = 0;
    stagingCopyInfo.imageOffsetZ = 0;
    stagingCopyInfo.imageWidth = width;
    stagingCopyInfo.imageHeight = height;
    stagingCopyInfo.imageDepth = 1;

    PalImageStagingRequirements stagingReqs = {0};
    palComputeImageStagingRequirements(env->device, format, &stagingCopyInfo, &stagingReqs);
    stagingCopyInfo.bufferRowLength = stagingReqs.bufferRowLength;
    stagingCopyInfo.bufferImageHeight = stagingReqs.bufferImageHeight;

    uint8_t srcPixels[4 * 4 * 4] = {0};
    for (uint32_t i = 0; i < (uint32_t)sizeof(srcPixels); i++) {
        srcPixels[i] = (uint8_t)(i + 1);
    }

    PalBuffer* uploadBuffer = nullptr;
    if (!createTestBuffer(
            env->device,
            stagingReqs.bufferSize,
            PAL_BUFFER_USAGE_TRANSFER_SRC,
            PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD,
            nullptr,
            &uploadBuffer,
            nullptr)) {
        palDestroyImage(dstImage);
        palDestroyImage(srcImage);
        return PAL_FALSE;
    }

    void* mappedUpload = nullptr;
    result = palMapBuffer(uploadBuffer, 0, stagingReqs.bufferSize, &mappedUpload);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to map upload staging buffer", result);
        palDestroyBuffer(uploadBuffer);
        palDestroyImage(dstImage);
        palDestroyImage(srcImage);
        return PAL_FALSE;
    }

    palWriteImageStaging(env->device, format, &stagingCopyInfo, srcPixels, mappedUpload);
    palUnmapBuffer(uploadBuffer);

    PalBuffer* readbackBuffer = nullptr;
    if (!createTestBuffer(
            env->device,
            stagingReqs.bufferSize,
            PAL_BUFFER_USAGE_TRANSFER_DST,
            PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_READBACK,
            nullptr,
            &readbackBuffer,
            nullptr)) {
        palDestroyBuffer(uploadBuffer);
        palDestroyImage(dstImage);
        palDestroyImage(srcImage);
        return PAL_FALSE;
    }

    if (!beginOneTimeCommands(env)) {
        palDestroyBuffer(readbackBuffer);
        palDestroyBuffer(uploadBuffer);
        palDestroyImage(dstImage);
        palDestroyImage(srcImage);
        return PAL_FALSE;
    }

    PalImageSubresourceRange subresourceRange = {0};
    subresourceRange.aspect = PAL_IMAGE_ASPECT_COLOR;
    subresourceRange.startMipLevel = 0;
    subresourceRange.mipLevelCount = 1;
    subresourceRange.startArrayLayer = 0;
    subresourceRange.layerArrayCount = 1;

    PalBarrierInfo toTransferDst = {0};
    toTransferDst.oldState = PAL_USAGE_STATE_UNDEFINED;
    toTransferDst.newState = PAL_USAGE_STATE_TRANSFER_WRITE;
    toTransferDst.srcStages = PAL_PIPELINE_STAGE_NONE;
    toTransferDst.dstStages = PAL_PIPELINE_STAGE_TRANSFER;
    palCmdImageBarrier(env->cmdBuffer, srcImage, &subresourceRange, &toTransferDst);
    palCmdImageBarrier(env->cmdBuffer, dstImage, &subresourceRange, &toTransferDst);

    palCmdCopyBufferToImage(env->cmdBuffer, srcImage, uploadBuffer, &stagingCopyInfo);

    PalBarrierInfo srcToTransferRead = {0};
    srcToTransferRead.oldState = PAL_USAGE_STATE_TRANSFER_WRITE;
    srcToTransferRead.newState = PAL_USAGE_STATE_TRANSFER_READ;
    srcToTransferRead.srcStages = PAL_PIPELINE_STAGE_TRANSFER;
    srcToTransferRead.dstStages = PAL_PIPELINE_STAGE_TRANSFER;
    palCmdImageBarrier(env->cmdBuffer, srcImage, &subresourceRange, &srcToTransferRead);

    PalImageCopyInfo imageCopyInfo = {0};
    imageCopyInfo.aspect = PAL_IMAGE_ASPECT_COLOR;
    imageCopyInfo.dstMipLevel = 0;
    imageCopyInfo.srcMipLevel = 0;
    imageCopyInfo.dstStartArrayLayer = 0;
    imageCopyInfo.srcStartArrayLayer = 0;
    imageCopyInfo.arrayLayerCount = 1;
    imageCopyInfo.width = width;
    imageCopyInfo.height = height;
    imageCopyInfo.depth = 1;
    palCmdCopyImage(env->cmdBuffer, dstImage, srcImage, &imageCopyInfo);

    PalBarrierInfo dstToTransferRead = {0};
    dstToTransferRead.oldState = PAL_USAGE_STATE_TRANSFER_WRITE;
    dstToTransferRead.newState = PAL_USAGE_STATE_TRANSFER_READ;
    dstToTransferRead.srcStages = PAL_PIPELINE_STAGE_TRANSFER;
    dstToTransferRead.dstStages = PAL_PIPELINE_STAGE_TRANSFER;
    palCmdImageBarrier(env->cmdBuffer, dstImage, &subresourceRange, &dstToTransferRead);

    palCmdCopyImageToBuffer(env->cmdBuffer, readbackBuffer, dstImage, &stagingCopyInfo);

    if (!submitAndWaitCommands(env)) {
        palDestroyBuffer(readbackBuffer);
        palDestroyBuffer(uploadBuffer);
        palDestroyImage(dstImage);
        palDestroyImage(srcImage);
        return PAL_FALSE;
    }

    void* mappedReadback = nullptr;
    result = palMapBuffer(readbackBuffer, 0, stagingReqs.bufferSize, &mappedReadback);
    if (result != PAL_RESULT_SUCCESS || !mappedReadback) {
        logResultError("Failed to map image readback buffer", result);
        palDestroyBuffer(readbackBuffer);
        palDestroyBuffer(uploadBuffer);
        palDestroyImage(dstImage);
        palDestroyImage(srcImage);
        return PAL_FALSE;
    }

    const uint8_t* readPixels = (const uint8_t*)mappedReadback;
    const uint32_t rowBytes = width * 4;
    const uint32_t strideBytes = stagingReqs.bufferRowLength * 4;
    for (uint32_t y = 0; y < height; y++) {
        if (memcmp(readPixels + y * strideBytes, srcPixels + y * rowBytes, rowBytes) != 0) {
            palLog(nullptr, "Image copy pixel mismatch on row %u", y);
            palUnmapBuffer(readbackBuffer);
            palDestroyBuffer(readbackBuffer);
            palDestroyBuffer(uploadBuffer);
            palDestroyImage(dstImage);
            palDestroyImage(srcImage);
            return PAL_FALSE;
        }
    }

    palUnmapBuffer(readbackBuffer);
    palDestroyBuffer(readbackBuffer);
    palDestroyBuffer(uploadBuffer);
    palDestroyImage(dstImage);
    palDestroyImage(srcImage);
    return PAL_TRUE;
}

static PalBool testSecondaryCommandBufferAndDynamicStates(GraphicsTestEnv* env)
{
    PalCommandBuffer* secondary = nullptr;
    PalResult result = palAllocateCommandBuffer(
        env->device,
        env->cmdPool,
        PAL_COMMAND_BUFFER_TYPE_SECONDARY,
        &secondary);

    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to allocate secondary command buffer", result);
        return PAL_FALSE;
    }

    result = palCmdBegin(secondary, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to begin secondary command buffer", result);
        palFreeCommandBuffer(secondary);
        return PAL_FALSE;
    }

    PalViewport viewport = {0};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = 640.0f;
    viewport.height = 480.0f;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    palCmdSetViewport(secondary, 1, &viewport);

    PalRect2D scissor = {0};
    scissor.x = 0;
    scissor.y = 0;
    scissor.width = 640;
    scissor.height = 480;
    palCmdSetScissors(secondary, 1, &scissor);

    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);
    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE) {
        palCmdSetCullMode(secondary, PAL_CULL_MODE_BACK);
    }
    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE) {
        palCmdSetFrontFace(secondary, PAL_FRONT_FACE_COUNTER_CLOCKWISE);
    }
    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY) {
        palCmdSetPrimitiveTopology(secondary, PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    }
    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE) {
        palCmdSetDepthTestEnable(secondary, PAL_TRUE);
    }
    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE) {
        palCmdSetDepthWriteEnable(secondary, PAL_TRUE);
    }
    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP) {
        palCmdSetStencilOp(
            secondary,
            PAL_STENCIL_FACE_FLAG_BOTH,
            PAL_STENCIL_OP_KEEP,
            PAL_STENCIL_OP_REPLACE,
            PAL_STENCIL_OP_KEEP,
            PAL_COMPARE_OP_ALWAYS);
    }

    result = palCmdEnd(secondary);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to end secondary command buffer", result);
        palFreeCommandBuffer(secondary);
        return PAL_FALSE;
    }

    if (!beginOneTimeCommands(env)) {
        palFreeCommandBuffer(secondary);
        return PAL_FALSE;
    }

    palCmdExecuteCommandBuffer(env->cmdBuffer, secondary);

    if (!submitAndWaitCommands(env)) {
        palFreeCommandBuffer(secondary);
        return PAL_FALSE;
    }

    palFreeCommandBuffer(secondary);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    (void)env;

    PalResult result = palCmdBegin(nullptr, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr cmdBuffer in palCmdBegin");
        return PAL_FALSE;
    }

    result = palCmdEnd(nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr cmdBuffer in palCmdEnd");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running command recording test...");

    if (!testBuildWorkGroupInfo()) {
        return -1;
    }

    PalAdapterFeatures optionalFeatures = PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE |
                                          PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE |
                                          PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY |
                                          PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE |
                                          PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE |
                                          PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP;

    // Request only optional features that the first graphics-capable adapter supports
    PalResult result = palInitGraphics(nullptr, nullptr, 0, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to initialize graphics system", result);
        return -1;
    }

    uint32_t adapterCount = 0;
    result = palEnumerateAdapters(&adapterCount, nullptr);
    PalAdapterFeatures supportedOptional = 0;
    if (result == PAL_RESULT_SUCCESS && adapterCount > 0) {
        PalAdapter* firstAdapter = nullptr;
        uint32_t one = 1;
        if (palEnumerateAdapters(&one, &firstAdapter) == PAL_RESULT_SUCCESS && firstAdapter) {
            supportedOptional = palGetAdapterFeatures(firstAdapter) & optionalFeatures;
        }
    }
    palShutdownGraphics();

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = supportedOptional,
        .preferredQueueType = PAL_QUEUE_TYPE_GRAPHICS,
        .createCommandResources = PAL_TRUE,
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

    if (!testBufferCopyAndReadback(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testImageCopyAndBarriers(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testSecondaryCommandBufferAndDynamicStates(&env)) {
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