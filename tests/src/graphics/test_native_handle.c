#include "helper.h"

static PalBool testNativeHandleExtraction(PalAdapter* adapter)
{
    uint64_t caps = palGetNativeHandleCapabilities(adapter);
    if (caps == 0) {
        return PAL_TRUE;
    }

    PalDevice* device = nullptr;
    PalQueue* queue = nullptr;
    PalCommandPool* pool = nullptr;
    PalCommandBuffer* cmd = nullptr;
    PalBuffer* buffer = nullptr;
    PalImage* image = nullptr;
    PalMemory* memory = nullptr;
    PalImageView* imageView = nullptr;
    PalSampler* sampler = nullptr;
    PalPipelineLayout* pipelineLayout = nullptr;
    PalShader* computeShader = nullptr;
    PalPipeline* pipeline = nullptr;
    PalDescriptorSetLayout* setLayout = nullptr;
    PalDescriptorPool* descPool = nullptr;
    PalDescriptorSet* descSet = nullptr;
    PalFence* fence = nullptr;
    PalSemaphore* semaphore = nullptr;

    PalBool ret = PAL_FALSE;
    if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_ADAPTER, adapter, "Adapter")) {
        goto cleanup;
    }

    if (palCreateDevice(adapter, 0, &device) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create device for native handle test");
        goto cleanup;
    }

    if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_DEVICE, device, "Device")) {
        goto cleanup;
    }

    if (palCreateQueue(device, PAL_QUEUE_TYPE_GRAPHICS, &queue) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_QUEUE, queue, "Queue")) {
            goto cleanup;
        }
    }

    if (palCreateCommandPool(device, queue, &pool) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_COMMAND_POOL, pool, "CommandPool")) {
            goto cleanup;
        }
    }

    if (palAllocateCommandBuffer(device, pool, PAL_COMMAND_BUFFER_TYPE_PRIMARY, &cmd) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_COMMAND_BUFFER, cmd, "CommandBuffer")) {
            goto cleanup;
        }
    }

    PalBufferCreateInfo bufInfo = {0};
    bufInfo.size = 256;
    bufInfo.usages = PAL_BUFFER_USAGE_UNIFORM;
    bufInfo.memoryUsage = PAL_BUFFER_MEMORY_USAGE_MANUAL;

    if (palCreateBuffer(device, &bufInfo, &buffer) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_BUFFER, buffer, "Buffer")) {
            goto cleanup;
        }
    }

    PalMemoryRequirements memReq = {0};
    palGetBufferMemoryRequirements(buffer, &memReq);

    if (palAllocateMemory(device, PAL_MEMORY_TYPE_GPU_ONLY, memReq.memoryMask, memReq.size, &memory) ==
        PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_MEMORY, memory, "Memory")) {
            goto cleanup;
        }
    }

    PalImageCreateInfo imgInfo = {0};
    imgInfo.type = PAL_IMAGE_TYPE_2D;
    imgInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    imgInfo.width = 4;
    imgInfo.height = 4;
    imgInfo.depth = 1;
    imgInfo.mipLevelCount = 1;
    imgInfo.arrayLayerCount = 1;
    imgInfo.sampleCount = PAL_SAMPLE_COUNT_1;
    imgInfo.usages = PAL_IMAGE_USAGE_SAMPLED;
    imgInfo.memoryUsage = PAL_IMAGE_MEMORY_USAGE_AUTO_GPU_ONLY;

    if (palCreateImage(device, &imgInfo, &image) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_IMAGE, image, "Image")) {
            goto cleanup;
        }
    }

    PalImageViewCreateInfo viewInfo = {0};
    viewInfo.type = PAL_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = PAL_FORMAT_R8G8B8A8_UNORM;
    viewInfo.subresourceRange.aspect = PAL_IMAGE_ASPECT_COLOR;
    viewInfo.subresourceRange.startMipLevel = 0;
    viewInfo.subresourceRange.mipLevelCount = 1;
    viewInfo.subresourceRange.startArrayLayer = 0;
    viewInfo.subresourceRange.layerArrayCount = 1;

    if (palCreateImageView(device, image, &viewInfo, &imageView) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_IMAGE_VIEW, imageView, "ImageView")) {
            goto cleanup;
        }
    }

    PalSamplerCreateInfo samplerInfo = {0};
    samplerInfo.maxLod = 1.0f;
    if (palCreateSampler(device, &samplerInfo, &sampler) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_SAMPLER, sampler, "Sampler")) {
            goto cleanup;
        }
    }

    PalPipelineLayoutCreateInfo layoutInfo = {0};
    if (palCreatePipelineLayout(device, &layoutInfo, &pipelineLayout) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_PIPELINE_LAYOUT, pipelineLayout, "PipelineLayout")) {
            goto cleanup;
        }
    }

    PalAdapterInfo adapterInfo = {0};
    palGetAdapterInfo(adapter, &adapterInfo);

    const char* path = "shaders/spirv/compute.spv";
    if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_DXIL) {
        path = "shaders/dxil/compute.dxil";
    }

    if (createTestShaderFromFile(device, path, "main", PAL_SHADER_STAGE_COMPUTE, &computeShader)) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_SHADER, pipelineLayout, "Shader")) {
            goto cleanup;
        }
    }

    PalComputePipelineCreateInfo pipeInfo = {0};
    pipeInfo.pipelineLayout = pipelineLayout;
    pipeInfo.computeShader = computeShader;

    if (palCreateComputePipeline(device, &pipeInfo, &pipeline) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_PIPELINE, pipeline, "Pipeline")) {
            goto cleanup;
        }
    }

    PalDescriptorSetLayoutCreateInfo setLayoutInfo = {0};
    if (palCreateDescriptorSetLayout(device, &setLayoutInfo, &setLayout) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET_LAYOUT, setLayout, "DescriptorSetLayout")) {
            goto cleanup;
        }
    }

    PalDescriptorPoolBindingSize bindingSize = {0};
    bindingSize.descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindingSize.bindingCount = 1;

    PalDescriptorPoolCreateInfo descPoolInfo = {0};
    descPoolInfo.maxDescriptorSets = 1;
    descPoolInfo.bindingSizeCount = 1;
    descPoolInfo.bindingSizes = &bindingSize;

    if (palCreateDescriptorPool(device, &descPoolInfo, &descPool) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_POOL, descPool, "DescriptorPool")) {
            goto cleanup;
        }
    }

    if (palAllocateDescriptorSet(device, descPool, setLayout, &descSet) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET, descSet, "DescriptorSet")) {
            goto cleanup;
        }
    }

    if (palCreateFence(device, PAL_FALSE, &fence) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_FENCE, fence, "Fence")) {
            goto cleanup;
        }
    }

    if (palCreateSemaphore(device, PAL_FALSE, &semaphore) == PAL_RESULT_SUCCESS) {
        if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_SEMAPHORE, semaphore, "Semaphore")) {
            goto cleanup;
        }
    }

    ret = PAL_TRUE;

cleanup:
    if (semaphore) {
        palDestroySemaphore(semaphore);
    }

    if (fence) {
        palDestroyFence(fence);
    }

    if (descPool) {
        palDestroyDescriptorPool(descPool);
    }

    if (setLayout) {
        palDestroyDescriptorSetLayout(setLayout);
    }

    if (pipeline) {
        palDestroyPipeline(pipeline);
    }

    if (pipelineLayout) {
        palDestroyPipelineLayout(pipelineLayout);
    }

    if (computeShader) {
        palDestroyShader(computeShader);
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

    if (buffer) {
        palDestroyBuffer(buffer);
    }

    if (memory) {
        palFreeMemory(memory);
    }

    if (cmd) {
        palFreeCommandBuffer(cmd);
    }

    if (pool) {
        palDestroyCommandPool(pool);
    }

    if (queue) {
        palDestroyQueue(queue);
    }

    if (device) {
        palDestroyDevice(device);
    }

    return ret;
}

int main(void)
{
    palLog(nullptr, "Running native handle test...");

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

    if (!testNativeHandleExtraction(env.adapter)) {
        destroyGraphicsTestEnv(&env);
        return -1;
    }
}