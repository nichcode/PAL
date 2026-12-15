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

#if PAL_HAS_VULKAN_BACKEND

// clang-format off

/* =========================================================================
 * Vtable1
 * ========================================================================= */

PalResult PAL_CALL initGraphicsVk(
    const PalGraphicsDebugger* debugger,
    const PalAllocator* allocator);

void PAL_CALL shutdownGraphicsVk(void);

PalResult PAL_CALL enumerateAdaptersVk(
    uint32_t* count,
    PalAdapter** adapters);

void PAL_CALL getAdapterInfoVk(
    PalAdapter* adapter,
    PalAdapterInfo* info);

void PAL_CALL getAdapterCapabilitiesVk(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps);

PalAdapterFeatures PAL_CALL getAdapterFeaturesVk(PalAdapter* adapter);

uint32_t PAL_CALL getHighestSupportedShaderTargetVk(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat);

PalResult PAL_CALL createDeviceVk(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** outDevice);

void PAL_CALL destroyDeviceVk(PalDevice* device);

uint32_t PAL_CALL getDeviceLostReasonVk(PalDevice* device);

PalResult PAL_CALL allocateMemoryVk(
    PalDevice* device,
    PalMemoryType type,
    uint64_t memoryMask,
    uint64_t size,
    PalMemory** outMemory);

void PAL_CALL freeMemoryVk(PalMemory* memory);

void PAL_CALL querySamplerAnisotropyCapabilitiesVk(
    PalDevice* device,
    PalSamplerAnisotropyCapabilities* caps);

void PAL_CALL queryMultiViewCapabilitiesVk(
    PalDevice* device,
    PalMultiViewCapabilities* caps);

void PAL_CALL queryMultiViewportCapabilitiesVk(
    PalDevice* device,
    PalMultiViewportCapabilities* caps);

void PAL_CALL queryDepthStencilCapabilitiesVk(
    PalDevice* device,
    PalDepthStencilCapabilities* caps);

void PAL_CALL queryFragmentShadingRateCapabilitiesVk(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps);

void PAL_CALL queryMeshShaderCapabilitiesVk(
    PalDevice* device,
    PalMeshShaderCapabilities* caps);

void PAL_CALL queryRayTracingCapabilitiesVk(
    PalDevice* device,
    PalRayTracingCapabilities* caps);

void PAL_CALL queryDescriptorIndexingCapabilitiesVk(
    PalDevice* device,
    PalDescriptorIndexingCapabilities* caps);

PalResult PAL_CALL createQueueVk(
    PalDevice* device,
    PalQueueType type,
    PalQueue** outQueue);

void PAL_CALL destroyQueueVk(PalQueue* queue);

PalBool PAL_CALL canQueuePresentVk(
    PalQueue* queue,
    PalSurface* surface);

PalResult PAL_CALL waitQueueVk(PalQueue* queue);

void PAL_CALL enumerateFormatsVk(
    PalAdapter* adapter,
    uint32_t* count,
    PalFormatInfo* outFormats);

PalBool PAL_CALL isFormatSupportedVk(
    PalAdapter* adapter,
    PalFormat format);

PalImageUsages PAL_CALL queryFormatImageUsagesVk(
    PalAdapter* adapter,
    PalFormat format);

PalSampleCount PAL_CALL queryFormatSampleCountVk(
    PalAdapter* adapter,
    PalFormat format);

PalResult PAL_CALL createImageVk(
    PalDevice* device,
    const PalImageCreateInfo* info,
    PalImage** outImage);

void PAL_CALL destroyImageVk(PalImage* image);

void PAL_CALL getImageInfoVk(
    PalImage* image,
    PalImageInfo* info);

void PAL_CALL getImageMemoryRequirementsVk(
    PalImage* image,
    PalMemoryRequirements* requirements);

PalResult PAL_CALL bindImageMemoryVk(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset);

PalResult PAL_CALL createImageViewVk(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** outImageView);

void PAL_CALL destroyImageViewVk(PalImageView* imageView);

PalResult PAL_CALL createSamplerVk(
    PalDevice* device,
    const PalSamplerCreateInfo* info,
    PalSampler** outSampler);

void PAL_CALL destroySamplerVk(PalSampler* sampler);

PalResult PAL_CALL createSurfaceVk(
    PalDevice* device,
    void* window,
    void* windowInstance,
    PalWindowInstanceType instanceType,
    PalSurface** outSurface);

void PAL_CALL destroySurfaceVk(PalSurface* surface);

void PAL_CALL getSurfaceCapabilitiesVk(
    PalDevice* device,
    PalSurface* surface,
    PalSurfaceCapabilities* caps);

PalResult PAL_CALL createSwapchainVk(
    PalDevice* device,
    PalQueue* queue,
    PalSurface* surface,
    const PalSwapchainCreateInfo* info,
    PalSwapchain** outSwapchain);

void PAL_CALL destroySwapchainVk(PalSwapchain* swapchain);

PalImage* PAL_CALL getSwapchainImageVk(
    PalSwapchain* swapchain,
    uint32_t index);

PalResult PAL_CALL getNextSwapchainImageVk(
    PalSwapchain* swapchain,
    const PalSwapchainNextImageInfo* info,
    uint32_t* outIndex);

PalResult PAL_CALL presentSwapchainVk(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore);

PalResult PAL_CALL resizeSwapchainVk(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight);

PalResult PAL_CALL createShaderVk(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** outShader);

void PAL_CALL destroyShaderVk(PalShader* shader);

PalResult PAL_CALL createFenceVk(
    PalDevice* device,
    PalBool signaled,
    PalFence** outFence);

void PAL_CALL destroyFenceVk(PalFence* fence);

PalResult PAL_CALL waitFenceVk(
    PalFence* fence,
    uint64_t timeout);

PalResult PAL_CALL resetFenceVk(PalFence* fence);

PalBool PAL_CALL isFenceSignaledVk(PalFence* fence);

PalResult PAL_CALL createSemaphoreVk(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** outSemaphore);

void PAL_CALL destroySemaphoreVk(PalSemaphore* semaphore);

PalResult PAL_CALL waitSemaphoreVk(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout);

PalResult PAL_CALL signalSemaphoreVk(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value);

PalResult PAL_CALL getSemaphoreValueVk(
    PalSemaphore* semaphore,
    uint64_t* value);

PalResult PAL_CALL createCommandPoolVk(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** outPool);

void PAL_CALL destroyCommandPoolVk(PalCommandPool* pool);

PalResult PAL_CALL allocateCommandBufferVk(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** outCmdBuffer);

void PAL_CALL freeCommandBufferVk(PalCommandBuffer* cmdBuffer);

PalResult PAL_CALL resetCommandBufferVk(PalCommandBuffer* cmdBuffer);

PalResult PAL_CALL submitCommandBufferVk(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info);

PalResult PAL_CALL cmdBeginVk(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info);

PalResult PAL_CALL cmdEndVk(PalCommandBuffer* cmdBuffer);

void PAL_CALL cmdExecuteCommandBufferVk(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer);

void PAL_CALL cmdSetFragmentShadingRateVk(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state);

void PAL_CALL cmdDrawMeshTasksVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ);

void PAL_CALL cmdDrawMeshTasksIndirectVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount);

void PAL_CALL cmdDrawMeshTasksIndirectCountVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount);

void PAL_CALL cmdBuildAccelerationStructureVk(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info);

void PAL_CALL cmdBeginRenderingVk(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info);

void PAL_CALL cmdEndRenderingVk(PalCommandBuffer* cmdBuffer);

void PAL_CALL cmdCopyBufferVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo);

void PAL_CALL cmdCopyBufferToImageVk(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo);

void PAL_CALL cmdCopyImageVk(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo);

void PAL_CALL cmdCopyImageToBufferVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo);

void PAL_CALL cmdBindPipelineVk(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline);

void PAL_CALL cmdSetViewportVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports);

void PAL_CALL cmdSetScissorsVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors);

void PAL_CALL cmdBindVertexBuffersVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets);

void PAL_CALL cmdBindIndexBufferVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type);

void PAL_CALL cmdDrawVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance);

void PAL_CALL cmdDrawIndirectVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count);

void PAL_CALL cmdDrawIndirectCountVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount);

void PAL_CALL cmdDrawIndexedVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance);

void PAL_CALL cmdDrawIndexedIndirectVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count);

void PAL_CALL cmdDrawIndexedIndirectCountVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount);

void PAL_CALL cmdAccelerationStructureBarrierVk(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info);

void PAL_CALL cmdImageBarrierVk(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info);

void PAL_CALL cmdBufferBarrierVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info);

void PAL_CALL cmdDispatchVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ);

void PAL_CALL cmdDispatchBaseVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t baseGroupX,
    uint32_t baseGroupY,
    uint32_t baseGroupZ,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ);

void PAL_CALL cmdDispatchIndirectVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer);

void PAL_CALL cmdTraceRaysVk(
    PalCommandBuffer* cmdBuffer,
    PalShaderBindingTable* sbt,
    uint32_t raygenIndex,
    uint32_t width,
    uint32_t height,
    uint32_t depth);

void PAL_CALL cmdTraceRaysIndirectVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t raygenIndex,
    PalShaderBindingTable* sbt,
    PalBuffer* buffer);

void PAL_CALL cmdBindDescriptorSetVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set);

void PAL_CALL cmdPushConstantsVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value);

void PAL_CALL cmdSetCullModeVk(
    PalCommandBuffer* cmdBuffer,
    PalCullMode cullMode);

void PAL_CALL cmdSetFrontFaceVk(
    PalCommandBuffer* cmdBuffer,
    PalFrontFace frontFace);

void PAL_CALL cmdSetPrimitiveTopologyVk(
    PalCommandBuffer* cmdBuffer,
    PalPrimitiveTopology topology);

void PAL_CALL cmdSetDepthTestEnableVk(
    PalCommandBuffer* cmdBuffer,
    PalBool enable);

void PAL_CALL cmdSetDepthWriteEnableVk(
    PalCommandBuffer* cmdBuffer,
    PalBool enable);

void PAL_CALL cmdSetStencilOpVk(
    PalCommandBuffer* cmdBuffer,
    PalStencilFaceFlags faceMask,
    PalStencilOp failOp,
    PalStencilOp passOp,
    PalStencilOp depthFailOp,
    PalCompareOp compareOp);

PalResult PAL_CALL createAccelerationStructureVk(
    PalDevice* device,
    const PalAccelerationStructureCreateInfo* info,
    PalAccelerationStructure** outAs);

void PAL_CALL destroyAccelerationStructureVk(PalAccelerationStructure* as);

void PAL_CALL getAccelerationStructureBuildSizeVk(
    PalDevice* device,
    const PalAccelerationStructureBuildInfo* info,
    PalAccelerationStructureBuildSize* size);

void PAL_CALL computeInstanceStagingSizeVk(
    PalDevice* device,
    uint32_t instanceCount,
    size_t* size);

void PAL_CALL computeImageStagingRequirementsVk(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements);

void PAL_CALL writeInstanceStagingVk(
    PalDevice* device,
    uint32_t instanceCount,
    const PalAccelerationStructureInstance* instances,
    void* ptr);

void PAL_CALL writeImageStagingVk(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr);

PalResult PAL_CALL createBufferVk(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** outBuffer);

void PAL_CALL destroyBufferVk(PalBuffer* buffer);

void PAL_CALL getBufferMemoryRequirementsVk(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements);

PalResult PAL_CALL bindBufferMemoryVk(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset);

PalResult PAL_CALL mapBufferVk(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr);

void PAL_CALL unmapBufferVk(PalBuffer* buffer);

PalDeviceAddress PAL_CALL getBufferDeviceAddressVk(PalBuffer* buffer);

PalResult PAL_CALL createDescriptorSetLayoutVk(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** outLayout);

void PAL_CALL destroyDescriptorSetLayoutVk(PalDescriptorSetLayout* layout);

PalResult PAL_CALL createDescriptorPoolVk(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** outPool);

void PAL_CALL destroyDescriptorPoolVk(PalDescriptorPool* pool);

PalResult PAL_CALL resetDescriptorPoolVk(PalDescriptorPool* pool);

PalResult PAL_CALL allocateDescriptorSetVk(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** outSet);

PalResult PAL_CALL updateDescriptorSetVk(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos);

PalResult PAL_CALL createPipelineLayoutVk(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** outLayout);

void PAL_CALL destroyPipelineLayoutVk(PalPipelineLayout* layout);

PalResult PAL_CALL createGraphicsPipelineVk(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** outPipeline);

PalResult PAL_CALL createComputePipelineVk(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** outPipeline);

PalResult PAL_CALL createRayTracingPipelineVk(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** outPipeline);

void PAL_CALL destroyPipelineVk(PalPipeline* pipeline);

PalResult PAL_CALL createShaderBindingTableVk(
    PalDevice* device,
    const PalShaderBindingTableCreateInfo* info,
    PalShaderBindingTable** outSbt);

void PAL_CALL destroyShaderBindingTableVk(PalShaderBindingTable* sbt);

void PAL_CALL updateShaderBindingTableVk(
    PalShaderBindingTable* sbt,
    uint32_t count,
    const PalShaderBindingTableRecordInfo* infos);


/* =========================================================================
 * Vtable2
 * ========================================================================= */

void PAL_CALL cmdImageOwnershipTransferVk(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages);

void PAL_CALL cmdBufferOwnershipTransferVk(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages);

PalBool PAL_CALL canQueueShareOwnershipVk(
    PalQueue* a,
    PalQueue* b);

PalBool PAL_CALL canQueueUseUsageStateVk(
    PalQueue* queue,
    PalUsageState state);

PalBool PAL_CALL canQueueUsePipelineStagesVk(
    PalQueue* queue,
    PalPipelineStages stages);


/* =========================================================================
 * Vtable3
 * ========================================================================= */

uint64_t PAL_CALL getNativeHandleCapabilitiesVk(PalAdapter* adapter);

PalResult PAL_CALL getNativeHandleVk(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle);


/* =========================================================================
 * Backend Table
 * ========================================================================= */

static const PalGraphicsBackendVtable1 s_VkBackend1 = {
    .enumerateAdapters = enumerateAdaptersVk,
    .getAdapterInfo = getAdapterInfoVk,
    .getAdapterCapabilities = getAdapterCapabilitiesVk,
    .getAdapterFeatures = getAdapterFeaturesVk,
    .getHighestSupportedShaderTarget = getHighestSupportedShaderTargetVk,
    .createDevice = createDeviceVk,
    .destroyDevice = destroyDeviceVk,
    .getDeviceLostReason = getDeviceLostReasonVk,
    .allocateMemory = allocateMemoryVk,
    .freeMemory = freeMemoryVk,
    .querySamplerAnisotropyCapabilities = querySamplerAnisotropyCapabilitiesVk,
    .queryMultiViewCapabilities = queryMultiViewCapabilitiesVk,
    .queryMultiViewportCapabilities = queryMultiViewportCapabilitiesVk,
    .queryDepthStencilCapabilities = queryDepthStencilCapabilitiesVk,
    .queryFragmentShadingRateCapabilities = queryFragmentShadingRateCapabilitiesVk,
    .queryMeshShaderCapabilities = queryMeshShaderCapabilitiesVk,
    .queryRayTracingCapabilities = queryRayTracingCapabilitiesVk,
    .queryDescriptorIndexingCapabilities = queryDescriptorIndexingCapabilitiesVk,
    .createQueue = createQueueVk,
    .destroyQueue = destroyQueueVk,
    .waitQueue = waitQueueVk,
    .canQueuePresent = canQueuePresentVk,
    .enumerateFormats = enumerateFormatsVk,
    .isFormatSupported = isFormatSupportedVk,
    .queryFormatImageUsages = queryFormatImageUsagesVk,
    .queryFormatSampleCount = queryFormatSampleCountVk,
    .createImage = createImageVk,
    .destroyImage = destroyImageVk,
    .getImageInfo = getImageInfoVk,
    .getImageMemoryRequirements = getImageMemoryRequirementsVk,
    .bindImageMemory = bindImageMemoryVk,
    .createImageView = createImageViewVk,
    .destroyImageView = destroyImageViewVk,
    .createSampler = createSamplerVk,
    .destroySampler = destroySamplerVk,
    .createSurface = createSurfaceVk,
    .destroySurface = destroySurfaceVk,
    .getSurfaceCapabilities = getSurfaceCapabilitiesVk,
    .createSwapchain = createSwapchainVk,
    .destroySwapchain = destroySwapchainVk,
    .getSwapchainImage = getSwapchainImageVk,
    .getNextSwapchainImage = getNextSwapchainImageVk,
    .presentSwapchain = presentSwapchainVk,
    .resizeSwapchain = resizeSwapchainVk,
    .createShader = createShaderVk,
    .destroyShader = destroyShaderVk,
    .createFence = createFenceVk,
    .destroyFence = destroyFenceVk,
    .waitFence = waitFenceVk,
    .resetFence = resetFenceVk,
    .isFenceSignaled = isFenceSignaledVk,
    .createSemaphore = createSemaphoreVk,
    .destroySemaphore = destroySemaphoreVk,
    .waitSemaphore = waitSemaphoreVk,
    .signalSemaphore = signalSemaphoreVk,
    .getSemaphoreValue = getSemaphoreValueVk,
    .createCommandPool = createCommandPoolVk,
    .destroyCommandPool = destroyCommandPoolVk,
    .allocateCommandBuffer = allocateCommandBufferVk,
    .freeCommandBuffer = freeCommandBufferVk,
    .resetCommandBuffer = resetCommandBufferVk,
    .submitCommandBuffer = submitCommandBufferVk,
    .cmdBegin = cmdBeginVk,
    .cmdEnd = cmdEndVk,
    .cmdExecuteCommandBuffer = cmdExecuteCommandBufferVk,
    .cmdSetFragmentShadingRate = cmdSetFragmentShadingRateVk,
    .cmdDrawMeshTasks = cmdDrawMeshTasksVk,
    .cmdDrawMeshTasksIndirect = cmdDrawMeshTasksIndirectVk,
    .cmdDrawMeshTasksIndirectCount = cmdDrawMeshTasksIndirectCountVk,
    .cmdBuildAccelerationStructure = cmdBuildAccelerationStructureVk,
    .cmdBeginRendering = cmdBeginRenderingVk,
    .cmdEndRendering = cmdEndRenderingVk,
    .cmdCopyBuffer = cmdCopyBufferVk,
    .cmdCopyBufferToImage = cmdCopyBufferToImageVk,
    .cmdCopyImage = cmdCopyImageVk,
    .cmdCopyImageToBuffer = cmdCopyImageToBufferVk,
    .cmdBindPipeline = cmdBindPipelineVk,
    .cmdSetViewport = cmdSetViewportVk,
    .cmdSetScissors = cmdSetScissorsVk,
    .cmdBindVertexBuffers = cmdBindVertexBuffersVk,
    .cmdBindIndexBuffer = cmdBindIndexBufferVk,
    .cmdDraw = cmdDrawVk,
    .cmdDrawIndirect = cmdDrawIndirectVk,
    .cmdDrawIndirectCount = cmdDrawIndirectCountVk,
    .cmdDrawIndexed = cmdDrawIndexedVk,
    .cmdDrawIndexedIndirect = cmdDrawIndexedIndirectVk,
    .cmdDrawIndexedIndirectCount = cmdDrawIndexedIndirectCountVk,
    .cmdAccelerationStructureBarrier = cmdAccelerationStructureBarrierVk,
    .cmdImageBarrier = cmdImageBarrierVk,
    .cmdBufferBarrier = cmdBufferBarrierVk,
    .cmdDispatch = cmdDispatchVk,
    .cmdDispatchBase = cmdDispatchBaseVk,
    .cmdDispatchIndirect = cmdDispatchIndirectVk,
    .cmdTraceRays = cmdTraceRaysVk,
    .cmdTraceRaysIndirect = cmdTraceRaysIndirectVk,
    .cmdBindDescriptorSet = cmdBindDescriptorSetVk,
    .cmdPushConstants = cmdPushConstantsVk,
    .cmdSetCullMode = cmdSetCullModeVk,
    .cmdSetFrontFace = cmdSetFrontFaceVk,
    .cmdSetPrimitiveTopology = cmdSetPrimitiveTopologyVk,
    .cmdSetDepthTestEnable = cmdSetDepthTestEnableVk,
    .cmdSetDepthWriteEnable = cmdSetDepthWriteEnableVk,
    .cmdSetStencilOp = cmdSetStencilOpVk,
    .createAccelerationstructure = createAccelerationStructureVk,
    .destroyAccelerationstructure = destroyAccelerationStructureVk,
    .getAccelerationStructureBuildSize = getAccelerationStructureBuildSizeVk,
    .createBuffer = createBufferVk,
    .destroyBuffer = destroyBufferVk,
    .getBufferMemoryRequirements = getBufferMemoryRequirementsVk,
    .computeInstanceStagingSize = computeInstanceStagingSizeVk,
    .computeImageStagingRequirements = computeImageStagingRequirementsVk,
    .writeInstanceStaging = writeInstanceStagingVk,
    .writeImageStaging = writeImageStagingVk,
    .bindBufferMemory = bindBufferMemoryVk,
    .getBufferDeviceAddress = getBufferDeviceAddressVk,
    .mapBuffer = mapBufferVk,
    .unmapBuffer = unmapBufferVk,
    .createDescriptorSetLayout = createDescriptorSetLayoutVk,
    .destroyDescriptorSetLayout = destroyDescriptorSetLayoutVk,
    .createDescriptorPool = createDescriptorPoolVk,
    .destroyDescriptorPool = destroyDescriptorPoolVk,
    .resetDescriptorPool = resetDescriptorPoolVk,
    .allocateDescriptorSet = allocateDescriptorSetVk,
    .updateDescriptorSet = updateDescriptorSetVk,
    .createPipelineLayout = createPipelineLayoutVk,
    .destroyPipelineLayout = destroyPipelineLayoutVk,
    .createGraphicsPipeline = createGraphicsPipelineVk,
    .createComputePipeline = createComputePipelineVk,
    .createRayTracingPipeline = createRayTracingPipelineVk,
    .destroyPipeline = destroyPipelineVk,
    .createShaderBindingTable = createShaderBindingTableVk,
    .destroyShaderBindingTable = destroyShaderBindingTableVk,
    .updateShaderBindingTable = updateShaderBindingTableVk};

static const PalGraphicsBackendVtable2 s_VkBackend2 = {
    .vtable1 = &s_VkBackend1,
    .canQueueShareOwnership = canQueueShareOwnershipVk,
    .canQueueUseUsageState = canQueueUseUsageStateVk,
    .canQueueUsePipelineStages = canQueueUsePipelineStagesVk,
    .cmdImageOwnershipTransfer = cmdImageOwnershipTransferVk,
    .cmdBufferOwnershipTransfer = cmdBufferOwnershipTransferVk};

static const PalGraphicsBackendVtable3 s_VkBackend3 = {
    .vtable2 = &s_VkBackend2,
    .getNativeHandleCapabilities = getNativeHandleCapabilitiesVk,
    .getNativeHandle = getNativeHandleVk};

const GraphicsBackend g_VkBackend = {
    .init = initGraphicsVk,
    .shutdown = shutdownGraphicsVk,
    .isCore = PAL_TRUE,
    .vtbl1 = &s_VkBackend1,
    .vtbl2 = &s_VkBackend2,
    .vtbl3 = &s_VkBackend3
};

// clang-format on

#endif // PAL_HAS_VULKAN_BACKEND