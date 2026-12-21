#include "helper.h"
#include "pal2/graphics/vtable1.h"
#include "pal2/graphics/vtable2.h"

typedef struct CustomAdapter {
    void* reserved;
    PalAdapterInfo info;
} CustomAdapter;

static CustomAdapter s_Vtable1Adapter = {0};
static CustomAdapter s_Vtable2Adapter = {0};

static void initCustomBackend(void)
{
    PalAdapterInfo* info = nullptr;

    // vtable1 adapter
    info = &s_Vtable1Adapter.info;
    info->apiType = PAL_ADAPTER_API_TYPE_VULKAN;
    strcpy(info->backendName, "Custom");
    info->deviceId = 1666;
    info->driverVersion = 1;
    strcpy(info->name, "GXR 7060");
    info->shaderFormats = PAL_SHADER_FORMAT_SPIRV | PAL_SHADER_FORMAT_GLSL;
    info->sharedMemory = (uint64_t)(1024 * 1024 * 1024) * (uint64_t)2;
    info->type = PAL_ADAPTER_TYPE_DISCRETE;
    info->vendorId = 20037;
    info->vram = (uint64_t)(1024 * 1024 * 1024) * (uint64_t)8;
    info->vtableVersion = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_1;

    // vtable2 adapter
    info = &s_Vtable2Adapter.info;
    info->apiType = PAL_ADAPTER_API_TYPE_VULKAN;
    strcpy(info->backendName, "Custom");
    info->deviceId = 1999;
    info->driverVersion = 2;
    strcpy(info->name, "GXR 8060");
    info->shaderFormats = PAL_SHADER_FORMAT_SPIRV;
    info->sharedMemory = (uint64_t)(1024 * 1024 * 1024) * (uint64_t)4;
    info->type = PAL_ADAPTER_TYPE_DISCRETE;
    info->vendorId = 20037;
    info->vram = (uint64_t)(1024 * 1024 * 1024) * (uint64_t)16;
    info->vtableVersion = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2;
}

static PalResult PAL_CALL customEnumerateAdapters(
    uint32_t* count,
    PalAdapter** adapters)
{
    if (adapters) {
        if (*count >= 1) {
            adapters[0] = (PalAdapter*)&s_Vtable1Adapter;
        }

        if (*count >= 2) {
            adapters[1] = (PalAdapter*)&s_Vtable2Adapter;
        }

        if (*count > 2) {
            *count = 2;
        }
    } else {
        *count = 2;
    }

    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customGetAdapterInfo(
    PalAdapter* adapter,
    PalAdapterInfo* info)
{
    CustomAdapter* cAdapter = (CustomAdapter*)adapter;
    *info = cAdapter->info;
}

static void PAL_CALL customGetAdapterCapabilities(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps)
{
    (void)adapter;
    (void)caps;
}

static PalAdapterFeatures PAL_CALL customGetAdapterFeatures(PalAdapter* adapter)
{
    (void)adapter;
    return PAL_ADAPTER_FEATURE_FENCE_RESET | PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY;
}

static uint32_t PAL_CALL customGetHighestSupportedShaderTarget(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat)
{
    (void)adapter;
    (void)shaderFormat;
    return PAL_MAKE_SHADER_TARGET(1, 0);
}

static PalResult PAL_CALL customCreateDevice(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** device)
{
    (void)adapter;
    (void)features;
    (void)device;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyDevice(PalDevice* device)
{
    (void)device;
}

static uint32_t PAL_CALL customGetDeviceLostReason(PalDevice* device)
{
    (void)device;
    return 1;
}

static PalResult PAL_CALL customAllocateMemory(
    PalDevice* device,
    PalMemoryType type,
    uint64_t memoryMask,
    uint64_t size,
    PalMemory** memory)
{
    (void)device;
    (void)type;
    (void)memoryMask;
    (void)size;
    (void)memory;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customFreeMemory(PalMemory* memory)
{
    (void)memory;
}

static void PAL_CALL customQuerySamplerAnisotropyCapabilities(
    PalDevice* device,
    PalSamplerAnisotropyCapabilities* caps)
{
    (void)device;
    (void)caps;
}

static PalResult PAL_CALL customCreateQueue(
    PalDevice* device,
    PalQueueType type,
    PalQueue** queue)
{
    (void)device;
    (void)type;
    (void)queue;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyQueue(PalQueue* queue)
{
    (void)queue;
}

static PalBool PAL_CALL customCanQueuePresent(
    PalQueue* queue,
    PalSurface* surface)
{
    (void)queue;
    (void)surface;
    return PAL_FALSE;
}

static PalResult PAL_CALL customWaitQueue(PalQueue* queue)
{
    (void)queue;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customEnumerateFormats(
    PalAdapter* adapter,
    uint32_t* count,
    PalFormatInfo* formats)
{
    (void)adapter;
    (void)count;
    (void)formats;
}

static PalBool PAL_CALL customIsFormatSupported(
    PalAdapter* adapter,
    PalFormat format)
{
    (void)adapter;
    (void)format;
    return PAL_FALSE;
}

static PalImageUsages PAL_CALL customQueryFormatImageUsages(
    PalAdapter* adapter,
    PalFormat format)
{
    (void)adapter;
    (void)format;
    return 0;
}

static PalSampleCount PAL_CALL customQueryFormatSampleCount(
    PalAdapter* adapter,
    PalFormat format)
{
    (void)adapter;
    (void)format;
    return 0;
}

static PalResult PAL_CALL customCreateImage(
    PalDevice* device,
    const PalImageCreateInfo* info,
    PalImage** image)
{
    (void)device;
    (void)info;
    (void)image;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyImage(PalImage* image)
{
    (void)image;
}

static void PAL_CALL customGetImageInfo(
    PalImage* image,
    PalImageInfo* info)
{
    (void)image;
    (void)info;
}

static void PAL_CALL customGetImageMemoryRequirements(
    PalImage* image,
    PalMemoryRequirements* requirements)
{
    (void)image;
    (void)requirements;
}

static PalResult PAL_CALL customBindImageMemory(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset)
{
    (void)image;
    (void)memory;
    (void)offset;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customCreateImageView(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** imageView)
{
    (void)device;
    (void)image;
    (void)info;
    (void)imageView;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyImageView(PalImageView* imageView)
{
    (void)imageView;
}

static PalResult PAL_CALL customCreateSampler(
    PalDevice* device,
    const PalSamplerCreateInfo* info,
    PalSampler** sampler)
{
    (void)device;
    (void)info;
    (void)sampler;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroySampler(PalSampler* sampler)
{
    (void)sampler;
}

static PalResult PAL_CALL customCreateShader(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** shader)
{
    (void)device;
    (void)info;
    (void)shader;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyShader(PalShader* shader)
{
    (void)shader;
}

static PalResult PAL_CALL customCreateFence(
    PalDevice* device,
    PalBool signaled,
    PalFence** fence)
{
    (void)device;
    (void)signaled;
    (void)fence;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyFence(PalFence* fence)
{
    (void)fence;
}

static PalResult PAL_CALL customWaitFence(
    PalFence* fence,
    uint64_t timeout)
{
    (void)fence;
    (void)timeout;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customResetFence(PalFence* fence)
{
    (void)fence;
    return PAL_RESULT_SUCCESS;
}

static PalBool PAL_CALL customIsFenceSignaled(PalFence* fence)
{
    (void)fence;
    return PAL_FALSE;
}

static PalResult PAL_CALL customCreateSemaphore(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** semaphore)
{
    (void)device;
    (void)enableTimeline;
    (void)semaphore;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroySemaphore(PalSemaphore* semaphore)
{
    (void)semaphore;
}

static PalResult PAL_CALL customCreateCommandPool(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** pool)
{
    (void)device;
    (void)queue;
    (void)pool;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyCommandPool(PalCommandPool* pool)
{
    (void)pool;
}

static PalResult PAL_CALL customAllocateCommandBuffer(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** cmdBuffer)
{
    (void)device;
    (void)pool;
    (void)type;
    (void)cmdBuffer;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customFreeCommandBuffer(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
}

static PalResult PAL_CALL customResetCommandBuffer(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customSubmitCommandBuffer(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info)
{
    (void)queue;
    (void)info;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customCmdBegin(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info)
{
    (void)cmdBuffer;
    (void)info;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customCmdEnd(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customCmdExecuteCommandBuffer(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer)
{
    (void)primaryCmdBuffer;
    (void)secondaryCmdBuffer;
}

static void PAL_CALL customCmdSetFragmentShadingRate(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state)
{
    (void)cmdBuffer;
    (void)state;
}

static void PAL_CALL customCmdDrawMeshTasks(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    (void)cmdBuffer;
    (void)groupCountX;
    (void)groupCountY;
    (void)groupCountZ;
}

static void PAL_CALL customCmdDrawMeshTasksIndirect(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)drawCount;
}

static void PAL_CALL customCmdDrawMeshTasksIndirectCount(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)countBuffer;
    (void)maxDrawCount;
}

static void PAL_CALL customCmdBuildAccelerationStructure(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info)
{
    (void)cmdBuffer;
    (void)info;
}

static void PAL_CALL customCmdBeginRendering(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info)
{
    (void)cmdBuffer;
    (void)info;
}

static void PAL_CALL customCmdEndRendering(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
}

static void PAL_CALL customCmdCopyBuffer(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo)
{
    (void)cmdBuffer;
    (void)dst;
    (void)src;
    (void)copyInfo;
}

static void PAL_CALL customCmdCopyBufferToImage(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo)
{
    (void)cmdBuffer;
    (void)dstImage;
    (void)srcBuffer;
    (void)copyInfo;
}

static void PAL_CALL customCmdCopyImage(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo)
{
    (void)cmdBuffer;
    (void)dst;
    (void)src;
    (void)copyInfo;
}

static void PAL_CALL customCmdCopyImageToBuffer(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo)
{
    (void)cmdBuffer;
    (void)dstBuffer;
    (void)srcImage;
    (void)copyInfo;
}

static void PAL_CALL customCmdBindPipeline(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline)
{
    (void)cmdBuffer;
    (void)pipeline;
}

static void PAL_CALL customCmdSetViewport(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports)
{
    (void)cmdBuffer;
    (void)count;
    (void)viewports;
}

static void PAL_CALL customCmdSetScissors(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors)
{
    (void)cmdBuffer;
    (void)count;
    (void)scissors;
}

static void PAL_CALL customCmdBindVertexBuffers(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets)
{
    (void)cmdBuffer;
    (void)firstSlot;
    (void)count;
    (void)buffers;
    (void)offsets;
}

static void PAL_CALL customCmdBindIndexBuffer(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)offset;
    (void)type;
}

static void PAL_CALL customCmdDraw(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance)
{
    (void)cmdBuffer;
    (void)vertexCount;
    (void)instanceCount;
    (void)firstVertex;
    (void)firstInstance;
}

static void PAL_CALL customCmdDrawIndexed(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance)
{
    (void)cmdBuffer;
    (void)indexCount;
    (void)instanceCount;
    (void)firstIndex;
    (void)vertexOffset;
    (void)firstInstance;
}

static void PAL_CALL customCmdImageBarrier(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info)
{
    (void)cmdBuffer;
    (void)image;
    (void)subresourceRange;
    (void)info;
}

static void PAL_CALL customCmdBufferBarrier(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)info;
}

static void PAL_CALL customCmdDispatch(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    (void)cmdBuffer;
    (void)groupCountX;
    (void)groupCountY;
    (void)groupCountZ;
}

static void PAL_CALL customCmdBindDescriptorSet(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set)
{
    (void)cmdBuffer;
    (void)setIndex;
    (void)set;
}

static void PAL_CALL customCmdPushConstants(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value)
{
    (void)cmdBuffer;
    (void)offset;
    (void)size;
    (void)value;
}

static PalResult PAL_CALL customCreateBuffer(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** buffer)
{
    (void)device;
    (void)info;
    (void)buffer;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyBuffer(PalBuffer* buffer)
{
    (void)buffer;
}

static void PAL_CALL customGetBufferMemoryRequirements(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements)
{
    (void)buffer;
    (void)requirements;
}

static void PAL_CALL customComputeImageStagingRequirements(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements)
{
    (void)device;
    (void)imageFormat;
    (void)copyInfo;
    (void)requirements;
}

static void PAL_CALL customWriteImageStaging(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr)
{
    (void)device;
    (void)imageFormat;
    (void)copyInfo;
    (void)srcData;
    (void)ptr;
}

static PalResult PAL_CALL customBindBufferMemory(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset)
{
    (void)buffer;
    (void)memory;
    (void)offset;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customMapBuffer(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr)
{
    (void)buffer;
    (void)offset;
    (void)size;
    (void)ptr;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customUnmapBuffer(PalBuffer* buffer)
{
    (void)buffer;
}

static PalResult PAL_CALL customCreateDescriptorSetLayout(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** layout)
{
    (void)device;
    (void)info;
    (void)layout;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyDescriptorSetLayout(PalDescriptorSetLayout* layout)
{
    (void)layout;
}

static PalResult PAL_CALL customCreateDescriptorPool(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** pool)
{
    (void)device;
    (void)info;
    (void)pool;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyDescriptorPool(PalDescriptorPool* pool)
{
    (void)pool;
}

static PalResult PAL_CALL customResetDescriptorPool(PalDescriptorPool* pool)
{
    (void)pool;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customAllocateDescriptorSet(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** set)
{
    (void)device;
    (void)pool;
    (void)layout;
    (void)set;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customUpdateDescriptorSet(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos)
{
    (void)device;
    (void)count;
    (void)infos;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customCreatePipelineLayout(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** layout)
{
    (void)device;
    (void)info;
    (void)layout;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyPipelineLayout(PalPipelineLayout* layout)
{
    (void)layout;
}

static PalResult PAL_CALL customCreateGraphicsPipeline(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    (void)device;
    (void)info;
    (void)pipeline;
    return PAL_RESULT_SUCCESS;
}

static PalResult PAL_CALL customCreateComputePipeline(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    (void)device;
    (void)info;
    (void)pipeline;
    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL customDestroyPipeline(PalPipeline* pipeline)
{
    (void)pipeline;
}

/* =========================================================================
 * Vtable2
 * ========================================================================= */

static void PAL_CALL customCmdImageOwnershipTransfer(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    (void)srcCmdBuffer;
    (void)dstCmdBuffer;
    (void)image;
    (void)subresourceRange;
    (void)srcUsageState;
    (void)srcPipelineStages;
}

static void PAL_CALL customCmdBufferOwnershipTransfer(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    (void)srcCmdBuffer;
    (void)dstCmdBuffer;
    (void)buffer;
    (void)srcUsageState;
    (void)srcPipelineStages;
}

static PalBool PAL_CALL customCanQueueShareOwnership(
    PalQueue* a,
    PalQueue* b)
{
    (void)a;
    (void)b;
    return PAL_FALSE;
}

static PalBool PAL_CALL customCanQueueUseUsageState(
    PalQueue* queue,
    PalUsageState state)
{
    (void)queue;
    (void)state;
    return PAL_FALSE;
}

static PalBool PAL_CALL customCanQueueUsePipelineStages(
    PalQueue* queue,
    PalPipelineStages stages)
{
    (void)queue;
    (void)stages;
    return PAL_FALSE;
}

static const PalGraphicsBackendVtable1 s_CustomBackend1 = {
    .enumerateAdapters = customEnumerateAdapters,
    .getAdapterInfo = customGetAdapterInfo,
    .getAdapterCapabilities = customGetAdapterCapabilities,
    .getAdapterFeatures = customGetAdapterFeatures,
    .getHighestSupportedShaderTarget = customGetHighestSupportedShaderTarget,
    .createDevice = customCreateDevice,
    .destroyDevice = customDestroyDevice,
    .getDeviceLostReason = customGetDeviceLostReason,
    .allocateMemory = customAllocateMemory,
    .freeMemory = customFreeMemory,
    .querySamplerAnisotropyCapabilities = customQuerySamplerAnisotropyCapabilities,
    .queryMultiViewCapabilities = nullptr,
    .queryMultiViewportCapabilities = nullptr,
    .queryDepthStencilCapabilities = nullptr,
    .queryFragmentShadingRateCapabilities = nullptr,
    .queryMeshShaderCapabilities = nullptr,
    .queryRayTracingCapabilities = nullptr,
    .queryDescriptorIndexingCapabilities = nullptr,
    .createQueue = customCreateQueue,
    .destroyQueue = customDestroyQueue,
    .waitQueue = customWaitQueue,
    .canQueuePresent = customCanQueuePresent,
    .enumerateFormats = customEnumerateFormats,
    .isFormatSupported = customIsFormatSupported,
    .queryFormatImageUsages = customQueryFormatImageUsages,
    .queryFormatSampleCount = customQueryFormatSampleCount,
    .createImage = customCreateImage,
    .destroyImage = customDestroyImage,
    .getImageInfo = customGetImageInfo,
    .getImageMemoryRequirements = customGetImageMemoryRequirements,
    .bindImageMemory = customBindImageMemory,
    .createImageView = customCreateImageView,
    .destroyImageView = customDestroyImageView,
    .createSampler = customCreateSampler,
    .destroySampler = customDestroySampler,
    .createSurface = nullptr,
    .destroySurface = nullptr,
    .getSurfaceCapabilities = nullptr,
    .createSwapchain = nullptr,
    .destroySwapchain = nullptr,
    .getSwapchainImage = nullptr,
    .getNextSwapchainImage = nullptr,
    .presentSwapchain = nullptr,
    .resizeSwapchain = nullptr,
    .createShader = customCreateShader,
    .destroyShader = customDestroyShader,
    .createFence = customCreateFence,
    .destroyFence = customDestroyFence,
    .waitFence = customWaitFence,
    .resetFence = customResetFence,
    .isFenceSignaled = customIsFenceSignaled,
    .createSemaphore = customCreateSemaphore,
    .destroySemaphore = customDestroySemaphore,
    .waitSemaphore = nullptr,
    .signalSemaphore = nullptr,
    .getSemaphoreValue = nullptr,
    .createCommandPool = customCreateCommandPool,
    .destroyCommandPool = customDestroyCommandPool,
    .allocateCommandBuffer = customAllocateCommandBuffer,
    .freeCommandBuffer = customFreeCommandBuffer,
    .resetCommandBuffer = customResetCommandBuffer,
    .submitCommandBuffer = customSubmitCommandBuffer,
    .cmdBegin = customCmdBegin,
    .cmdEnd = customCmdEnd,
    .cmdExecuteCommandBuffer = customCmdExecuteCommandBuffer,
    .cmdSetFragmentShadingRate = customCmdSetFragmentShadingRate,
    .cmdDrawMeshTasks = customCmdDrawMeshTasks,
    .cmdDrawMeshTasksIndirect = customCmdDrawMeshTasksIndirect,
    .cmdDrawMeshTasksIndirectCount = customCmdDrawMeshTasksIndirectCount,
    .cmdBuildAccelerationStructure = customCmdBuildAccelerationStructure,
    .cmdBeginRendering = customCmdBeginRendering,
    .cmdEndRendering = customCmdEndRendering,
    .cmdCopyBuffer = customCmdCopyBuffer,
    .cmdCopyBufferToImage = customCmdCopyBufferToImage,
    .cmdCopyImage = customCmdCopyImage,
    .cmdCopyImageToBuffer = customCmdCopyImageToBuffer,
    .cmdBindPipeline = customCmdBindPipeline,
    .cmdSetViewport = customCmdSetViewport,
    .cmdSetScissors = customCmdSetScissors,
    .cmdBindVertexBuffers = customCmdBindVertexBuffers,
    .cmdBindIndexBuffer = customCmdBindIndexBuffer,
    .cmdDraw = customCmdDraw,
    .cmdDrawIndirect = nullptr,
    .cmdDrawIndirectCount = nullptr,
    .cmdDrawIndexed = customCmdDrawIndexed,
    .cmdDrawIndexedIndirect = nullptr,
    .cmdDrawIndexedIndirectCount = nullptr,
    .cmdAccelerationStructureBarrier = nullptr,
    .cmdImageBarrier = customCmdImageBarrier,
    .cmdBufferBarrier = customCmdBufferBarrier,
    .cmdDispatch = customCmdDispatch,
    .cmdDispatchBase = nullptr,
    .cmdDispatchIndirect = nullptr,
    .cmdTraceRays = nullptr,
    .cmdTraceRaysIndirect = nullptr,
    .cmdBindDescriptorSet = customCmdBindDescriptorSet,
    .cmdPushConstants = customCmdPushConstants,
    .cmdSetCullMode = nullptr,
    .cmdSetFrontFace = nullptr,
    .cmdSetPrimitiveTopology = nullptr,
    .cmdSetDepthTestEnable = nullptr,
    .cmdSetDepthWriteEnable = nullptr,
    .cmdSetStencilOp = nullptr,
    .createAccelerationStructure = nullptr,
    .destroyAccelerationStructure = nullptr,
    .getAccelerationStructureBuildSize = nullptr,
    .createBuffer = customCreateBuffer,
    .destroyBuffer = customDestroyBuffer,
    .getBufferMemoryRequirements = customGetBufferMemoryRequirements,
    .computeInstanceStagingSize = nullptr,
    .computeImageStagingRequirements = customComputeImageStagingRequirements,
    .writeInstanceStaging = nullptr,
    .writeImageStaging = customWriteImageStaging,
    .bindBufferMemory = customBindBufferMemory,
    .getBufferDeviceAddress = nullptr,
    .mapBuffer = customMapBuffer,
    .unmapBuffer = customUnmapBuffer,
    .createDescriptorSetLayout = customCreateDescriptorSetLayout,
    .destroyDescriptorSetLayout = customDestroyDescriptorSetLayout,
    .createDescriptorPool = customCreateDescriptorPool,
    .destroyDescriptorPool = customDestroyDescriptorPool,
    .resetDescriptorPool = customResetDescriptorPool,
    .allocateDescriptorSet = customAllocateDescriptorSet,
    .updateDescriptorSet = customUpdateDescriptorSet,
    .createPipelineLayout = customCreatePipelineLayout,
    .destroyPipelineLayout = customDestroyPipelineLayout,
    .createGraphicsPipeline = customCreateGraphicsPipeline,
    .createComputePipeline = customCreateComputePipeline,
    .createRayTracingPipeline = nullptr,
    .destroyPipeline = customDestroyPipeline,
    .createShaderBindingTable = nullptr,
    .destroyShaderBindingTable = nullptr,
    .updateShaderBindingTable = nullptr};

static const PalGraphicsBackendVtable2 s_CustomBackend2 = {
    .vtable1 = &s_CustomBackend1,
    .canQueueShareOwnership = customCanQueueShareOwnership,
    .canQueueUseUsageState = customCanQueueUseUsageState,
    .canQueueUsePipelineStages = customCanQueueUsePipelineStages,
    .cmdImageOwnershipTransfer = customCmdImageOwnershipTransfer,
    .cmdBufferOwnershipTransfer = customCmdBufferOwnershipTransfer};

PAL_BACKEND_EXPORT void PAL_CALL palGetGraphicsBackendInfo(PalGraphicsBackendInfo* info)
{
    if (!info) {
        return;
    }

    initCustomBackend();
    info->vtable = &s_CustomBackend2;
    info->version = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2;
    info->reserved = 0;
}

static void logAdapter(PalAdapter* adapter)
{
    PalAdapterInfo info = {0};
    palGetAdapterInfo(adapter, &info);

    uint64_t vramMib = info.vram / (1024ULL * 1024ULL);
    uint64_t sharedMemMib = info.sharedMemory / (1024ULL * 1024ULL);

    palLog(nullptr, "");
    palLog(nullptr, "GPU Name: %s", info.name);
    palLog(nullptr, " Backend Name: %s", info.backendName);
    palLog(nullptr, " Driver Version: %llu", (unsigned long long)info.driverVersion);
    palLog(nullptr, " Vram: %llu MIB", (unsigned long long)vramMib);
    palLog(nullptr, " Shared Memory: %llu MIB", (unsigned long long)sharedMemMib);
    palLog(nullptr, " Device Id: %u", info.deviceId);
    palLog(nullptr, " Vendor Id: %u", info.vendorId);

    const char* typeString = "Unknown";
    switch (info.type) {
    case PAL_ADAPTER_TYPE_INTEGRATED:
        typeString = "Integrated";
        break;

    case PAL_ADAPTER_TYPE_VIRTUAL:
        typeString = "Virtual";
        break;

    case PAL_ADAPTER_TYPE_DISCRETE:
        typeString = "Discrete";
        break;

    case PAL_ADAPTER_TYPE_CPU:
        typeString = "CPU";
        break;
    }

    palLog(nullptr, " Type: %s", typeString);

    const char* apiTypeString = "Unknown";
    switch (info.apiType) {
    case PAL_ADAPTER_API_TYPE_D3D12:
        apiTypeString = "D3D12";
        break;

    case PAL_ADAPTER_API_TYPE_VULKAN:
        apiTypeString = "Vulkan";
        break;

    case PAL_ADAPTER_API_TYPE_METAL:
        apiTypeString = "Metal";
        break;

    case PAL_ADAPTER_API_TYPE_D3D11:
        apiTypeString = "D3D11";
        break;

    case PAL_ADAPTER_API_TYPE_D3D9:
        apiTypeString = "D3D9";
        break;

    case PAL_ADAPTER_API_TYPE_OPENGL:
        apiTypeString = "OpenGL";
        break;

    case PAL_ADAPTER_API_TYPE_OPENGLES:
        apiTypeString = "OpenGL ES";
        break;

    case PAL_ADAPTER_API_TYPE_WEBGPU:
        apiTypeString = "WebGPU";
        break;
    }

    palLog(nullptr, " API Type: %s", apiTypeString);
    palLog(nullptr, "");
}

int main(void)
{
    palLog(nullptr, "Running custom backend itest...");

    PalGraphicsBackendInfo backendInfo = {0};
    palGetGraphicsBackendInfo(&backendInfo);

    PalResult result = palInitGraphics(nullptr, nullptr, 1, &backendInfo);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to initialize graphics system", result);
        return -1;
    }

    int ret = 0;

    uint32_t adapterCount = 0;
    result = palEnumerateAdapters(&adapterCount, nullptr);
    if (result != PAL_RESULT_SUCCESS || adapterCount == 0) {
        palLog(nullptr, "No graphics adapters available");
        ret = -1;
        goto cleanup;
    }

    if (adapterCount > PAL_MAX_CUSTOM_BACKENDS) {
        adapterCount = PAL_MAX_CUSTOM_BACKENDS;
    }

    PalAdapter* adapters[PAL_MAX_CUSTOM_BACKENDS] = {0};
    result = palEnumerateAdapters(&adapterCount, adapters);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to enumerate adapters", result);
        ret = -1;
        goto cleanup;
    }

    for (uint32_t i = 0; i < adapterCount; i++) {
        PalAdapterInfo info = {0};
        palGetAdapterInfo(adapters[i], &info);
        if (strcmp(info.backendName, "Custom") == 0) {
            logAdapter(adapters[i]);
        }
    }

cleanup:
    palShutdownGraphics();
    return ret;
}