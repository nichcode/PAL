#include "helper.h"

static PalBool testCreateAndQueryAutoImage(GraphicsTestEnv* env)
{
    PalImageCreateInfo createInfo = {0};
    createInfo.usages = PAL_IMAGE_USAGE_SAMPLED | PAL_IMAGE_USAGE_TRANSFER_DST;
    createInfo.width = 64;
    createInfo.height = 32;
    createInfo.depth = 1;
    createInfo.arrayLayerCount = 1;
    createInfo.mipLevelCount = 2;
    createInfo.sampleCount = PAL_SAMPLE_COUNT_1;
    createInfo.type = PAL_IMAGE_TYPE_2D;
    createInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    createInfo.memoryUsage = PAL_IMAGE_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalImage* image = nullptr;
    PalResult result = palCreateImage(env->device, &createInfo, &image);
    if (result != PAL_RESULT_SUCCESS || !image) {
        logResultError("Failed to create auto-managed 2D image", result);
        return PAL_FALSE;
    }

    PalImageInfo info = {0};
    palGetImageInfo(image, &info);

    if (info.usages != createInfo.usages || info.width != createInfo.width || info.height != createInfo.height ||
        info.depth != createInfo.depth || info.arrayLayerCount != createInfo.arrayLayerCount ||
        info.mipLevelCount != createInfo.mipLevelCount || info.sampleCount != createInfo.sampleCount ||
        info.type != createInfo.type || info.format != createInfo.format || info.belongsToSwapchain != PAL_FALSE) {
        palLog(nullptr, "palGetImageInfo returned mismatched image properties");
        palDestroyImage(image);
        return PAL_FALSE;
    }

    palDestroyImage(image);
    return PAL_TRUE;
}

static PalBool testManualImageMemoryBinding(GraphicsTestEnv* env)
{
    PalImageCreateInfo createInfo = {0};
    createInfo.usages = PAL_IMAGE_USAGE_SAMPLED | PAL_IMAGE_USAGE_TRANSFER_DST;
    createInfo.width = 32;
    createInfo.height = 32;
    createInfo.depth = 1;
    createInfo.arrayLayerCount = 1;
    createInfo.mipLevelCount = 1;
    createInfo.sampleCount = PAL_SAMPLE_COUNT_1;
    createInfo.type = PAL_IMAGE_TYPE_2D;
    createInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    createInfo.memoryUsage = PAL_IMAGE_MEMORY_USAGE_MANUAL;

    PalImage* image = nullptr;
    PalResult result = palCreateImage(env->device, &createInfo, &image);
    if (result != PAL_RESULT_SUCCESS || !image) {
        logResultError("Failed to create manual image", result);
        return PAL_FALSE;
    }

    PalMemoryRequirements reqs = {0};
    palGetImageMemoryRequirements(image, &reqs);

    if (reqs.size == 0 || reqs.alignment == 0) {
        palLog(nullptr, "Image memory requirements reported zero size or alignment");
        palDestroyImage(image);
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
        palLog(nullptr, "Image reported no supported memory types");
        palDestroyImage(image);
        return PAL_FALSE;
    }

    PalMemory* memory = nullptr;
    result = palAllocateMemory(env->device, selectedType, reqs.memoryMask, reqs.size, &memory);
    if (result != PAL_RESULT_SUCCESS || !memory) {
        logResultError("Failed to allocate memory for manual image", result);
        palDestroyImage(image);
        return PAL_FALSE;
    }

    result = palBindImageMemory(image, memory, 0);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to bind memory to image", result);
        palDestroyImage(image);
        palFreeMemory(memory);
        return PAL_FALSE;
    }

    palDestroyImage(image);
    palFreeMemory(memory);
    return PAL_TRUE;
}

static PalBool testImageStagingRequirementsAndWrite(GraphicsTestEnv* env)
{
    const uint32_t width = 4;
    const uint32_t height = 4;

    PalBufferImageCopyInfo copyInfo = {0};
    copyInfo.bufferOffset = 0;
    copyInfo.imageAspect = PAL_IMAGE_ASPECT_COLOR;
    copyInfo.bufferRowLength = width;
    copyInfo.bufferImageHeight = height;
    copyInfo.ImageMipLevel = 0;
    copyInfo.ImageStartArrayLayer = 0;
    copyInfo.ImageArrayLayerCount = 1;
    copyInfo.imageOffsetX = 0;
    copyInfo.imageOffsetY = 0;
    copyInfo.imageOffsetZ = 0;
    copyInfo.imageWidth = width;
    copyInfo.imageHeight = height;
    copyInfo.imageDepth = 1;

    PalImageStagingRequirements stagingReqs = {0};
    palComputeImageStagingRequirements(env->device, PAL_FORMAT_R8G8B8A8_UNORM, &copyInfo, &stagingReqs);

    const uint64_t expectedMinBytes = (uint64_t)width * (uint64_t)height * 4ULL;
    if (stagingReqs.bufferSize < expectedMinBytes) {
        palLog(nullptr, "palComputeImageStagingRequirements returned bufferSize smaller than image byte size");
        return PAL_FALSE;
    }

    copyInfo.bufferRowLength = stagingReqs.bufferRowLength;
    copyInfo.bufferImageHeight = stagingReqs.bufferImageHeight;

    PalBuffer* stagingBuffer = nullptr;
    if (!createTestBuffer(
            env->device,
            stagingReqs.bufferSize,
            PAL_BUFFER_USAGE_TRANSFER_SRC,
            PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD,
            nullptr,
            &stagingBuffer,
            nullptr)) {
        return PAL_FALSE;
    }

    void* mapped = nullptr;
    PalResult result = palMapBuffer(stagingBuffer, 0, stagingReqs.bufferSize, &mapped);
    if (result != PAL_RESULT_SUCCESS || !mapped) {
        logResultError("Failed to map staging buffer", result);
        palDestroyBuffer(stagingBuffer);
        return PAL_FALSE;
    }

    uint8_t srcPixels[4 * 4 * 4] = {0};
    for (uint32_t i = 0; i < (uint32_t)sizeof(srcPixels); i++) {
        srcPixels[i] = (uint8_t)(i + 1);
    }

    palWriteImageStaging(env->device, PAL_FORMAT_R8G8B8A8_UNORM, &copyInfo, srcPixels, mapped);

    palUnmapBuffer(stagingBuffer);
    palDestroyBuffer(stagingBuffer);
    return PAL_TRUE;
}

static PalBool testCreateAndDestroyImageViews(GraphicsTestEnv* env)
{
    // 2D and 2D array image views
    PalImageCreateInfo image2DInfo = {0};
    image2DInfo.usages = PAL_IMAGE_USAGE_SAMPLED;
    image2DInfo.width = 32;
    image2DInfo.height = 32;
    image2DInfo.depth = 1;
    image2DInfo.arrayLayerCount = 6;
    image2DInfo.mipLevelCount = 2;
    image2DInfo.sampleCount = PAL_SAMPLE_COUNT_1;
    image2DInfo.type = PAL_IMAGE_TYPE_2D;
    image2DInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    image2DInfo.memoryUsage = PAL_IMAGE_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalImage* image2D = nullptr;
    PalResult result = palCreateImage(env->device, &image2DInfo, &image2D);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create 2D image for view tests", result);
        return PAL_FALSE;
    }

    PalImageViewCreateInfo view2DInfo = {0};
    view2DInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    view2DInfo.type = PAL_IMAGE_VIEW_TYPE_2D;
    view2DInfo.subresourceRange.aspect = PAL_IMAGE_ASPECT_COLOR;
    view2DInfo.subresourceRange.startMipLevel = 0;
    view2DInfo.subresourceRange.mipLevelCount = 1;
    view2DInfo.subresourceRange.startArrayLayer = 0;
    view2DInfo.subresourceRange.layerArrayCount = 1;

    PalImageView* view2D = nullptr;
    result = palCreateImageView(env->device, image2D, &view2DInfo, &view2D);
    if (result != PAL_RESULT_SUCCESS || !view2D) {
        logResultError("Failed to create 2D image view", result);
        palDestroyImage(image2D);
        return PAL_FALSE;
    }
    palDestroyImageView(view2D);

    PalImageViewCreateInfo view2DArrayInfo = view2DInfo;
    view2DArrayInfo.type = PAL_IMAGE_VIEW_TYPE_2D_ARRAY;
    view2DArrayInfo.subresourceRange.mipLevelCount = 2;
    view2DArrayInfo.subresourceRange.layerArrayCount = 6;

    PalImageView* view2DArray = nullptr;
    result = palCreateImageView(env->device, image2D, &view2DArrayInfo, &view2DArray);
    if (result != PAL_RESULT_SUCCESS || !view2DArray) {
        logResultError("Failed to create 2D array image view", result);
        palDestroyImage(image2D);
        return PAL_FALSE;
    }
    palDestroyImageView(view2DArray);

    // cube view (6 array layers)
    PalImageViewCreateInfo viewCubeInfo = view2DInfo;
    viewCubeInfo.type = PAL_IMAGE_VIEW_TYPE_CUBE;
    viewCubeInfo.subresourceRange.layerArrayCount = 6;

    PalImageView* viewCube = nullptr;
    result = palCreateImageView(env->device, image2D, &viewCubeInfo, &viewCube);
    if (result != PAL_RESULT_SUCCESS || !viewCube) {
        logResultError("Failed to create cube image view", result);
        palDestroyImage(image2D);
        return PAL_FALSE;
    }
    palDestroyImageView(viewCube);

    palDestroyImage(image2D);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalImageCreateInfo imageInfo = {0};
    imageInfo.usages = PAL_IMAGE_USAGE_SAMPLED;
    imageInfo.width = 16;
    imageInfo.height = 16;
    imageInfo.depth = 1;
    imageInfo.arrayLayerCount = 1;
    imageInfo.mipLevelCount = 1;
    imageInfo.sampleCount = PAL_SAMPLE_COUNT_1;
    imageInfo.type = PAL_IMAGE_TYPE_2D;
    imageInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    imageInfo.memoryUsage = PAL_IMAGE_MEMORY_USAGE_AUTO_GPU_ONLY;

    PalImage* image = nullptr;

    PalResult result = palCreateImage(nullptr, &imageInfo, &image);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateImage");
        return PAL_FALSE;
    }

    result = palCreateImage(env->device, nullptr, &image);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateImage");
        return PAL_FALSE;
    }

    result = palCreateImage(env->device, &imageInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr image output");
        return PAL_FALSE;
    }

    // create a valid image to test invalid palCreateImageView arguments
    result = palCreateImage(env->device, &imageInfo, &image);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create image for invalid view argument test", result);
        return PAL_FALSE;
    }

    PalImageViewCreateInfo viewInfo = {0};
    viewInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    viewInfo.type = PAL_IMAGE_VIEW_TYPE_2D;
    viewInfo.subresourceRange.aspect = PAL_IMAGE_ASPECT_COLOR;
    viewInfo.subresourceRange.startMipLevel = 0;
    viewInfo.subresourceRange.mipLevelCount = 1;
    viewInfo.subresourceRange.startArrayLayer = 0;
    viewInfo.subresourceRange.layerArrayCount = 1;

    PalImageView* view = nullptr;

    result = palCreateImageView(nullptr, image, &viewInfo, &view);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateImageView");
        palDestroyImage(image);
        return PAL_FALSE;
    }

    result = palCreateImageView(env->device, nullptr, &viewInfo, &view);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr image in palCreateImageView");
        palDestroyImage(image);
        return PAL_FALSE;
    }

    result = palCreateImageView(env->device, image, nullptr, &view);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateImageView");
        palDestroyImage(image);
        return PAL_FALSE;
    }

    result = palCreateImageView(env->device, image, &viewInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr imageView output");
        palDestroyImage(image);
        return PAL_FALSE;
    }

    palDestroyImage(image);
    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running image test...");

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

    if (!testCreateAndQueryAutoImage(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testManualImageMemoryBinding(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testImageStagingRequirementsAndWrite(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testCreateAndDestroyImageViews(&env)) {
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