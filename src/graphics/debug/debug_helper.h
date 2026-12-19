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

#ifndef DEBUG_HELPER_H
#define DEBUG_HELPER_H

#include "graphics/backend_graphics.h"
#include "pal2/graphics/adapter.h"
#include "pal2/graphics/init.h"
#include "pal2/graphics/pipeline.h"
#include "vuid.h"

typedef enum PipelineBindPoint {
    PIPELINE_BIND_POINT_GRAPHICS,
    PIPELINE_BIND_POINT_COMPUTE,
    PIPELINE_BIND_POINT_RAY_TRACING
} PipelineBindPoint;

typedef enum CommandBufferStateDebug {
    COMMAND_BUFFER_STATE_INITIAL,
    COMMAND_BUFFER_STATE_RECORDING,
    COMMAND_BUFFER_STATE_EXECUTABLE,
    COMMAND_BUFFER_STATE_RESET
} CommandBufferStateDebug;

typedef struct DeviceDebug DeviceDebug;
typedef struct SwapchainDebug SwapchainDebug;

typedef struct InnerObject {
    const GraphicsBackend* backend;
} InnerObject;

/* First member of every object. */
typedef struct ObjectDebug {
    const GraphicsBackend* backend;
    InnerObject* inner;
    struct DeviceDebug* device;
    PalNativeHandleType type;
} ObjectDebug;

typedef struct AdapterDebug {
    ObjectDebug base;
    uint32_t nativeHandleCaps;
    PalAdapterFeatures features;
    PalAdapterInfo info;
    PalAdapterCapabilities caps;
} AdapterDebug;

struct DeviceDebug {
    ObjectDebug base;
    AdapterDebug* adapter;
    uint32_t childObjectCount;
    PalAdapterFeatures enabledFeatures;
};

typedef struct MemoryDebug {
    ObjectDebug base;
    PalMemoryType type;
    uint64_t memoryMask;
    uint64_t size;
} MemoryDebug;

typedef struct BufferDebug {
    ObjectDebug base;
    PalBool isMapped;
    PalBool isBound;
    uint64_t size;
    PalBufferUsages usages;
    PalMemoryType memoryType;
    PalMemoryRequirements requirements;
} BufferDebug;

typedef struct ImageDebug {
    ObjectDebug base;
    PalBool isBound;
    PalBool belongsToSwapchain;
    PalImageType type;
    PalFormat format;
    SwapchainDebug* swapchain;
    PalMemoryRequirements requirements;
} ImageDebug;

typedef struct ImageViewDebug {
    ObjectDebug base;
    SwapchainDebug* swapchain;
} ImageViewDebug;

typedef struct SamplerDebug {
    ObjectDebug base;
} SamplerDebug;

typedef struct SurfaceDebug {
    ObjectDebug base;
} SurfaceDebug;

typedef struct QueueDebug {
    ObjectDebug base;
    PalQueueType type;
} QueueDebug;

typedef struct FenceDebug {
    ObjectDebug base;
} FenceDebug;

typedef struct SemaphoreDebug {
    ObjectDebug base;
    PalBool isTimeline;
} SemaphoreDebug;

struct SwapchainDebug {
    ObjectDebug base;
    uint32_t aliveViewCount;
    uint32_t imageCount;
    uint32_t acquiredCount;
    ImageDebug* images;
    PalBool* acquiredImages;
};

typedef struct DescriptorSetLayoutDebug {
    ObjectDebug base;
    PalDescriptorIndexingFlags descriptorIndexingFlags;
    uint32_t bindingCount;
    PalDescriptorSetLayoutBinding* bindings;
} DescriptorSetLayoutDebug;

typedef struct DescriptorSetDebug {
    ObjectDebug base;
    DescriptorSetLayoutDebug* layout;
} DescriptorSetDebug;

typedef struct DescriptorPoolDebug {
    ObjectDebug base;
    PalDescriptorIndexingFlags descriptorIndexingFlags;
    uint32_t setCount;
    uint32_t usedSetCount;
    DescriptorSetDebug* sets;
} DescriptorPoolDebug;

typedef struct AccelerationStructureDebug {
    ObjectDebug base;
} AccelerationStructureDebug;

typedef struct ShaderDebug {
    ObjectDebug base;
    uint32_t entryCount;
    PalShaderEntryInfo* entries;
} ShaderDebug;

typedef struct PipelineLayoutDebug {
    ObjectDebug base;
    uint32_t setLayoutCount;
    DescriptorSetLayoutDebug** setLayouts;
} PipelineLayoutDebug;

typedef struct PipelineDebug {
    ObjectDebug base;
    PipelineBindPoint bindPoint;
    PipelineLayoutDebug* layout;
    uint32_t shaderGroupCount;
    uint32_t* shaderGroupMaxDataSizes;
} PipelineDebug;

typedef struct AccelerationStructureDebug {
    ObjectDebug base;
} AccelerationStructureDebug;

typedef struct ShaderBindingTableDebug {
    ObjectDebug base;
    PipelineDebug* pipeline;
} ShaderBindingTableDebug;

typedef struct CommandPoolDebug {
    ObjectDebug base;
    uint32_t allocatedBufferCount;
} CommandPoolDebug;

typedef struct CommandBufferDebug {
    ObjectDebug base;
    CommandPoolDebug* pool;
    PalCommandBufferType type;
    CommandBufferStateDebug state;
    PalBool isInsideRenderingPass;
    PalBool hasSecondaryRenderingInfo;
    PalRenderingLayoutInfo secondaryRenderingInfo;
    PalRenderingLayoutInfo activeRenderingInfo;
    PipelineDebug* boundGraphicsPipeline;
    PipelineDebug* boundComputePipeline;
    PipelineDebug* boundRayTracingPipeline;
} CommandBufferDebug;

typedef struct Debug {
    const PalAllocator* allocator;
    uint32_t unfreedObjectCount;
    AdapterDebug* adapters;
    PalGraphicsDebugger debugger;
} Debug;

extern const GraphicsBackend g_DebugBackend;
extern Debug g_Debug;

void debugLog(
    PalDebugMessageSeverity severity,
    DebugVuid vuid,
    const char* fmt,
    ...);

#define DEBUG_LOG_ERROR(vuid, ...) debugLog(PAL_DEBUG_MESSAGE_SEVERITY_ERROR, (vuid), __VA_ARGS__)
#define DEBUG_LOG_WARNING(vuid, ...) debugLog(PAL_DEBUG_MESSAGE_SEVERITY_WARNING, (vuid), __VA_ARGS__)
#define DEBUG_LOG_INFO(vuid, ...) debugLog(PAL_DEBUG_MESSAGE_SEVERITY_INFO, (vuid), __VA_ARGS__)

#endif // DEBUG_HELPER_H