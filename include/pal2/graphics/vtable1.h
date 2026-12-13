/**
 * @file vtable1.h
 *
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

#ifndef PAL_GRAPHICS_VTABLE1_H
#define PAL_GRAPHICS_VTABLE1_H

#include "acceleration_structure.h"
#include "adapter.h"
#include "buffer.h"
#include "cmd.h"
#include "cmdbuffer.h"
#include "descriptor.h"
#include "device.h"
#include "format.h"
#include "image.h"
#include "memory.h"
#include "pipeline.h"
#include "queue.h"
#include "sampler.h"
#include "sbt.h"
#include "shader.h"
#include "surface.h"
#include "swapchain.h"
#include "sync.h"

/* =========================================================================
 * Adapter
 * ========================================================================= */

/**
 * @typedef EnumerateAdaptersFn
 * @brief Function pointer for @ref palEnumerateAdapters().
 *
 * This function has the same semantics and rules as palEnumerateAdapters().
 *
 * Additional rules:
 * - `adapters` may be `nullptr`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* EnumerateAdaptersFn)(
    uint32_t* count,
    PalAdapter** adapters);

/**
 * @typedef GetAdapterInfoFn
 * @brief Function pointer for @ref palGetAdapterInfo().
 *
 * This function has the same semantics and rules as palGetAdapterInfo().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* GetAdapterInfoFn)(
    PalAdapter* adapter,
    PalAdapterInfo* info);

/**
 * @typedef GetAdapterCapabilitiesFn
 * @brief Function pointer for @ref palGetAdapterCapabilities().
 *
 * This function has the same semantics and rules as palGetAdapterCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* GetAdapterCapabilitiesFn)(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps);

/**
 * @typedef GetAdapterFeaturesFn
 * @brief Function pointer for @ref palGetAdapterFeatures().
 *
 * This function has the same semantics and rules as palGetAdapterFeatures().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalAdapterFeatures(PAL_CALL* GetAdapterFeaturesFn)(PalAdapter* adapter);

/**
 * @typedef GetHighestSupportedShaderTargetFn
 * @brief Function pointer for @ref palGetHighestSupportedShaderTarget().
 *
 * This function has the same semantics and rules as palGetHighestSupportedShaderTarget().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t(PAL_CALL* GetHighestSupportedShaderTargetFn)(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat);

/* =========================================================================
 * Device
 * ========================================================================= */

/**
 * @typedef CreateDeviceFn
 * @brief Function pointer for @ref palCreateDevice().
 *
 * This function has the same semantics and rules as palCreateDevice().
 *
 * Additional rules:
 * - Must validate that all requested bits in `features` are supported by `adapter`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateDeviceFn)(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** device);

/**
 * @typedef DestroyDeviceFn
 * @brief Function pointer for @ref palDestroyDevice().
 *
 * This function has the same semantics and rules as palDestroyDevice().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyDeviceFn)(PalDevice* device);

/**
 * @typedef GetDeviceLostReasonFn
 * @brief Function pointer for @ref palGetDeviceLostReason().
 *
 * This function has the same semantics and rules as palGetDeviceLostReason().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t(PAL_CALL* GetDeviceLostReasonFn)(PalDevice* device);

/* =========================================================================
 * Memory
 * ========================================================================= */

/**
 * @typedef AllocateMemoryFn
 * @brief Function pointer for @ref palAllocateMemory().
 *
 * This function has the same semantics and rules as palAllocateMemory().
 *
 * Additional rules:
 * - Must validate that `type` is supported by the adapter and `memoryMask` is
 *   valid for `type`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* AllocateMemoryFn)(
    PalDevice* device,
    PalMemoryType type,
    uint64_t memoryMask,
    uint64_t size,
    PalMemory** memory);

/**
 * @typedef FreeMemoryFn
 * @brief Function pointer for @ref palFreeMemory().
 *
 * This function has the same semantics and rules as palFreeMemory().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* FreeMemoryFn)(PalMemory* memory);

/* =========================================================================
 * Queue
 * ========================================================================= */

/**
 * @typedef CreateQueueFn
 * @brief Function pointer for @ref palCreateQueue().
 *
 * This function has the same semantics and rules as palCreateQueue().
 *
 * Additional rules:
 * - Must validate that `type` is supported by `device`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateQueueFn)(
    PalDevice* device,
    PalQueueType type,
    PalQueue** queue);

/**
 * @typedef DestroyQueueFn
 * @brief Function pointer for @ref palDestroyQueue().
 *
 * This function has the same semantics and rules as palDestroyQueue().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyQueueFn)(PalQueue* queue);

/**
 * @typedef WaitQueueFn
 * @brief Function pointer for @ref palWaitQueue().
 *
 * This function has the same semantics and rules as palWaitQueue().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* WaitQueueFn)(PalQueue* queue);

/**
 * @typedef CanQueuePresentFn
 * @brief Function pointer for @ref palCanQueuePresent().
 *
 * This function has the same semantics and rules as palCanQueuePresent().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalBool(PAL_CALL* CanQueuePresentFn)(
    PalQueue* queue,
    PalSurface* surface);

/* =========================================================================
 * Format
 * ========================================================================= */

/**
 * @typedef EnumerateFormatsFn
 * @brief Function pointer for @ref palEnumerateFormats().
 *
 * This function has the same semantics and rules as palEnumerateFormats().
 *
 * Additional rules:
 * - `formats` may be `nullptr`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* EnumerateFormatsFn)(
    PalAdapter* adapter,
    uint32_t* count,
    PalFormatInfo* formats);

/**
 * @typedef IsFormatSupportedFn
 * @brief Function pointer for @ref palIsFormatSupported().
 *
 * This function has the same semantics and rules as palIsFormatSupported().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalBool(PAL_CALL* IsFormatSupportedFn)(
    PalAdapter* adapter,
    PalFormat format);

/**
 * @typedef QueryFormatImageUsagesFn
 * @brief Function pointer for @ref palQueryFormatImageUsages().
 *
 * This function has the same semantics and rules as palQueryFormatImageUsages().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalImageUsages(PAL_CALL* QueryFormatImageUsagesFn)(
    PalAdapter* adapter,
    PalFormat format);

/**
 * @typedef QueryFormatSampleCountFn
 * @brief Function pointer for @ref palQueryFormatSampleCount().
 *
 * This function has the same semantics and rules as palQueryFormatSampleCount().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalSampleCount(PAL_CALL* QueryFormatSampleCountFn)(
    PalAdapter* adapter,
    PalFormat format);

/* =========================================================================
 * Image
 * ========================================================================= */

/**
 * @typedef CreateImageFn
 * @brief Function pointer for @ref palCreateImage().
 *
 * This function has the same semantics and rules as palCreateImage().
 *
 * Additional rules:
 * - Must validate `info` dimensions, format, usages, sample count, and memory
 *   usage against `device` capabilities.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateImageFn)(
    PalDevice* device,
    const PalImageCreateInfo* info,
    PalImage** image);

/**
 * @typedef DestroyImageFn
 * @brief Function pointer for @ref palDestroyImage().
 *
 * This function has the same semantics and rules as palDestroyImage().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyImageFn)(PalImage* image);

/**
 * @typedef GetImageInfoFn
 * @brief Function pointer for @ref palGetImageInfo().
 *
 * This function has the same semantics and rules as palGetImageInfo().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* GetImageInfoFn)(
    PalImage* image,
    PalImageInfo* info);

/**
 * @typedef GetImageMemoryRequirementsFn
 * @brief Function pointer for @ref palGetImageMemoryRequirements().
 *
 * This function has the same semantics and rules as palGetImageMemoryRequirements().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* GetImageMemoryRequirementsFn)(
    PalImage* image,
    PalMemoryRequirements* requirements);

/**
 * @typedef BindImageMemoryFn
 * @brief Function pointer for @ref palBindImageMemory().
 *
 * This function has the same semantics and rules as palBindImageMemory().
 *
 * Additional rules:
 * - Must validate offset alignment, memory bounds, unbound state, and
 *   memoryMask compatibility with image.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* BindImageMemoryFn)(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset);

/**
 * @typedef ComputeImageStagingRequirementsFn
 * @brief Function pointer for @ref palComputeImageStagingRequirements().
 *
 * This function has the same semantics and rules as palComputeImageStagingRequirements().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* ComputeImageStagingRequirementsFn)(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements);

/**
 * @typedef WriteImageStagingFn
 * @brief Function pointer for @ref palWriteImageStaging().
 *
 * This function has the same semantics and rules as palWriteImageStaging().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* WriteImageStagingFn)(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr);

/**
 * @typedef CreateImageViewFn
 * @brief Function pointer for @ref palCreateImageView().
 *
 * This function has the same semantics and rules as palCreateImageView().
 *
 * Additional rules:
 * - Must validate view type compatibility with image, subresource range
 *   bounds, and enabled adapter features.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateImageViewFn)(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** imageView);

/**
 * @typedef DestroyImageViewFn
 * @brief Function pointer for @ref palDestroyImageView().
 *
 * This function has the same semantics and rules as palDestroyImageView().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyImageViewFn)(PalImageView* imageView);

/* =========================================================================
 * Sampler
 * ========================================================================= */

/**
 * @typedef CreateSamplerFn
 * @brief Function pointer for @ref palCreateSampler().
 *
 * This function has the same semantics and rules as palCreateSampler().
 *
 * Additional rules:
 * - Must validate info parameters and anisotropy limits against device capabilities.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateSamplerFn)(
    PalDevice* device,
    const PalSamplerCreateInfo* info,
    PalSampler** sampler);

/**
 * @typedef DestroySamplerFn
 * @brief Function pointer for @ref palDestroySampler().
 *
 * This function has the same semantics and rules as palDestroySampler().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroySamplerFn)(PalSampler* sampler);

/**
 * @typedef QuerySamplerAnisotropyCapabilitiesFn
 * @brief Function pointer for @ref palQuerySamplerAnisotropyCapabilities().
 *
 * This function has the same semantics and rules as palQuerySamplerAnisotropyCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* QuerySamplerAnisotropyCapabilitiesFn)(
    PalDevice* device,
    PalSamplerAnisotropyCapabilities* caps);

/* =========================================================================
 * Shader
 * ========================================================================= */

/**
 * @typedef CreateShaderFn
 * @brief Function pointer for @ref palCreateShader().
 *
 * This function has the same semantics and rules as palCreateShader().
 *
 * Additional rules:
 * - Must validate shader target version, and required adapter
 *   features for all entry stages.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateShaderFn)(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** shader);

/**
 * @typedef DestroyShaderFn
 * @brief Function pointer for @ref palDestroyShader().
 *
 * This function has the same semantics and rules as palDestroyShader().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyShaderFn)(PalShader* shader);

/**
 * @typedef QueryMeshShaderCapabilitiesFn
 * @brief Function pointer for @ref palQueryMeshShaderCapabilities().
 *
 * This function has the same semantics and rules as palQueryMeshShaderCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* QueryMeshShaderCapabilitiesFn)(
    PalDevice* device,
    PalMeshShaderCapabilities* caps);

/* =========================================================================
 * Sync
 * ========================================================================= */

/**
 * @typedef CreateFenceFn
 * @brief Function pointer for @ref palCreateFence().
 *
 * This function has the same semantics and rules as palCreateFence().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateFenceFn)(
    PalDevice* device,
    PalBool signaled,
    PalFence** fence);

/**
 * @typedef DestroyFenceFn
 * @brief Function pointer for @ref palDestroyFence().
 *
 * This function has the same semantics and rules as palDestroyFence().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyFenceFn)(PalFence* fence);

/**
 * @typedef WaitFenceFn
 * @brief Function pointer for @ref palWaitFence().
 *
 * This function has the same semantics and rules as palWaitFence().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* WaitFenceFn)(
    PalFence* fence,
    uint64_t timeout);

/**
 * @typedef ResetFenceFn
 * @brief Function pointer for @ref palResetFence().
 *
 * This function has the same semantics and rules as palResetFence().
 *
 * Additional rules:
 * - Must validate that `PAL_ADAPTER_FEATURE_FENCE_RESET` is enabled on the device.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* ResetFenceFn)(PalFence* fence);

/**
 * @typedef IsFenceSignaledFn
 * @brief Function pointer for @ref palIsFenceSignaled().
 *
 * This function has the same semantics and rules as palIsFenceSignaled().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalBool(PAL_CALL* IsFenceSignaledFn)(PalFence* fence);

/**
 * @typedef CreateSemaphoreFn
 * @brief Function pointer for @ref palCreateSemaphore().
 *
 * This function has the same semantics and rules as palCreateSemaphore().
 *
 * Additional rules:
 * - Must validate PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE when enableTimeline
 *   is PAL_TRUE.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateSemaphoreFn)(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** semaphore);

/**
 * @typedef DestroySemaphoreFn
 * @brief Function pointer for @ref palDestroySemaphore().
 *
 * This function has the same semantics and rules as palDestroySemaphore().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroySemaphoreFn)(PalSemaphore* semaphore);

/**
 * @typedef WaitSemaphoreFn
 * @brief Function pointer for @ref palWaitSemaphore().
 *
 * This function has the same semantics and rules as palWaitSemaphore().
 *
 * Additional rules:
 * - Must validate that semaphore is a timeline semaphore.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* WaitSemaphoreFn)(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout);

/**
 * @typedef SignalSemaphoreFn
 * @brief Function pointer for @ref palSignalSemaphore().
 *
 * This function has the same semantics and rules as palSignalSemaphore().
 *
 * Additional rules:
 * - `queue` may be `nullptr` (for host-side signaling) or non-null (for queue-side signaling).
 *   If `queue` is non-null, the backend must validate that `queue` belongs to the same device
 *   as `semaphore`.
 * - Must validate that `semaphore` is a timeline semaphore and that
 *   `PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE` is enabled on the device.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* SignalSemaphoreFn)(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value);

/**
 * @typedef GetSemaphoreValueFn
 * @brief Function pointer for @ref palGetSemaphoreValue().
 *
 * This function has the same semantics and rules as palGetSemaphoreValue().
 *
 * Additional rules:
 * - Must validate that `semaphore` is a timeline semaphore.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* GetSemaphoreValueFn)(
    PalSemaphore* semaphore,
    uint64_t* value);

/* =========================================================================
 * Command Buffer
 * ========================================================================= */

/**
 * @typedef CreateCommandPoolFn
 * @brief Function pointer for @ref palCreateCommandPool().
 *
 * This function has the same semantics and rules as palCreateCommandPool().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateCommandPoolFn)(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** pool);

/**
 * @typedef DestroyCommandPoolFn
 * @brief Function pointer for @ref palDestroyCommandPool().
 *
 * This function has the same semantics and rules as palDestroyCommandPool().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyCommandPoolFn)(PalCommandPool* pool);

/**
 * @typedef AllocateCommandBufferFn
 * @brief Function pointer for @ref palAllocateCommandBuffer().
 *
 * This function has the same semantics and rules as palAllocateCommandBuffer().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* AllocateCommandBufferFn)(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** cmdBuffer);

/**
 * @typedef FreeCommandBufferFn
 * @brief Function pointer for @ref palFreeCommandBuffer().
 *
 * This function has the same semantics and rules as palFreeCommandBuffer().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* FreeCommandBufferFn)(PalCommandBuffer* cmdBuffer);

/**
 * @typedef ResetCommandBufferFn
 * @brief Function pointer for @ref palResetCommandBuffer().
 *
 * This function has the same semantics and rules as palResetCommandBuffer().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* ResetCommandBufferFn)(PalCommandBuffer* cmdBuffer);

/**
 * @typedef SubmitCommandBufferFn
 * @brief Function pointer for @ref palSubmitCommandBuffer().
 *
 * This function has the same semantics and rules as palSubmitCommandBuffer().
 *
 * Additional rules:
 * - Must validate `info` wait/signal semaphores, fence, and command buffer state.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* SubmitCommandBufferFn)(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info);

/* =========================================================================
 * Commands
 * ========================================================================= */

/**
 * @typedef CmdBeginFn
 * @brief Function pointer for @ref palCmdBegin().
 *
 * This function has the same semantics and rules as palCmdBegin().
 *
 * Additional rules:
 * - `info` may be `nullptr` for primary command buffers.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CmdBeginFn)(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info);

/**
 * @typedef CmdEndFn
 * @brief Function pointer for @ref palCmdEnd().
 *
 * This function has the same semantics and rules as palCmdEnd().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CmdEndFn)(PalCommandBuffer* cmdBuffer);

/**
 * @typedef CmdExecuteCommandBufferFn
 * @brief Function pointer for @ref palCmdExecuteCommandBuffer().
 *
 * This function has the same semantics and rules as palCmdExecuteCommandBuffer().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdExecuteCommandBufferFn)(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer);

/**
 * @typedef CmdSetFragmentShadingRateFn
 * @brief Function pointer for @ref palCmdSetFragmentShadingRate().
 *
 * This function has the same semantics and rules as palCmdSetFragmentShadingRate().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdSetFragmentShadingRateFn)(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state);

/**
 * @typedef CmdDrawMeshTasksFn
 * @brief Function pointer for @ref palCmdDrawMeshTasks().
 *
 * This function has the same semantics and rules as palCmdDrawMeshTasks().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDrawMeshTasksFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ);

/**
 * @typedef CmdDrawMeshTasksIndirectFn
 * @brief Function pointer for @ref palCmdDrawMeshTasksIndirect().
 *
 * This function has the same semantics and rules as palCmdDrawMeshTasksIndirect().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDrawMeshTasksIndirectFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount);

/**
 * @typedef CmdDrawMeshTasksIndirectCountFn
 * @brief Function pointer for @ref palCmdDrawMeshTasksIndirectCount().
 *
 * This function has the same semantics and rules as palCmdDrawMeshTasksIndirectCount().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDrawMeshTasksIndirectCountFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount);

/**
 * @typedef CmdBuildAccelerationStructureFn
 * @brief Function pointer for @ref palCmdBuildAccelerationStructure().
 *
 * This function has the same semantics and rules as palCmdBuildAccelerationStructure().
 *
 * Additional rules:
 * - When `info->buildMode` is `PAL_ACCELERATION_STRUCTURE_BUILD_MODE_UPDATE`,
 *   `info->src` must have been initially built with
 *   `PAL_ACCELERATION_STRUCTURE_BUILD_HINT_ALLOW_UPDATE`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdBuildAccelerationStructureFn)(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info);

/**
 * @typedef CmdBeginRenderingFn
 * @brief Function pointer for @ref palCmdBeginRendering().
 *
 * This function has the same semantics and rules as palCmdBeginRendering().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdBeginRenderingFn)(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info);

/**
 * @typedef CmdEndRenderingFn
 * @brief Function pointer for @ref palCmdEndRendering().
 *
 * This function has the same semantics and rules as palCmdEndRendering().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdEndRenderingFn)(PalCommandBuffer* cmdBuffer);

/**
 * @typedef CmdCopyBufferFn
 * @brief Function pointer for @ref palCmdCopyBuffer().
 *
 * This function has the same semantics and rules as palCmdCopyBuffer().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdCopyBufferFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo);

/**
 * @typedef CmdCopyBufferToImageFn
 * @brief Function pointer for @ref palCmdCopyBufferToImage().
 *
 * This function has the same semantics and rules as palCmdCopyBufferToImage().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdCopyBufferToImageFn)(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo);

/**
 * @typedef CmdCopyImageFn
 * @brief Function pointer for @ref palCmdCopyImage().
 *
 * This function has the same semantics and rules as palCmdCopyImage().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdCopyImageFn)(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo);

/**
 * @typedef CmdCopyImageToBufferFn
 * @brief Function pointer for @ref palCmdCopyImageToBuffer().
 *
 * This function has the same semantics and rules as palCmdCopyImageToBuffer().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdCopyImageToBufferFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo);

/**
 * @typedef CmdBindPipelineFn
 * @brief Function pointer for @ref palCmdBindPipeline().
 *
 * This function has the same semantics and rules as palCmdBindPipeline().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdBindPipelineFn)(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline);

/**
 * @typedef CmdSetViewportFn
 * @brief Function pointer for @ref palCmdSetViewport().
 *
 * This function has the same semantics and rules as palCmdSetViewport().
 *
 * Additional rules:
 * - `viewports` may be `nullptr` when `count` is `0`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdSetViewportFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports);

/**
 * @typedef CmdSetScissorsFn
 * @brief Function pointer for @ref palCmdSetScissors().
 *
 * This function has the same semantics and rules as palCmdSetScissors().
 *
 * Additional rules:
 * - `scissors` may be `nullptr` when `count` is `0`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdSetScissorsFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors);

/**
 * @typedef CmdBindVertexBuffersFn
 * @brief Function pointer for @ref palCmdBindVertexBuffers().
 *
 * This function has the same semantics and rules as palCmdBindVertexBuffers().
 *
 * Additional rules:
 * - `buffers` and `offsets` may be `nullptr` when `count` is `0`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdBindVertexBuffersFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets);

/**
 * @typedef CmdBindIndexBufferFn
 * @brief Function pointer for @ref palCmdBindIndexBuffer().
 *
 * This function has the same semantics and rules as palCmdBindIndexBuffer().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdBindIndexBufferFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type);

/**
 * @typedef CmdDrawFn
 * @brief Function pointer for @ref palCmdDraw().
 *
 * This function has the same semantics and rules as palCmdDraw().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDrawFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance);

/**
 * @typedef CmdDrawIndirectFn
 * @brief Function pointer for @ref palCmdDrawIndirect().
 *
 * This function has the same semantics and rules as palCmdDrawIndirect().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDrawIndirectFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count);

/**
 * @typedef CmdDrawIndirectCountFn
 * @brief Function pointer for @ref palCmdDrawIndirectCount().
 *
 * This function has the same semantics and rules as palCmdDrawIndirectCount().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDrawIndirectCountFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount);

/**
 * @typedef CmdDrawIndexedFn
 * @brief Function pointer for @ref palCmdDrawIndexed().
 *
 * This function has the same semantics and rules as palCmdDrawIndexed().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDrawIndexedFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance);

/**
 * @typedef CmdDrawIndexedIndirectFn
 * @brief Function pointer for @ref palCmdDrawIndexedIndirect().
 *
 * This function has the same semantics and rules as palCmdDrawIndexedIndirect().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDrawIndexedIndirectFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count);

/**
 * @typedef CmdDrawIndexedIndirectCountFn
 * @brief Function pointer for @ref palCmdDrawIndexedIndirectCount().
 *
 * This function has the same semantics and rules as palCmdDrawIndexedIndirectCount().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDrawIndexedIndirectCountFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount);

/**
 * @typedef CmdAccelerationStructureBarrierFn
 * @brief Function pointer for @ref palCmdAccelerationStructureBarrier().
 *
 * This function has the same semantics and rules as palCmdAccelerationStructureBarrier().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdAccelerationStructureBarrierFn)(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info);

/**
 * @typedef CmdImageBarrierFn
 * @brief Function pointer for @ref palCmdImageBarrier().
 *
 * This function has the same semantics and rules as palCmdImageBarrier().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdImageBarrierFn)(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info);

/**
 * @typedef CmdBufferBarrierFn
 * @brief Function pointer for @ref palCmdBufferBarrier().
 *
 * This function has the same semantics and rules as palCmdBufferBarrier().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdBufferBarrierFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info);

/**
 * @typedef CmdDispatchFn
 * @brief Function pointer for @ref palCmdDispatch().
 *
 * This function has the same semantics and rules as palCmdDispatch().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDispatchFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ);

/**
 * @typedef CmdDispatchBaseFn
 * @brief Function pointer for @ref palCmdDispatchBase().
 *
 * This function has the same semantics and rules as palCmdDispatchBase().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDispatchBaseFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t baseGroupX,
    uint32_t baseGroupY,
    uint32_t baseGroupZ,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ);

/**
 * @typedef CmdDispatchIndirectFn
 * @brief Function pointer for @ref palCmdDispatchIndirect().
 *
 * This function has the same semantics and rules as palCmdDispatchIndirect().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdDispatchIndirectFn)(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer);

/**
 * @typedef CmdTraceRaysFn
 * @brief Function pointer for @ref palCmdTraceRays().
 *
 * This function has the same semantics and rules as palCmdTraceRays().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdTraceRaysFn)(
    PalCommandBuffer* cmdBuffer,
    PalShaderBindingTable* sbt,
    uint32_t raygenIndex,
    uint32_t width,
    uint32_t height,
    uint32_t depth);

/**
 * @typedef CmdTraceRaysIndirectFn
 * @brief Function pointer for @ref palCmdTraceRaysIndirect().
 *
 * This function has the same semantics and rules as palCmdTraceRaysIndirect().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdTraceRaysIndirectFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t raygenIndex,
    PalShaderBindingTable* sbt,
    PalBuffer* buffer);

/**
 * @typedef CmdBindDescriptorSetFn
 * @brief Function pointer for @ref palCmdBindDescriptorSet().
 *
 * This function has the same semantics and rules as palCmdBindDescriptorSet().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdBindDescriptorSetFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set);

/**
 * @typedef CmdPushConstantsFn
 * @brief Function pointer for @ref palCmdPushConstants().
 *
 * This function has the same semantics and rules as palCmdPushConstants().
 *
 * Additional rules:
 * - `value` may be `nullptr` when `size` is `0`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdPushConstantsFn)(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value);

/**
 * @typedef CmdSetCullModeFn
 * @brief Function pointer for @ref palCmdSetCullMode().
 *
 * This function has the same semantics and rules as palCmdSetCullMode().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdSetCullModeFn)(
    PalCommandBuffer* cmdBuffer,
    PalCullMode cullMode);

/**
 * @typedef CmdSetFrontFaceFn
 * @brief Function pointer for @ref palCmdSetFrontFace().
 *
 * This function has the same semantics and rules as palCmdSetFrontFace().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdSetFrontFaceFn)(
    PalCommandBuffer* cmdBuffer,
    PalFrontFace frontFace);

/**
 * @typedef CmdSetPrimitiveTopologyFn
 * @brief Function pointer for @ref palCmdSetPrimitiveTopology().
 *
 * This function has the same semantics and rules as palCmdSetPrimitiveTopology().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdSetPrimitiveTopologyFn)(
    PalCommandBuffer* cmdBuffer,
    PalPrimitiveTopology topology);

/**
 * @typedef CmdSetDepthTestEnableFn
 * @brief Function pointer for @ref palCmdSetDepthTestEnable().
 *
 * This function has the same semantics and rules as palCmdSetDepthTestEnable().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdSetDepthTestEnableFn)(
    PalCommandBuffer* cmdBuffer,
    PalBool enable);

/**
 * @typedef CmdSetDepthWriteEnableFn
 * @brief Function pointer for @ref palCmdSetDepthWriteEnable().
 *
 * This function has the same semantics and rules as palCmdSetDepthWriteEnable().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdSetDepthWriteEnableFn)(
    PalCommandBuffer* cmdBuffer,
    PalBool enable);

/**
 * @typedef CmdSetStencilOpFn
 * @brief Function pointer for @ref palCmdSetStencilOp().
 *
 * This function has the same semantics and rules as palCmdSetStencilOp().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdSetStencilOpFn)(
    PalCommandBuffer* cmdBuffer,
    PalStencilFaceFlags faceMask,
    PalStencilOp failOp,
    PalStencilOp passOp,
    PalStencilOp depthFailOp,
    PalCompareOp compareOp);

/* =========================================================================
 * Buffer
 * ========================================================================= */

/**
 * @typedef CreateBufferFn
 * @brief Function pointer for @ref palCreateBuffer().
 *
 * This function has the same semantics and rules as palCreateBuffer().
 *
 * Additional rules:
 * - Must validate `info->usages` and `info->memoryUsage` compatibility against
 *   device capabilities.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateBufferFn)(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** buffer);

/**
 * @typedef DestroyBufferFn
 * @brief Function pointer for @ref palDestroyBuffer().
 *
 * This function has the same semantics and rules as palDestroyBuffer().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyBufferFn)(PalBuffer* buffer);

/**
 * @typedef GetBufferMemoryRequirementsFn
 * @brief Function pointer for @ref palGetBufferMemoryRequirements().
 *
 * This function has the same semantics and rules as palGetBufferMemoryRequirements().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* GetBufferMemoryRequirementsFn)(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements);

/**
 * @typedef BindBufferMemoryFn
 * @brief Function pointer for @ref palBindBufferMemory().
 *
 * This function has the same semantics and rules as palBindBufferMemory().
 *
 * Additional rules:
 * - Must validate `offset` alignment, memory bounds, unbound state, and
 *   `memoryMask` compatibility with `buffer`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* BindBufferMemoryFn)(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset);

/**
 * @typedef MapBufferFn
 * @brief Function pointer for @ref palMapBuffer().
 *
 * This function has the same semantics and rules as palMapBuffer().
 *
 * Additional rules:
 * - Must validate that `buffer` has bound CPU-accessible memory, is not already
 *   mapped, and `offset` and `size` are within `buffer` bounds.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* MapBufferFn)(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr);

/**
 * @typedef UnmapBufferFn
 * @brief Function pointer for @ref palUnmapBuffer().
 *
 * This function has the same semantics and rules as palUnmapBuffer().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* UnmapBufferFn)(PalBuffer* buffer);

/**
 * @typedef GetBufferDeviceAddressFn
 * @brief Function pointer for @ref palGetBufferDeviceAddress().
 *
 * This function has the same semantics and rules as palGetBufferDeviceAddress().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalDeviceAddress(PAL_CALL* GetBufferDeviceAddressFn)(PalBuffer* buffer);

/* =========================================================================
 * Descriptor
 * ========================================================================= */

/**
 * @typedef CreateDescriptorSetLayoutFn
 * @brief Function pointer for @ref palCreateDescriptorSetLayout().
 *
 * This function has the same semantics and rules as palCreateDescriptorSetLayout().
 *
 * Additional rules:
 * - Must validate `info` bindings and `PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING`
 *   when indexing flags are used.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateDescriptorSetLayoutFn)(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** layout);

/**
 * @typedef DestroyDescriptorSetLayoutFn
 * @brief Function pointer for @ref palDestroyDescriptorSetLayout().
 *
 * This function has the same semantics and rules as palDestroyDescriptorSetLayout().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyDescriptorSetLayoutFn)(PalDescriptorSetLayout* layout);

/**
 * @typedef CreateDescriptorPoolFn
 * @brief Function pointer for @ref palCreateDescriptorPool().
 *
 * This function has the same semantics and rules as palCreateDescriptorPool().
 *
 * Additional rules:
 * - Must validate `info` pool sizes and `PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING`
 *   when indexing flags are used.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateDescriptorPoolFn)(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** pool);

/**
 * @typedef DestroyDescriptorPoolFn
 * @brief Function pointer for @ref palDestroyDescriptorPool().
 *
 * This function has the same semantics and rules as palDestroyDescriptorPool().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyDescriptorPoolFn)(PalDescriptorPool* pool);

/**
 * @typedef ResetDescriptorPoolFn
 * @brief Function pointer for @ref palResetDescriptorPool().
 *
 * This function has the same semantics and rules as palResetDescriptorPool().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* ResetDescriptorPoolFn)(PalDescriptorPool* pool);

/**
 * @typedef AllocateDescriptorSetFn
 * @brief Function pointer for @ref palAllocateDescriptorSet().
 *
 * This function has the same semantics and rules as palAllocateDescriptorSet().
 *
 * Additional rules:
 * - Must validate that `pool` and `layout` match on descriptor indexing flags
 *   and `pool` has remaining capacity.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* AllocateDescriptorSetFn)(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** set);

/**
 * @typedef UpdateDescriptorSetFn
 * @brief Function pointer for @ref palUpdateDescriptorSet().
 *
 * This function has the same semantics and rules as palUpdateDescriptorSet().
 *
 * Additional rules:
 * - Must validate `infos` write entries against their target descriptor sets.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* UpdateDescriptorSetFn)(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos);

/**
 * @typedef QueryDescriptorIndexingCapabilitiesFn
 * @brief Function pointer for @ref palQueryDescriptorIndexingCapabilities().
 *
 * This function has the same semantics and rules as palQueryDescriptorIndexingCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* QueryDescriptorIndexingCapabilitiesFn)(
    PalDevice* device,
    PalDescriptorIndexingCapabilities* caps);

/* =========================================================================
 * Pipeline
 * ========================================================================= */

/**
 * @typedef CreatePipelineLayoutFn
 * @brief Function pointer for @ref palCreatePipelineLayout().
 *
 * This function has the same semantics and rules as palCreatePipelineLayout().
 *
 * Additional rules:
 * - Must validate `info` set layouts and push constant ranges against device limits.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreatePipelineLayoutFn)(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** layout);

/**
 * @typedef DestroyPipelineLayoutFn
 * @brief Function pointer for @ref palDestroyPipelineLayout().
 *
 * This function has the same semantics and rules as palDestroyPipelineLayout().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyPipelineLayoutFn)(PalPipelineLayout* layout);

/**
 * @typedef CreateGraphicsPipelineFn
 * @brief Function pointer for @ref palCreateGraphicsPipeline().
 *
 * This function has the same semantics and rules as palCreateGraphicsPipeline().
 *
 * Additional rules:
 * - Must validate `info` state pointers, shader stage uniqueness, layout
 *   compatibility, and enabled adapter features.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateGraphicsPipelineFn)(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** pipeline);

/**
 * @typedef CreateComputePipelineFn
 * @brief Function pointer for @ref palCreateComputePipeline().
 *
 * This function has the same semantics and rules as palCreateComputePipeline().
 *
 * Additional rules:
 * - Must validate `info->computeShader` stage and layout compatibility.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateComputePipelineFn)(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** pipeline);

/**
 * @typedef CreateRayTracingPipelineFn
 * @brief Function pointer for @ref palCreateRayTracingPipeline().
 *
 * This function has the same semantics and rules as palCreateRayTracingPipeline().
 *
 * Additional rules:
 * - Must validate `info` shaders, group ordering, recursion depth limits,
 *   and `PAL_ADAPTER_FEATURE_RAY_TRACING`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateRayTracingPipelineFn)(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** pipeline);

/**
 * @typedef DestroyPipelineFn
 * @brief Function pointer for @ref palDestroyPipeline().
 *
 * This function has the same semantics and rules as palDestroyPipeline().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyPipelineFn)(PalPipeline* pipeline);

/**
 * @typedef QueryMultiViewCapabilitiesFn
 * @brief Function pointer for @ref palQueryMultiViewCapabilities().
 *
 * This function has the same semantics and rules as palQueryMultiViewCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* QueryMultiViewCapabilitiesFn)(
    PalDevice* device,
    PalMultiViewCapabilities* caps);

/**
 * @typedef QueryMultiViewportCapabilitiesFn
 * @brief Function pointer for @ref palQueryMultiViewportCapabilities().
 *
 * This function has the same semantics and rules as palQueryMultiViewportCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* QueryMultiViewportCapabilitiesFn)(
    PalDevice* device,
    PalMultiViewportCapabilities* caps);

/**
 * @typedef QueryRayTracingCapabilitiesFn
 * @brief Function pointer for @ref palQueryRayTracingCapabilities().
 *
 * This function has the same semantics and rules as palQueryRayTracingCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* QueryRayTracingCapabilitiesFn)(
    PalDevice* device,
    PalRayTracingCapabilities* caps);

/**
 * @typedef QueryDepthStencilCapabilitiesFn
 * @brief Function pointer for @ref palQueryDepthStencilCapabilities().
 *
 * This function has the same semantics and rules as palQueryDepthStencilCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* QueryDepthStencilCapabilitiesFn)(
    PalDevice* device,
    PalDepthStencilCapabilities* caps);

/**
 * @typedef QueryFragmentShadingRateCapabilitiesFn
 * @brief Function pointer for @ref palQueryFragmentShadingRateCapabilities().
 *
 * This function has the same semantics and rules as palQueryFragmentShadingRateCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* QueryFragmentShadingRateCapabilitiesFn)(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps);

/* =========================================================================
 * Acceleration Structure
 * ========================================================================= */

/**
 * @typedef CreateAccelerationStructureFn
 * @brief Function pointer for @ref palCreateAccelerationstructure().
 *
 * This function has the same semantics and rules as palCreateAccelerationstructure().
 *
 * Additional rules:
 * - Must validate `info` parameters, buffer bounds, and `PAL_ADAPTER_FEATURE_RAY_TRACING`.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateAccelerationStructureFn)(
    PalDevice* device,
    const PalAccelerationStructureCreateInfo* info,
    PalAccelerationStructure** as);

/**
 * @typedef DestroyAccelerationStructureFn
 * @brief Function pointer for @ref palDestroyAccelerationStructure().
 *
 * This function has the same semantics and rules as palDestroyAccelerationStructure().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyAccelerationStructureFn)(PalAccelerationStructure* as);

/**
 * @typedef GetAccelerationStructureBuildSizeFn
 * @brief Function pointer for @ref palGetAccelerationStructureBuildSize().
 *
 * This function has the same semantics and rules as palGetAccelerationStructureBuildSize().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* GetAccelerationStructureBuildSizeFn)(
    PalDevice* device,
    const PalAccelerationStructureBuildInfo* info,
    PalAccelerationStructureBuildSize* size);

/**
 * @typedef ComputeInstanceStagingSizeFn
 * @brief Function pointer for @ref palComputeInstanceStagingSize().
 *
 * This function has the same semantics and rules as palComputeInstanceStagingSize().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* ComputeInstanceStagingSizeFn)(
    PalDevice* device,
    uint32_t instanceCount,
    size_t* size);

/**
 * @typedef WriteInstanceStagingFn
 * @brief Function pointer for @ref palWriteInstanceStaging().
 *
 * This function has the same semantics and rules as palWriteInstanceStaging().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* WriteInstanceStagingFn)(
    PalDevice* device,
    uint32_t instanceCount,
    const PalAccelerationStructureInstance* instances,
    void* ptr);

/* =========================================================================
 * Shader Binding Table
 * ========================================================================= */

/**
 * @typedef CreateShaderBindingTableFn
 * @brief Function pointer for @ref palCreateShaderBindingTable().
 *
 * This function has the same semantics and rules as palCreateShaderBindingTable().
 *
 * Additional rules:
 * - Must validate `info->recordCount` and each record's `localDataSize` against
 *   `info->rayTracingPipeline` shader group limits.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateShaderBindingTableFn)(
    PalDevice* device,
    const PalShaderBindingTableCreateInfo* info,
    PalShaderBindingTable** sbt);

/**
 * @typedef DestroyShaderBindingTableFn
 * @brief Function pointer for @ref palDestroyShaderBindingTable().
 *
 * This function has the same semantics and rules as palDestroyShaderBindingTable().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroyShaderBindingTableFn)(PalShaderBindingTable* sbt);

/**
 * @typedef UpdateShaderBindingTableFn
 * @brief Function pointer for @ref palUpdateShaderBindingTable().
 *
 * This function has the same semantics and rules as palUpdateShaderBindingTable().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* UpdateShaderBindingTableFn)(
    PalShaderBindingTable* sbt,
    uint32_t count,
    const PalShaderBindingTableRecordInfo* infos);

/* =========================================================================
 * Surface
 * ========================================================================= */

/**
 * @typedef CreateSurfaceFn
 * @brief Function pointer for @ref palCreateSurface().
 *
 * This function has the same semantics and rules as palCreateSurface().
 *
 * Additional rules:
 * - Must validate `window`, `windowInstance`, and `instanceType` against the
 *   backend's native windowing integration.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateSurfaceFn)(
    PalDevice* device,
    void* window,
    void* windowInstance,
    PalWindowInstanceType instanceType,
    PalSurface** surface);

/**
 * @typedef DestroySurfaceFn
 * @brief Function pointer for @ref palDestroySurface().
 *
 * This function has the same semantics and rules as palDestroySurface().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroySurfaceFn)(PalSurface* surface);

/**
 * @typedef GetSurfaceCapabilitiesFn
 * @brief Function pointer for @ref palGetSurfaceCapabilities().
 *
 * This function has the same semantics and rules as palGetSurfaceCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* GetSurfaceCapabilitiesFn)(
    PalDevice* device,
    PalSurface* surface,
    PalSurfaceCapabilities* caps);

/* =========================================================================
 * Swapchain
 * ========================================================================= */

/**
 * @typedef CreateSwapchainFn
 * @brief Function pointer for @ref palCreateSwapchain().
 *
 * This function has the same semantics and rules as palCreateSwapchain().
 *
 * Additional rules:
 * - Must validate `queue` presentation support for `surface`, and validate
 *   `info` image count, dimensions, format, present mode, and composite alpha
 *   against `surface` capabilities.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* CreateSwapchainFn)(
    PalDevice* device,
    PalQueue* queue,
    PalSurface* surface,
    const PalSwapchainCreateInfo* info,
    PalSwapchain** swapchain);

/**
 * @typedef DestroySwapchainFn
 * @brief Function pointer for @ref palDestroySwapchain().
 *
 * This function has the same semantics and rules as palDestroySwapchain().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* DestroySwapchainFn)(PalSwapchain* swapchain);

/**
 * @typedef GetSwapchainImageFn
 * @brief Function pointer for @ref palGetSwapchainImage().
 *
 * This function has the same semantics and rules as palGetSwapchainImage().
 *
 * Additional rules:
 * - Must return `nullptr` when `index` is out of range (`>= imageCount`).
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalImage*(PAL_CALL* GetSwapchainImageFn)(
    PalSwapchain* swapchain,
    uint32_t index);

/**
 * @typedef GetNextSwapchainImageFn
 * @brief Function pointer for @ref palGetNextSwapchainImage().
 *
 * This function has the same semantics and rules as palGetNextSwapchainImage().
 *
 * Additional rules:
 * - At least one of `info->signalSemaphore` or `info->fence` must not be `nullptr`,
 *   and `info->signalSemaphore` must be a binary semaphore.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* GetNextSwapchainImageFn)(
    PalSwapchain* swapchain,
    const PalSwapchainNextImageInfo* info,
    uint32_t* imageIndex);

/**
 * @typedef PresentSwapchainFn
 * @brief Function pointer for @ref palPresentSwapchain().
 *
 * This function has the same semantics and rules as palPresentSwapchain().
 *
 * Additional rules:
 * - `waitSemaphore` may be `nullptr`.
 * - Must validate `imageIndex` is within bounds and currently acquired.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* PresentSwapchainFn)(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore);

/**
 * @typedef ResizeSwapchainFn
 * @brief Function pointer for @ref palResizeSwapchain().
 *
 * This function has the same semantics and rules as palResizeSwapchain().
 *
 * Additional rules:
 * - Must validate `newWidth` and `newHeight` against `surface` capabilities.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* ResizeSwapchainFn)(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight);

/**
 * @struct PalGraphicsBackendVtable1
 * @brief Function table for graphics backend vtable version 1.
 *
 * Every backend implementing vtable version 1 must implement every required
 * function declared here. A function that says it has the same semantics and
 * rules as a public `pal*` function has only the backend requirements:
 *
 * - Non-null required pointers, non-zero required sizes/counts, and enum
 *   bounds (`< *_COUNT`) are validated by PAL before reaching the backend.
 *   Do not re-validate them unless explicitly noted.
 * - The backend must validate anything that depends on native driver state,
 *   object state, hardware capabilities, or cross-parameter rules.
 * 
 * Required implementations:
 * - enumerateAdapters
 * - getAdapterInfo
 * - getAdapterCapabilities
 * - getAdapterFeatures
 * - getHighestSupportedShaderTarget
 * - createDevice
 * - destroyDevice
 * - getDeviceLostReason
 * - allocateMemory
 * - freeMemory
 * - createQueue
 * - destroyQueue
 * - waitQueue
 * - canQueuePresent
 * - enumerateFormats
 * - isFormatSupported
 * - queryFormatImageUsages
 * - queryFormatSampleCount
 * - createImage
 * - destroyImage
 * - getImageInfo
 * - getImageMemoryRequirements
 * - bindImageMemory
 * - createImageView
 * - destroyImageView
 * - createSampler
 * - destroySampler
 * - createShader
 * - destroyShader
 * - createFence
 * - destroyFence
 * - waitFence
 * - isFenceSignaled
 * - createSemaphore
 * - destroySemaphore
 * - createCommandPool
 * - destroyCommandPool
 * - allocateCommandBuffer
 * - freeCommandBuffer
 * - submitCommandBuffer
 * - resetCommandBuffer
 * - cmdBegin
 * - cmdEnd
 * - cmdExecuteCommandBuffer
 * - cmdBeginRendering
 * - cmdEndRendering
 * - cmdCopyBuffer
 * - cmdCopyBufferToImage
 * - cmdCopyImage
 * - cmdCopyImageToBuffer
 * - cmdBindPipeline
 * - cmdSetViewport
 * - cmdSetScissors
 * - cmdBindVertexBuffers
 * - cmdBindIndexBuffer
 * - cmdDraw
 * - cmdDrawIndexed
 * - cmdImageBarrier
 * - cmdBufferBarrier
 * - cmdDispatch
 * - cmdBindDescriptorSet
 * - cmdPushConstants
 * - createBuffer
 * - destroyBuffer
 * - getBufferMemoryRequirements
 * - computeImageStagingRequirements
 * - writeImageStaging
 * - bindBufferMemory
 * - mapBuffer
 * - unmapBuffer
 * - createDescriptorSetLayout
 * - destroyDescriptorSetLayout
 * - createDescriptorPool
 * - destroyDescriptorPool
 * - resetDescriptorPool
 * - allocateDescriptorSet
 * - updateDescriptorSet
 * - createPipelineLayout
 * - destroyPipelineLayout
 * - createGraphicsPipeline
 * - createComputePipeline
 * - destroyPipeline
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalGraphicsBackendVtable1 {
    EnumerateAdaptersFn enumerateAdapters;
    GetAdapterInfoFn getAdapterInfo;
    GetAdapterCapabilitiesFn getAdapterCapabilities;
    GetAdapterFeaturesFn getAdapterFeatures;
    GetHighestSupportedShaderTargetFn getHighestSupportedShaderTarget;
    CreateDeviceFn createDevice;
    DestroyDeviceFn destroyDevice;
    GetDeviceLostReasonFn getDeviceLostReason;

    AllocateMemoryFn allocateMemory;
    FreeMemoryFn freeMemory;
    CreateQueueFn createQueue;
    DestroyQueueFn destroyQueue;
    WaitQueueFn waitQueue;
    CanQueuePresentFn canQueuePresent;
    EnumerateFormatsFn enumerateFormats;
    IsFormatSupportedFn isFormatSupported;
    QueryFormatImageUsagesFn queryFormatImageUsages;
    QueryFormatSampleCountFn queryFormatSampleCount;

    CreateImageFn createImage;
    DestroyImageFn destroyImage;
    GetImageInfoFn getImageInfo;
    GetImageMemoryRequirementsFn getImageMemoryRequirements;
    BindImageMemoryFn bindImageMemory;
    ComputeImageStagingRequirementsFn computeImageStagingRequirements;
    WriteImageStagingFn writeImageStaging;
    CreateImageViewFn createImageView;
    DestroyImageViewFn destroyImageView;
    CreateSamplerFn createSampler;
    DestroySamplerFn destroySampler;
    QuerySamplerAnisotropyCapabilitiesFn querySamplerAnisotropyCapabilities;
    CreateShaderFn createShader;
    DestroyShaderFn destroyShader;
    QueryMeshShaderCapabilitiesFn queryMeshShaderCapabilities;

    CreateFenceFn createFence;
    DestroyFenceFn destroyFence;
    WaitFenceFn waitFence;
    ResetFenceFn resetFence;
    IsFenceSignaledFn isFenceSignaled;
    CreateSemaphoreFn createSemaphore;
    DestroySemaphoreFn destroySemaphore;
    WaitSemaphoreFn waitSemaphore;
    SignalSemaphoreFn signalSemaphore;
    GetSemaphoreValueFn getSemaphoreValue;
    CreateCommandPoolFn createCommandPool;
    DestroyCommandPoolFn destroyCommandPool;
    AllocateCommandBufferFn allocateCommandBuffer;
    FreeCommandBufferFn freeCommandBuffer;
    ResetCommandBufferFn resetCommandBuffer;
    SubmitCommandBufferFn submitCommandBuffer;

    CmdBeginFn cmdBegin;
    CmdEndFn cmdEnd;
    CmdExecuteCommandBufferFn cmdExecuteCommandBuffer;
    CmdSetFragmentShadingRateFn cmdSetFragmentShadingRate;
    CmdDrawMeshTasksFn cmdDrawMeshTasks;
    CmdDrawMeshTasksIndirectFn cmdDrawMeshTasksIndirect;
    CmdDrawMeshTasksIndirectCountFn cmdDrawMeshTasksIndirectCount;
    CmdBuildAccelerationStructureFn cmdBuildAccelerationStructure;
    CmdBeginRenderingFn cmdBeginRendering;
    CmdEndRenderingFn cmdEndRendering;
    CmdCopyBufferFn cmdCopyBuffer;
    CmdCopyBufferToImageFn cmdCopyBufferToImage;
    CmdCopyImageFn cmdCopyImage;
    CmdCopyImageToBufferFn cmdCopyImageToBuffer;
    CmdBindPipelineFn cmdBindPipeline;
    CmdSetViewportFn cmdSetViewport;
    CmdSetScissorsFn cmdSetScissors;
    CmdBindVertexBuffersFn cmdBindVertexBuffers;
    CmdBindIndexBufferFn cmdBindIndexBuffer;
    CmdDrawFn cmdDraw;
    CmdDrawIndirectFn cmdDrawIndirect;
    CmdDrawIndirectCountFn cmdDrawIndirectCount;
    CmdDrawIndexedFn cmdDrawIndexed;
    CmdDrawIndexedIndirectFn cmdDrawIndexedIndirect;
    CmdDrawIndexedIndirectCountFn cmdDrawIndexedIndirectCount;
    CmdAccelerationStructureBarrierFn cmdAccelerationStructureBarrier;
    CmdImageBarrierFn cmdImageBarrier;
    CmdBufferBarrierFn cmdBufferBarrier;
    CmdDispatchFn cmdDispatch;
    CmdDispatchBaseFn cmdDispatchBase;
    CmdDispatchIndirectFn cmdDispatchIndirect;
    CmdTraceRaysFn cmdTraceRays;
    CmdTraceRaysIndirectFn cmdTraceRaysIndirect;
    CmdBindDescriptorSetFn cmdBindDescriptorSet;
    CmdPushConstantsFn cmdPushConstants;
    CmdSetCullModeFn cmdSetCullMode;
    CmdSetFrontFaceFn cmdSetFrontFace;
    CmdSetPrimitiveTopologyFn cmdSetPrimitiveTopology;
    CmdSetDepthTestEnableFn cmdSetDepthTestEnable;
    CmdSetDepthWriteEnableFn cmdSetDepthWriteEnable;
    CmdSetStencilOpFn cmdSetStencilOp;

    CreateBufferFn createBuffer;
    DestroyBufferFn destroyBuffer;
    GetBufferMemoryRequirementsFn getBufferMemoryRequirements;
    BindBufferMemoryFn bindBufferMemory;
    MapBufferFn mapBuffer;
    UnmapBufferFn unmapBuffer;
    GetBufferDeviceAddressFn getBufferDeviceAddress;

    CreateDescriptorSetLayoutFn createDescriptorSetLayout;
    DestroyDescriptorSetLayoutFn destroyDescriptorSetLayout;
    CreateDescriptorPoolFn createDescriptorPool;
    DestroyDescriptorPoolFn destroyDescriptorPool;
    ResetDescriptorPoolFn resetDescriptorPool;
    AllocateDescriptorSetFn allocateDescriptorSet;
    UpdateDescriptorSetFn updateDescriptorSet;
    QueryDescriptorIndexingCapabilitiesFn queryDescriptorIndexingCapabilities;
    CreatePipelineLayoutFn createPipelineLayout;
    DestroyPipelineLayoutFn destroyPipelineLayout;
    CreateGraphicsPipelineFn createGraphicsPipeline;
    CreateComputePipelineFn createComputePipeline;
    CreateRayTracingPipelineFn createRayTracingPipeline;
    DestroyPipelineFn destroyPipeline;
    QueryMultiViewCapabilitiesFn queryMultiViewCapabilities;
    QueryMultiViewportCapabilitiesFn queryMultiViewportCapabilities;
    QueryRayTracingCapabilitiesFn queryRayTracingCapabilities;
    QueryDepthStencilCapabilitiesFn queryDepthStencilCapabilities;
    QueryFragmentShadingRateCapabilitiesFn queryFragmentShadingRateCapabilities;

    CreateAccelerationStructureFn createAccelerationstructure;
    DestroyAccelerationStructureFn destroyAccelerationstructure;
    GetAccelerationStructureBuildSizeFn getAccelerationStructureBuildSize;
    ComputeInstanceStagingSizeFn computeInstanceStagingSize;
    WriteInstanceStagingFn writeInstanceStaging;
    CreateShaderBindingTableFn createShaderBindingTable;
    DestroyShaderBindingTableFn destroyShaderBindingTable;
    UpdateShaderBindingTableFn updateShaderBindingTable;

    CreateSurfaceFn createSurface;
    DestroySurfaceFn destroySurface;
    GetSurfaceCapabilitiesFn getSurfaceCapabilities;
    CreateSwapchainFn createSwapchain;
    DestroySwapchainFn destroySwapchain;
    GetSwapchainImageFn getSwapchainImage;
    GetNextSwapchainImageFn getNextSwapchainImage;
    PresentSwapchainFn presentSwapchain;
    ResizeSwapchainFn resizeSwapchain;
} PalGraphicsBackendVtable1;

#endif // PAL_GRAPHICS_VTABLE1_H