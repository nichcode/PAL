/**
 * Copyright (C) 2025-2026 Nicholas Agbo <agbonicholas04@gmail.com>
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include "graphics/backend_graphics.h"

// clang-format off

/* =========================================================================
 * Vtable1
 * ========================================================================= */

PalResult PAL_CALL initGraphicsDebug(
    const PalGraphicsDebugger* debugger,
    const PalAllocator* allocator);

void PAL_CALL shutdownGraphicsDebug(void);

PalResult PAL_CALL enumerateAdaptersDebug(
    uint32_t* count,
    PalAdapter** adapters);

void PAL_CALL getAdapterInfoDebug(
    PalAdapter* adapter,
    PalAdapterInfo* info);

void PAL_CALL getAdapterCapabilitiesDebug(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps);

PalAdapterFeatures PAL_CALL getAdapterFeaturesDebug(PalAdapter* adapter);

uint32_t PAL_CALL getHighestSupportedShaderTargetDebug(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat);

PalResult PAL_CALL createDeviceDebug(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** outDevice);

void PAL_CALL destroyDeviceDebug(PalDevice* device);

uint32_t PAL_CALL getDeviceLostReasonDebug(PalDevice* device);

PalResult PAL_CALL allocateMemoryDebug(
    PalDevice* device,
    PalMemoryType type,
    uint64_t memoryMask,
    uint64_t size,
    PalMemory** outMemory);

void PAL_CALL freeMemoryDebug(PalMemory* memory);

void PAL_CALL querySamplerAnisotropyCapabilitiesDebug(
    PalDevice* device,
    PalSamplerAnisotropyCapabilities* caps);

void PAL_CALL queryMultiViewCapabilitiesDebug(
    PalDevice* device,
    PalMultiViewCapabilities* caps);

void PAL_CALL queryMultiViewportCapabilitiesDebug(
    PalDevice* device,
    PalMultiViewportCapabilities* caps);

void PAL_CALL queryDepthStencilCapabilitiesDebug(
    PalDevice* device,
    PalDepthStencilCapabilities* caps);

void PAL_CALL queryFragmentShadingRateCapabilitiesDebug(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps);

void PAL_CALL queryMeshShaderCapabilitiesDebug(
    PalDevice* device,
    PalMeshShaderCapabilities* caps);

void PAL_CALL queryRayTracingCapabilitiesDebug(
    PalDevice* device,
    PalRayTracingCapabilities* caps);

void PAL_CALL queryDescriptorIndexingCapabilitiesDebug(
    PalDevice* device,
    PalDescriptorIndexingCapabilities* caps);

PalResult PAL_CALL createQueueDebug(
    PalDevice* device,
    PalQueueType type,
    PalQueue** outQueue);

void PAL_CALL destroyQueueDebug(PalQueue* queue);

PalBool PAL_CALL canQueuePresentDebug(
    PalQueue* queue,
    PalSurface* surface);

PalResult PAL_CALL waitQueueDebug(PalQueue* queue);

void PAL_CALL enumerateFormatsDebug(
    PalAdapter* adapter,
    uint32_t* count,
    PalFormatInfo* outFormats);

PalBool PAL_CALL isFormatSupportedDebug(
    PalAdapter* adapter,
    PalFormat format);

PalImageUsages PAL_CALL queryFormatImageUsagesDebug(
    PalAdapter* adapter,
    PalFormat format);

PalSampleCount PAL_CALL queryFormatSampleCountDebug(
    PalAdapter* adapter,
    PalFormat format);

PalResult PAL_CALL createImageDebug(
    PalDevice* device,
    const PalImageCreateInfo* info,
    PalImage** outImage);

void PAL_CALL destroyImageDebug(PalImage* image);

void PAL_CALL getImageInfoDebug(
    PalImage* image,
    PalImageInfo* info);

void PAL_CALL getImageMemoryRequirementsDebug(
    PalImage* image,
    PalMemoryRequirements* requirements);

PalResult PAL_CALL bindImageMemoryDebug(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset);

PalResult PAL_CALL createImageViewDebug(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** outImageView);

void PAL_CALL destroyImageViewDebug(PalImageView* imageView);

PalResult PAL_CALL createSamplerDebug(
    PalDevice* device,
    const PalSamplerCreateInfo* info,
    PalSampler** outSampler);

void PAL_CALL destroySamplerDebug(PalSampler* sampler);

PalResult PAL_CALL createSurfaceDebug(
    PalDevice* device,
    void* window,
    void* windowInstance,
    PalWindowInstanceType instanceType,
    PalSurface** outSurface);

void PAL_CALL destroySurfaceDebug(PalSurface* surface);

void PAL_CALL getSurfaceCapabilitiesDebug(
    PalDevice* device,
    PalSurface* surface,
    PalSurfaceCapabilities* caps);

PalResult PAL_CALL createSwapchainDebug(
    PalDevice* device,
    PalQueue* queue,
    PalSurface* surface,
    const PalSwapchainCreateInfo* info,
    PalSwapchain** outSwapchain);

void PAL_CALL destroySwapchainDebug(PalSwapchain* swapchain);

PalImage* PAL_CALL getSwapchainImageDebug(
    PalSwapchain* swapchain,
    uint32_t index);

PalResult PAL_CALL getNextSwapchainImageDebug(
    PalSwapchain* swapchain,
    const PalSwapchainNextImageInfo* info,
    uint32_t* outIndex);

PalResult PAL_CALL presentSwapchainDebug(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore);

PalResult PAL_CALL resizeSwapchainDebug(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight);

PalResult PAL_CALL createShaderDebug(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** outShader);

void PAL_CALL destroyShaderDebug(PalShader* shader);

PalResult PAL_CALL createFenceDebug(
    PalDevice* device,
    PalBool signaled,
    PalFence** outFence);

void PAL_CALL destroyFenceDebug(PalFence* fence);

PalResult PAL_CALL waitFenceDebug(
    PalFence* fence,
    uint64_t timeout);

PalResult PAL_CALL resetFenceDebug(PalFence* fence);

PalBool PAL_CALL isFenceSignaledDebug(PalFence* fence);

PalResult PAL_CALL createSemaphoreDebug(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** outSemaphore);

void PAL_CALL destroySemaphoreDebug(PalSemaphore* semaphore);

PalResult PAL_CALL waitSemaphoreDebug(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout);

PalResult PAL_CALL signalSemaphoreDebug(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value);

PalResult PAL_CALL getSemaphoreValueDebug(
    PalSemaphore* semaphore,
    uint64_t* value);

PalResult PAL_CALL createCommandPoolDebug(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** outPool);

void PAL_CALL destroyCommandPoolDebug(PalCommandPool* pool);

PalResult PAL_CALL allocateCommandBufferDebug(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** outCmdBuffer);

void PAL_CALL freeCommandBufferDebug(PalCommandBuffer* cmdBuffer);

PalResult PAL_CALL resetCommandBufferDebug(PalCommandBuffer* cmdBuffer);

PalResult PAL_CALL submitCommandBufferDebug(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info);

PalResult PAL_CALL cmdBeginDebug(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info);

PalResult PAL_CALL cmdEndDebug(PalCommandBuffer* cmdBuffer);

void PAL_CALL cmdExecuteCommandBufferDebug(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer);

void PAL_CALL cmdSetFragmentShadingRateDebug(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state);

void PAL_CALL cmdDrawMeshTasksDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ);

void PAL_CALL cmdDrawMeshTasksIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount);

void PAL_CALL cmdDrawMeshTasksIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount);

void PAL_CALL cmdBuildAccelerationStructureDebug(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info);

void PAL_CALL cmdBeginRenderingDebug(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info);

void PAL_CALL cmdEndRenderingDebug(PalCommandBuffer* cmdBuffer);

void PAL_CALL cmdCopyBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo);

void PAL_CALL cmdCopyBufferToImageDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo);

void PAL_CALL cmdCopyImageDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo);

void PAL_CALL cmdCopyImageToBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo);

void PAL_CALL cmdBindPipelineDebug(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline);

void PAL_CALL cmdSetViewportDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports);

void PAL_CALL cmdSetScissorsDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors);

void PAL_CALL cmdBindVertexBuffersDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets);

void PAL_CALL cmdBindIndexBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type);

void PAL_CALL cmdDrawDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance);

void PAL_CALL cmdDrawIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count);

void PAL_CALL cmdDrawIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount);

void PAL_CALL cmdDrawIndexedDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance);

void PAL_CALL cmdDrawIndexedIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count);

void PAL_CALL cmdDrawIndexedIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount);

void PAL_CALL cmdAccelerationStructureBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info);

void PAL_CALL cmdImageBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info);

void PAL_CALL cmdBufferBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info);

void PAL_CALL cmdDispatchDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ);

void PAL_CALL cmdDispatchBaseDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t baseGroupX,
    uint32_t baseGroupY,
    uint32_t baseGroupZ,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ);

void PAL_CALL cmdDispatchIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer);

void PAL_CALL cmdTraceRaysDebug(
    PalCommandBuffer* cmdBuffer,
    PalShaderBindingTable* sbt,
    uint32_t raygenIndex,
    uint32_t width,
    uint32_t height,
    uint32_t depth);

void PAL_CALL cmdTraceRaysIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t raygenIndex,
    PalShaderBindingTable* sbt,
    PalBuffer* buffer);

void PAL_CALL cmdBindDescriptorSetDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set);

void PAL_CALL cmdPushConstantsDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value);

void PAL_CALL cmdSetCullModeDebug(
    PalCommandBuffer* cmdBuffer,
    PalCullMode cullMode);

void PAL_CALL cmdSetFrontFaceDebug(
    PalCommandBuffer* cmdBuffer,
    PalFrontFace frontFace);

void PAL_CALL cmdSetPrimitiveTopologyDebug(
    PalCommandBuffer* cmdBuffer,
    PalPrimitiveTopology topology);

void PAL_CALL cmdSetDepthTestEnableDebug(
    PalCommandBuffer* cmdBuffer,
    PalBool enable);

void PAL_CALL cmdSetDepthWriteEnableDebug(
    PalCommandBuffer* cmdBuffer,
    PalBool enable);

void PAL_CALL cmdSetStencilOpDebug(
    PalCommandBuffer* cmdBuffer,
    PalStencilFaceFlags faceMask,
    PalStencilOp failOp,
    PalStencilOp passOp,
    PalStencilOp depthFailOp,
    PalCompareOp compareOp);

PalResult PAL_CALL createAccelerationStructureDebug(
    PalDevice* device,
    const PalAccelerationStructureCreateInfo* info,
    PalAccelerationStructure** outAs);

void PAL_CALL destroyAccelerationStructureDebug(PalAccelerationStructure* as);

void PAL_CALL getAccelerationStructureBuildSizeDebug(
    PalDevice* device,
    const PalAccelerationStructureBuildInfo* info,
    PalAccelerationStructureBuildSize* size);

void PAL_CALL computeInstanceStagingSizeDebug(
    PalDevice* device,
    uint32_t instanceCount,
    size_t* size);

void PAL_CALL computeImageStagingRequirementsDebug(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements);

void PAL_CALL writeInstanceStagingDebug(
    PalDevice* device,
    uint32_t instanceCount,
    const PalAccelerationStructureInstance* instances,
    void* ptr);

void PAL_CALL writeImageStagingDebug(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr);

PalResult PAL_CALL createBufferDebug(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** outBuffer);

void PAL_CALL destroyBufferDebug(PalBuffer* buffer);

void PAL_CALL getBufferMemoryRequirementsDebug(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements);

PalResult PAL_CALL bindBufferMemoryDebug(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset);

PalResult PAL_CALL mapBufferDebug(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr);

void PAL_CALL unmapBufferDebug(PalBuffer* buffer);

PalDeviceAddress PAL_CALL getBufferDeviceAddressDebug(PalBuffer* buffer);

PalResult PAL_CALL createDescriptorSetLayoutDebug(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** outLayout);

void PAL_CALL destroyDescriptorSetLayoutDebug(PalDescriptorSetLayout* layout);

PalResult PAL_CALL createDescriptorPoolDebug(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** outPool);

void PAL_CALL destroyDescriptorPoolDebug(PalDescriptorPool* pool);

PalResult PAL_CALL resetDescriptorPoolDebug(PalDescriptorPool* pool);

PalResult PAL_CALL allocateDescriptorSetDebug(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** outSet);

PalResult PAL_CALL updateDescriptorSetDebug(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos);

PalResult PAL_CALL createPipelineLayoutDebug(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** outLayout);

void PAL_CALL destroyPipelineLayoutDebug(PalPipelineLayout* layout);

PalResult PAL_CALL createGraphicsPipelineDebug(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** outPipeline);

PalResult PAL_CALL createComputePipelineDebug(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** outPipeline);

PalResult PAL_CALL createRayTracingPipelineDebug(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** outPipeline);

void PAL_CALL destroyPipelineDebug(PalPipeline* pipeline);

PalResult PAL_CALL createShaderBindingTableDebug(
    PalDevice* device,
    const PalShaderBindingTableCreateInfo* info,
    PalShaderBindingTable** outSbt);

void PAL_CALL destroyShaderBindingTableDebug(PalShaderBindingTable* sbt);

void PAL_CALL updateShaderBindingTableDebug(
    PalShaderBindingTable* sbt,
    uint32_t count,
    const PalShaderBindingTableRecordInfo* infos);


/* =========================================================================
 * Vtable2
 * ========================================================================= */

void PAL_CALL cmdImageOwnershipTransferDebug(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages);

void PAL_CALL cmdBufferOwnershipTransferDebug(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages);

PalBool PAL_CALL canQueueShareOwnershipDebug(
    PalQueue* a,
    PalQueue* b);

PalBool PAL_CALL canQueueUseUsageStateDebug(
    PalQueue* queue,
    PalUsageState state);

PalBool PAL_CALL canQueueUsePipelineStagesDebug(
    PalQueue* queue,
    PalPipelineStages stages);


/* =========================================================================
 * Vtable3
 * ========================================================================= */

uint64_t PAL_CALL getNativeHandleCapabilitiesDebug(PalAdapter* adapter);

PalResult PAL_CALL getNativeHandleDebug(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle);


/* =========================================================================
 * Backend Table
 * ========================================================================= */

static const PalGraphicsBackendVtable1 s_DebugBackend1 = {
    .enumerateAdapters = enumerateAdaptersDebug,
    .getAdapterInfo = getAdapterInfoDebug,
    .getAdapterCapabilities = getAdapterCapabilitiesDebug,
    .getAdapterFeatures = getAdapterFeaturesDebug,
    .getHighestSupportedShaderTarget = getHighestSupportedShaderTargetDebug,
    .createDevice = createDeviceDebug,
    .destroyDevice = destroyDeviceDebug,
    .getDeviceLostReason = getDeviceLostReasonDebug,
    .allocateMemory = allocateMemoryDebug,
    .freeMemory = freeMemoryDebug,
    .querySamplerAnisotropyCapabilities = querySamplerAnisotropyCapabilitiesDebug,
    .queryMultiViewCapabilities = queryMultiViewCapabilitiesDebug,
    .queryMultiViewportCapabilities = queryMultiViewportCapabilitiesDebug,
    .queryDepthStencilCapabilities = queryDepthStencilCapabilitiesDebug,
    .queryFragmentShadingRateCapabilities = queryFragmentShadingRateCapabilitiesDebug,
    .queryMeshShaderCapabilities = queryMeshShaderCapabilitiesDebug,
    .queryRayTracingCapabilities = queryRayTracingCapabilitiesDebug,
    .queryDescriptorIndexingCapabilities = queryDescriptorIndexingCapabilitiesDebug,
    .createQueue = createQueueDebug,
    .destroyQueue = destroyQueueDebug,
    .waitQueue = waitQueueDebug,
    .canQueuePresent = canQueuePresentDebug,
    .enumerateFormats = enumerateFormatsDebug,
    .isFormatSupported = isFormatSupportedDebug,
    .queryFormatImageUsages = queryFormatImageUsagesDebug,
    .queryFormatSampleCount = queryFormatSampleCountDebug,
    .createImage = createImageDebug,
    .destroyImage = destroyImageDebug,
    .getImageInfo = getImageInfoDebug,
    .getImageMemoryRequirements = getImageMemoryRequirementsDebug,
    .bindImageMemory = bindImageMemoryDebug,
    .createImageView = createImageViewDebug,
    .destroyImageView = destroyImageViewDebug,
    .createSampler = createSamplerDebug,
    .destroySampler = destroySamplerDebug,
    .createSurface = createSurfaceDebug,
    .destroySurface = destroySurfaceDebug,
    .getSurfaceCapabilities = getSurfaceCapabilitiesDebug,
    .createSwapchain = createSwapchainDebug,
    .destroySwapchain = destroySwapchainDebug,
    .getSwapchainImage = getSwapchainImageDebug,
    .getNextSwapchainImage = getNextSwapchainImageDebug,
    .presentSwapchain = presentSwapchainDebug,
    .resizeSwapchain = resizeSwapchainDebug,
    .createShader = createShaderDebug,
    .destroyShader = destroyShaderDebug,
    .createFence = createFenceDebug,
    .destroyFence = destroyFenceDebug,
    .waitFence = waitFenceDebug,
    .resetFence = resetFenceDebug,
    .isFenceSignaled = isFenceSignaledDebug,
    .createSemaphore = createSemaphoreDebug,
    .destroySemaphore = destroySemaphoreDebug,
    .waitSemaphore = waitSemaphoreDebug,
    .signalSemaphore = signalSemaphoreDebug,
    .getSemaphoreValue = getSemaphoreValueDebug,
    .createCommandPool = createCommandPoolDebug,
    .destroyCommandPool = destroyCommandPoolDebug,
    .allocateCommandBuffer = allocateCommandBufferDebug,
    .freeCommandBuffer = freeCommandBufferDebug,
    .resetCommandBuffer = resetCommandBufferDebug,
    .submitCommandBuffer = submitCommandBufferDebug,
    .cmdBegin = cmdBeginDebug,
    .cmdEnd = cmdEndDebug,
    .cmdExecuteCommandBuffer = cmdExecuteCommandBufferDebug,
    .cmdSetFragmentShadingRate = cmdSetFragmentShadingRateDebug,
    .cmdDrawMeshTasks = cmdDrawMeshTasksDebug,
    .cmdDrawMeshTasksIndirect = cmdDrawMeshTasksIndirectDebug,
    .cmdDrawMeshTasksIndirectCount = cmdDrawMeshTasksIndirectCountDebug,
    .cmdBuildAccelerationStructure = cmdBuildAccelerationStructureDebug,
    .cmdBeginRendering = cmdBeginRenderingDebug,
    .cmdEndRendering = cmdEndRenderingDebug,
    .cmdCopyBuffer = cmdCopyBufferDebug,
    .cmdCopyBufferToImage = cmdCopyBufferToImageDebug,
    .cmdCopyImage = cmdCopyImageDebug,
    .cmdCopyImageToBuffer = cmdCopyImageToBufferDebug,
    .cmdBindPipeline = cmdBindPipelineDebug,
    .cmdSetViewport = cmdSetViewportDebug,
    .cmdSetScissors = cmdSetScissorsDebug,
    .cmdBindVertexBuffers = cmdBindVertexBuffersDebug,
    .cmdBindIndexBuffer = cmdBindIndexBufferDebug,
    .cmdDraw = cmdDrawDebug,
    .cmdDrawIndirect = cmdDrawIndirectDebug,
    .cmdDrawIndirectCount = cmdDrawIndirectCountDebug,
    .cmdDrawIndexed = cmdDrawIndexedDebug,
    .cmdDrawIndexedIndirect = cmdDrawIndexedIndirectDebug,
    .cmdDrawIndexedIndirectCount = cmdDrawIndexedIndirectCountDebug,
    .cmdAccelerationStructureBarrier = cmdAccelerationStructureBarrierDebug,
    .cmdImageBarrier = cmdImageBarrierDebug,
    .cmdBufferBarrier = cmdBufferBarrierDebug,
    .cmdDispatch = cmdDispatchDebug,
    .cmdDispatchBase = cmdDispatchBaseDebug,
    .cmdDispatchIndirect = cmdDispatchIndirectDebug,
    .cmdTraceRays = cmdTraceRaysDebug,
    .cmdTraceRaysIndirect = cmdTraceRaysIndirectDebug,
    .cmdBindDescriptorSet = cmdBindDescriptorSetDebug,
    .cmdPushConstants = cmdPushConstantsDebug,
    .cmdSetCullMode = cmdSetCullModeDebug,
    .cmdSetFrontFace = cmdSetFrontFaceDebug,
    .cmdSetPrimitiveTopology = cmdSetPrimitiveTopologyDebug,
    .cmdSetDepthTestEnable = cmdSetDepthTestEnableDebug,
    .cmdSetDepthWriteEnable = cmdSetDepthWriteEnableDebug,
    .cmdSetStencilOp = cmdSetStencilOpDebug,
    .createAccelerationstructure = createAccelerationStructureDebug,
    .destroyAccelerationstructure = destroyAccelerationStructureDebug,
    .getAccelerationStructureBuildSize = getAccelerationStructureBuildSizeDebug,
    .createBuffer = createBufferDebug,
    .destroyBuffer = destroyBufferDebug,
    .getBufferMemoryRequirements = getBufferMemoryRequirementsDebug,
    .computeInstanceStagingSize = computeInstanceStagingSizeDebug,
    .computeImageStagingRequirements = computeImageStagingRequirementsDebug,
    .writeInstanceStaging = writeInstanceStagingDebug,
    .writeImageStaging = writeImageStagingDebug,
    .bindBufferMemory = bindBufferMemoryDebug,
    .getBufferDeviceAddress = getBufferDeviceAddressDebug,
    .mapBuffer = mapBufferDebug,
    .unmapBuffer = unmapBufferDebug,
    .createDescriptorSetLayout = createDescriptorSetLayoutDebug,
    .destroyDescriptorSetLayout = destroyDescriptorSetLayoutDebug,
    .createDescriptorPool = createDescriptorPoolDebug,
    .destroyDescriptorPool = destroyDescriptorPoolDebug,
    .resetDescriptorPool = resetDescriptorPoolDebug,
    .allocateDescriptorSet = allocateDescriptorSetDebug,
    .updateDescriptorSet = updateDescriptorSetDebug,
    .createPipelineLayout = createPipelineLayoutDebug,
    .destroyPipelineLayout = destroyPipelineLayoutDebug,
    .createGraphicsPipeline = createGraphicsPipelineDebug,
    .createComputePipeline = createComputePipelineDebug,
    .createRayTracingPipeline = createRayTracingPipelineDebug,
    .destroyPipeline = destroyPipelineDebug,
    .createShaderBindingTable = createShaderBindingTableDebug,
    .destroyShaderBindingTable = destroyShaderBindingTableDebug,
    .updateShaderBindingTable = updateShaderBindingTableDebug};

static const PalGraphicsBackendVtable2 s_DebugBackend2 = {
    .vtable1 = &s_DebugBackend1,
    .canQueueShareOwnership = canQueueShareOwnershipDebug,
    .canQueueUseUsageState = canQueueUseUsageStateDebug,
    .canQueueUsePipelineStages = canQueueUsePipelineStagesDebug,
    .cmdImageOwnershipTransfer = cmdImageOwnershipTransferDebug,
    .cmdBufferOwnershipTransfer = cmdBufferOwnershipTransferDebug};

static const PalGraphicsBackendVtable3 s_DebugBackend3 = {
    .vtable2 = &s_DebugBackend2,
    .getNativeHandleCapabilities = getNativeHandleCapabilitiesDebug,
    .getNativeHandle = getNativeHandleDebug};

const GraphicsBackend g_DebugBackend = {
    .init = initGraphicsDebug,
    .shutdown = shutdownGraphicsDebug,
    .isCore = PAL_TRUE,
    .vtbl1 = &s_DebugBackend1,
    .vtbl2 = &s_DebugBackend2,
    .vtbl3 = &s_DebugBackend3
};

// clang-format on