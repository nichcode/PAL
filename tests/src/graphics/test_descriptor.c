#include "helper.h"

static PalBool testDescriptorSetLayoutLifecycle(GraphicsTestEnv* env)
{
    PalDescriptorSetLayoutBinding bindings[5] = {
        {.descriptorCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER},
        {.descriptorCount = 2, .descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER},
        {.descriptorCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE},
        {.descriptorCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE},
        {.descriptorCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLER},
    };

    PalDescriptorSetLayoutCreateInfo createInfo = {0};
    createInfo.bindings = bindings;
    createInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_NONE;
    createInfo.bindingCount = sizeof(bindings) / sizeof(bindings[0]);

    PalDescriptorSetLayout* layout = nullptr;
    PalResult result = palCreateDescriptorSetLayout(env->device, &createInfo, &layout);
    if (result != PAL_RESULT_SUCCESS || !layout) {
        logResultError("Failed to create descriptor set layout", result);
        return PAL_FALSE;
    }

    palDestroyDescriptorSetLayout(layout);
    return PAL_TRUE;
}

static PalBool testDescriptorPoolAndSetLifecycle(GraphicsTestEnv* env)
{
    PalDescriptorSetLayoutBinding binding = {0};
    binding.descriptorCount = 1;
    binding.descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

    PalDescriptorSetLayoutCreateInfo layoutInfo = {0};
    layoutInfo.bindings = &binding;
    layoutInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_NONE;
    layoutInfo.bindingCount = 1;

    PalDescriptorSetLayout* layout = nullptr;
    PalResult result = palCreateDescriptorSetLayout(env->device, &layoutInfo, &layout);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create descriptor set layout", result);
        return PAL_FALSE;
    }

    PalDescriptorPoolBindingSize poolSize = {0};
    poolSize.bindingCount = 4;
    poolSize.descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

    PalDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.bindingSizes = &poolSize;
    poolInfo.bindingSizeCount = 1;
    poolInfo.maxDescriptorSets = 2;
    poolInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_NONE;
    poolInfo.reserved = 0;

    PalDescriptorPool* pool = nullptr;
    result = palCreateDescriptorPool(env->device, &poolInfo, &pool);
    if (result != PAL_RESULT_SUCCESS || !pool) {
        logResultError("Failed to create descriptor pool", result);
        palDestroyDescriptorSetLayout(layout);
        return PAL_FALSE;
    }

    PalDescriptorSet* set1 = nullptr;
    result = palAllocateDescriptorSet(env->device, pool, layout, &set1);
    if (result != PAL_RESULT_SUCCESS || !set1) {
        logResultError("Failed to allocate first descriptor set", result);
        palDestroyDescriptorPool(pool);
        palDestroyDescriptorSetLayout(layout);
        return PAL_FALSE;
    }

    PalDescriptorSet* set2 = nullptr;
    result = palAllocateDescriptorSet(env->device, pool, layout, &set2);
    if (result != PAL_RESULT_SUCCESS || !set2) {
        logResultError("Failed to allocate second descriptor set", result);
        palDestroyDescriptorPool(pool);
        palDestroyDescriptorSetLayout(layout);
        return PAL_FALSE;
    }

    result = palResetDescriptorPool(pool);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to reset descriptor pool", result);
        palDestroyDescriptorPool(pool);
        palDestroyDescriptorSetLayout(layout);
        return PAL_FALSE;
    }

    PalDescriptorSet* setAfterReset = nullptr;
    result = palAllocateDescriptorSet(env->device, pool, layout, &setAfterReset);
    if (result != PAL_RESULT_SUCCESS || !setAfterReset) {
        logResultError("Failed to allocate descriptor set after pool reset", result);
        palDestroyDescriptorPool(pool);
        palDestroyDescriptorSetLayout(layout);
        return PAL_FALSE;
    }

    palDestroyDescriptorPool(pool);
    palDestroyDescriptorSetLayout(layout);
    return PAL_TRUE;
}

static PalBool testUpdateDescriptorSets(GraphicsTestEnv* env)
{
    PalBool passed = PAL_FALSE;
    PalBuffer* uniformBuffer = nullptr;
    PalBuffer* storageBuffer = nullptr;
    PalImage* image = nullptr;
    PalImageView* imageView = nullptr;
    PalSampler* sampler = nullptr;
    PalDescriptorSetLayout* layout = nullptr;
    PalDescriptorPool* pool = nullptr;

    PalBufferCreateInfo uboCreateInfo = {0};
    uboCreateInfo.size = 256;
    uboCreateInfo.usages = PAL_BUFFER_USAGE_UNIFORM;
    uboCreateInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD;

    PalResult result = palCreateBuffer(env->device, &uboCreateInfo, &uniformBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create uniform buffer", result);
        goto cleanup;
    }

    PalBufferCreateInfo ssboCreateInfo = {0};
    ssboCreateInfo.size = 512;
    ssboCreateInfo.usages = PAL_BUFFER_USAGE_STORAGE;
    ssboCreateInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY;

    result = palCreateBuffer(env->device, &ssboCreateInfo, &storageBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create storage buffer", result);
        goto cleanup;
    }

    PalImageCreateInfo imageCreateInfo = {0};
    imageCreateInfo.usages = PAL_IMAGE_USAGE_SAMPLED | PAL_IMAGE_USAGE_STORAGE;
    imageCreateInfo.width = 16;
    imageCreateInfo.height = 16;
    imageCreateInfo.depth = 1;
    imageCreateInfo.arrayLayerCount = 1;
    imageCreateInfo.mipLevelCount = 1;
    imageCreateInfo.sampleCount = PAL_SAMPLE_COUNT_1;
    imageCreateInfo.type = PAL_IMAGE_TYPE_2D;
    imageCreateInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    imageCreateInfo.memoryUsage = PAL_IMAGE_MEMORY_USAGE_AUTO_GPU_ONLY;

    result = palCreateImage(env->device, &imageCreateInfo, &image);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create image for descriptor test", result);
        goto cleanup;
    }

    PalImageViewCreateInfo viewCreateInfo = {0};
    viewCreateInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    viewCreateInfo.type = PAL_IMAGE_VIEW_TYPE_2D;
    viewCreateInfo.subresourceRange.aspect = PAL_IMAGE_ASPECT_COLOR;
    viewCreateInfo.subresourceRange.startMipLevel = 0;
    viewCreateInfo.subresourceRange.mipLevelCount = 1;
    viewCreateInfo.subresourceRange.startArrayLayer = 0;
    viewCreateInfo.subresourceRange.layerArrayCount = 1;

    result = palCreateImageView(env->device, image, &viewCreateInfo, &imageView);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create image view for descriptor test", result);
        goto cleanup;
    }

    PalSamplerCreateInfo samplerCreateInfo = {0};
    samplerCreateInfo.minFilterMode = PAL_FILTER_MODE_NEAREST;
    samplerCreateInfo.magFilterMode = PAL_FILTER_MODE_NEAREST;
    samplerCreateInfo.mipmapMode = PAL_SAMPLER_MIPMAP_MODE_NEAREST;
    samplerCreateInfo.addressModeU = PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerCreateInfo.addressModeV = PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerCreateInfo.addressModeW = PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerCreateInfo.compareOp = PAL_COMPARE_OP_ALWAYS;
    samplerCreateInfo.borderColor = PAL_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;

    result = palCreateSampler(env->device, &samplerCreateInfo, &sampler);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create sampler for descriptor test", result);
        goto cleanup;
    }

    PalDescriptorSetLayoutBinding bindings[5] = {
        {.descriptorCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER},
        {.descriptorCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER},
        {.descriptorCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE},
        {.descriptorCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE},
        {.descriptorCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLER},
    };

    PalDescriptorSetLayoutCreateInfo layoutInfo = {0};
    layoutInfo.bindings = bindings;
    layoutInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_NONE;
    layoutInfo.bindingCount = sizeof(bindings) / sizeof(bindings[0]);

    result = palCreateDescriptorSetLayout(env->device, &layoutInfo, &layout);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create layout for descriptor update test", result);
        goto cleanup;
    }

    PalDescriptorPoolBindingSize poolSizes[5] = {
        {.bindingCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER},
        {.bindingCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER},
        {.bindingCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE},
        {.bindingCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE},
        {.bindingCount = 1, .descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLER},
    };

    PalDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.bindingSizes = poolSizes;
    poolInfo.bindingSizeCount = sizeof(poolSizes) / sizeof(poolSizes[0]);
    poolInfo.maxDescriptorSets = 1;
    poolInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_NONE;
    poolInfo.reserved = 0;

    result = palCreateDescriptorPool(env->device, &poolInfo, &pool);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create pool for descriptor update test", result);
        goto cleanup;
    }

    PalDescriptorSet* set = nullptr;
    result = palAllocateDescriptorSet(env->device, pool, layout, &set);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to allocate set for descriptor update test", result);
        goto cleanup;
    }

    PalDescriptorBufferInfo uboInfo = {0};
    uboInfo.buffer = uniformBuffer;
    uboInfo.offset = 0;
    uboInfo.size = 256;
    uboInfo.stride = 0;

    PalDescriptorBufferInfo ssboInfo = {0};
    ssboInfo.buffer = storageBuffer;
    ssboInfo.offset = 0;
    ssboInfo.size = 512;
    ssboInfo.stride = 16;

    PalDescriptorImageViewInfo imageViewInfo = {0};
    imageViewInfo.imageView = imageView;

    PalDescriptorSamplerInfo samplerInfo = {0};
    samplerInfo.sampler = sampler;

    PalDescriptorSetWriteInfo writes[5] = {0};

    writes[0].descriptorSet = set;
    writes[0].bufferInfos = &uboInfo;
    writes[0].descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    writes[0].layoutBindingIndex = 0;
    writes[0].arrayElement = 0;
    writes[0].descriptorCount = 1;

    writes[1].descriptorSet = set;
    writes[1].bufferInfos = &ssboInfo;
    writes[1].descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    writes[1].layoutBindingIndex = 1;
    writes[1].arrayElement = 0;
    writes[1].descriptorCount = 1;

    writes[2].descriptorSet = set;
    writes[2].imageViewInfos = &imageViewInfo;
    writes[2].descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    writes[2].layoutBindingIndex = 2;
    writes[2].arrayElement = 0;
    writes[2].descriptorCount = 1;

    writes[3].descriptorSet = set;
    writes[3].imageViewInfos = &imageViewInfo;
    writes[3].descriptorType = PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    writes[3].layoutBindingIndex = 3;
    writes[3].arrayElement = 0;
    writes[3].descriptorCount = 1;

    writes[4].descriptorSet = set;
    writes[4].samplerInfos = &samplerInfo;
    writes[4].descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLER;
    writes[4].layoutBindingIndex = 4;
    writes[4].arrayElement = 0;
    writes[4].descriptorCount = 1;

    result = palUpdateDescriptorSet(env->device, sizeof(writes) / sizeof(writes[0]), writes);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to update descriptor set", result);
        goto cleanup;
    }

    passed = PAL_TRUE;

cleanup:
    if (pool) {
        palDestroyDescriptorPool(pool);
    }

    if (layout) {
        palDestroyDescriptorSetLayout(layout);
    }

    if (sampler) {
        palDestroySampler(sampler);
    }

    if (imageView) {
        palDestroyImageView(imageView);
    }

    if (image) {
        palDestroyImage(image);
    }

    if (storageBuffer) {
        palDestroyBuffer(storageBuffer);
    }

    if (uniformBuffer) {
        palDestroyBuffer(uniformBuffer);
    }

    return passed;
}

static PalBool testDescriptorIndexing(GraphicsTestEnv* env)
{
    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);
    if (!(features & PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING)) {
        return PAL_TRUE;
    }

    PalDescriptorIndexingCapabilities caps = {0};
    palQueryDescriptorIndexingCapabilities(env->device, &caps);

    if (!(caps.flags & PAL_DESCRIPTOR_INDEXING_FLAG_PARTIALLY_BOUND)) {
        return PAL_TRUE;
    }

    PalDescriptorSetLayoutBinding binding = {0};
    binding.descriptorCount = 4;
    binding.descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE;

    PalDescriptorSetLayoutCreateInfo indexedLayoutInfo = {0};
    indexedLayoutInfo.bindings = &binding;
    indexedLayoutInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_PARTIALLY_BOUND;
    indexedLayoutInfo.bindingCount = 1;

    PalDescriptorSetLayout* indexedLayout = nullptr;
    PalResult result = palCreateDescriptorSetLayout(env->device, &indexedLayoutInfo, &indexedLayout);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create indexed descriptor set layout", result);
        return PAL_FALSE;
    }

    PalDescriptorSetLayoutCreateInfo regularLayoutInfo = {0};
    regularLayoutInfo.bindings = &binding;
    regularLayoutInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_NONE;
    regularLayoutInfo.bindingCount = 1;

    PalDescriptorSetLayout* regularLayout = nullptr;
    result = palCreateDescriptorSetLayout(env->device, &regularLayoutInfo, &regularLayout);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create regular descriptor set layout", result);
        palDestroyDescriptorSetLayout(indexedLayout);
        return PAL_FALSE;
    }

    PalDescriptorPoolBindingSize poolSize = {0};
    poolSize.bindingCount = 4;
    poolSize.descriptorType = PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE;

    PalDescriptorPoolCreateInfo indexedPoolInfo = {0};
    indexedPoolInfo.bindingSizes = &poolSize;
    indexedPoolInfo.bindingSizeCount = 1;
    indexedPoolInfo.maxDescriptorSets = 1;
    indexedPoolInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_PARTIALLY_BOUND;
    indexedPoolInfo.reserved = 0;

    PalDescriptorPool* indexedPool = nullptr;
    result = palCreateDescriptorPool(env->device, &indexedPoolInfo, &indexedPool);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create indexed descriptor pool", result);
        palDestroyDescriptorSetLayout(regularLayout);
        palDestroyDescriptorSetLayout(indexedLayout);
        return PAL_FALSE;
    }

    // Mixing indexing-enabled pool with non-indexing layout must fail with PAL_RESULT_CODE_INVALID_OPERATION
    PalDescriptorSet* mismatchedSet = nullptr;
    result = palAllocateDescriptorSet(env->device, indexedPool, regularLayout, &mismatchedSet);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_OPERATION when mixing indexing pool with regular layout");
        palDestroyDescriptorPool(indexedPool);
        palDestroyDescriptorSetLayout(regularLayout);
        palDestroyDescriptorSetLayout(indexedLayout);
        return PAL_FALSE;
    }

    PalDescriptorSet* indexedSet = nullptr;
    result = palAllocateDescriptorSet(env->device, indexedPool, indexedLayout, &indexedSet);
    if (result != PAL_RESULT_SUCCESS || !indexedSet) {
        logResultError("Failed to allocate indexed descriptor set", result);
        palDestroyDescriptorPool(indexedPool);
        palDestroyDescriptorSetLayout(regularLayout);
        palDestroyDescriptorSetLayout(indexedLayout);
        return PAL_FALSE;
    }

    palDestroyDescriptorPool(indexedPool);
    palDestroyDescriptorSetLayout(regularLayout);
    palDestroyDescriptorSetLayout(indexedLayout);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalDescriptorSetLayoutBinding binding = {0};
    binding.descriptorCount = 1;
    binding.descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

    PalDescriptorSetLayoutCreateInfo layoutInfo = {0};
    layoutInfo.bindings = &binding;
    layoutInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_NONE;
    layoutInfo.bindingCount = 1;

    PalDescriptorSetLayout* layout = nullptr;
    PalResult result = palCreateDescriptorSetLayout(nullptr, &layoutInfo, &layout);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateDescriptorSetLayout");
        return PAL_FALSE;
    }

    result = palCreateDescriptorSetLayout(env->device, nullptr, &layout);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateDescriptorSetLayout");
        return PAL_FALSE;
    }

    result = palCreateDescriptorSetLayout(env->device, &layoutInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr layout output");
        return PAL_FALSE;
    }

    PalDescriptorPoolBindingSize poolSize = {0};
    poolSize.bindingCount = 1;
    poolSize.descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

    PalDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.bindingSizes = &poolSize;
    poolInfo.bindingSizeCount = 1;
    poolInfo.maxDescriptorSets = 1;
    poolInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_NONE;
    poolInfo.reserved = 1;

    PalDescriptorPool* pool = nullptr;
    result = palCreateDescriptorPool(env->device, &poolInfo, &pool);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for non-zero reserved in palCreateDescriptorPool");
        return PAL_FALSE;
    }

    result = palResetDescriptorPool(nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr pool in palResetDescriptorPool");
        return PAL_FALSE;
    }

    result = palUpdateDescriptorSet(nullptr, 0, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palUpdateDescriptorSet");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running descriptor test...");

    PalAdapterFeatures optionalFeatures = PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING;
    GraphicsTestEnv env;
    if (!createGraphicsTestEnv(optionalFeatures, PAL_QUEUE_TYPE_GRAPHICS, PAL_FALSE, &env)) {
        return -1;
    }

    if (!env.supported) {
        if (!createGraphicsTestEnv(0, PAL_QUEUE_TYPE_GRAPHICS, PAL_FALSE, &env)) {
            return -1;
        }
        if (!env.supported) {
            return 0;
        }
    }

    int ret = 0;

    if (!testDescriptorSetLayoutLifecycle(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testDescriptorPoolAndSetLifecycle(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testUpdateDescriptorSets(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testDescriptorIndexing(&env)) {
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