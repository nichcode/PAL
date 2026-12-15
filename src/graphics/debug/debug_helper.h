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
#include "pal2/graphics/init.h"
#include "shared.h"

typedef enum DebugVuid {
    DEBUG_VUID_NONE = 0,
    DEBUG_VUID_SHUTDOWN_UNFREED_OBJECTS,
    DEBUG_VUID_GET_HIGHEST_SHADER_TARGET_MULTIPLE_BITS,
    DEBUG_VUID_GET_HIGHEST_SHADER_TARGET_UNSUPPORTED_FORMAT,
    DEBUG_VUID_ADAPTER_VTABLE3_REQUIRED,
    DEBUG_VUID_CREATE_DEVICE_UNSUPPORTED_FEATURES,
    DEBUG_VUID_DESTROY_DEVICE_UNFREED_CHILDREN,
    DEBUG_VUID_BIND_MEMORY_ALREADY_BOUND,
    DEBUG_VUID_BIND_MEMORY_INCOMPATIBLE_MASK,
    DEBUG_VUID_MAP_MEMORY_NOT_HOST_VISIBLE,
    DEBUG_VUID_QUEUE_VTABLE2_REQUIRED,
    DEBUG_VUID_CREATE_QUEUE_EXCEEDS_LIMIT,
    DEBUG_VUID_CREATE_IMAGE_EXCEEDS_LIMITS,
    DEBUG_VUID_BIND_IMAGE_MEMORY_REQUIREMENTS_MISMATCH,
    DEBUG_VUID_CREATE_IMAGE_VIEW_INCOMPATIBLE_TYPE,
    DEBUG_VUID_CREATE_IMAGE_VIEW_CUBE_ARRAY_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_SAMPLER_ANISOTROPY_FEATURE_REQUIRED,
    DEBUG_VUID_QUERY_SAMPLER_ANISOTROPY_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_SHADER_FEATURE_REQUIRED,
    DEBUG_VUID_QUERY_MESH_SHADER_FEATURE_REQUIRED,
    DEBUG_VUID_RESET_FENCE_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_SEMAPHORE_TIMELINE_FEATURE_REQUIRED,
    DEBUG_VUID_WAIT_SEMAPHORE_NOT_TIMELINE,
    DEBUG_VUID_SIGNAL_SEMAPHORE_NOT_TIMELINE,
    DEBUG_VUID_GET_SEMAPHORE_VALUE_NOT_TIMELINE,
    DEBUG_VUID_DESTROY_SYNC_OBJECT_IN_USE,
    DEBUG_VUID_DESTROY_COMMAND_POOL_UNFREED_BUFFERS,
    DEBUG_VUID_SUBMIT_COMMAND_BUFFER_STILL_RECORDING,
    DEBUG_VUID_CMD_NOT_IN_RECORDING_STATE,
    DEBUG_VUID_CMD_BEGIN_INVALID_STATE,
    DEBUG_VUID_CMD_BEGIN_SECONDARY_RENDER_PASS_FORBIDDEN,
    DEBUG_VUID_CMD_BEGIN_SECONDARY_LAYOUT_MISMATCH,
    DEBUG_VUID_CMD_BEGIN_SECONDARY_COMPUTE_NON_NULL_INFO,
    DEBUG_VUID_CMD_SECONDARY_FORBIDDEN_COMMAND,
    DEBUG_VUID_CMD_END_NOT_RECORDING,
    DEBUG_VUID_CMD_EXECUTE_PRIMARY_INVALID,
    DEBUG_VUID_CMD_EXECUTE_SECONDARY_INVALID,
    DEBUG_VUID_CMD_EXECUTE_SECONDARY_RENDER_PASS_MISMATCH,
    DEBUG_VUID_CMD_EXECUTE_SECONDARY_OUTSIDE_RENDER_PASS_REQUIRED,
    DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS,
    DEBUG_VUID_CMD_DISPATCH_INSIDE_RENDER_PASS,
    DEBUG_VUID_CMD_COPY_MISSING_USAGE_FLAGS,
    DEBUG_VUID_CMD_SET_FSR_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_DRAW_MESH_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_DRAW_MESH_INDIRECT_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_DRAW_MESH_INDIRECT_COUNT_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_PIPELINE_NOT_BOUND,
    DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE,
    DEBUG_VUID_CMD_BUILD_AS_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_DRAW_INDIRECT_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_AS_BARRIER_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_OWNERSHIP_TRANSFER_VTABLE2_REQUIRED,
    DEBUG_VUID_CMD_DISPATCH_BASE_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_DISPATCH_INDIRECT_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_TRACE_RAYS_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_CPU_UPLOAD_FORBIDDEN,
    DEBUG_VUID_CMD_BIND_DESCRIPTOR_SET_INCOMPATIBLE_LAYOUT,
    DEBUG_VUID_CMD_SET_CULL_MODE_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_SET_FRONT_FACE_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_SET_PRIMITIVE_TOPOLOGY_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_SET_DEPTH_TEST_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_SET_DEPTH_WRITE_FEATURE_REQUIRED,
    DEBUG_VUID_CMD_SET_STENCIL_OP_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_BUFFER_BDA_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_BUFFER_RT_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_BUFFER_INDIRECT_FEATURE_REQUIRED,
    DEBUG_VUID_BIND_BUFFER_MEMORY_REQUIREMENTS_MISMATCH,
    DEBUG_VUID_MAP_BUFFER_NO_MEMORY_BOUND,
    DEBUG_VUID_MAP_BUFFER_OUT_OF_BOUNDS,
    DEBUG_VUID_UNMAP_BUFFER_NOT_MAPPED,
    DEBUG_VUID_GET_BUFFER_BDA_MISSING_USAGE,
    DEBUG_VUID_ALLOCATE_DESCRIPTOR_SET_INDEXING_MISMATCH,
    DEBUG_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_MISMATCH,
    DEBUG_VUID_UPDATE_DESCRIPTOR_SET_NULL_DESCRIPTOR_FEATURE_REQUIRED,
    DEBUG_VUID_QUERY_DESCRIPTOR_INDEXING_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_GFX_PIPELINE_POLYGON_LINE_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_GFX_PIPELINE_SAMPLE_SHADING_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_GFX_PIPELINE_MULTIVIEW_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_GFX_PIPELINE_FSR_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_RT_PIPELINE_FEATURE_REQUIRED,
    DEBUG_VUID_QUERY_MULTIVIEW_FEATURE_REQUIRED,
    DEBUG_VUID_QUERY_MULTIVIEWPORT_FEATURE_REQUIRED,
    DEBUG_VUID_QUERY_RT_FEATURE_REQUIRED,
    DEBUG_VUID_QUERY_DEPTH_STENCIL_FEATURE_REQUIRED,
    DEBUG_VUID_QUERY_FSR_FEATURE_REQUIRED,
    DEBUG_VUID_AS_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_SBT_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_SBT_RECORD_COUNT_MISMATCH,
    DEBUG_VUID_SWAPCHAIN_FEATURE_REQUIRED,
    DEBUG_VUID_CREATE_SWAPCHAIN_QUEUE_NOT_GRAPHICS,
    DEBUG_VUID_GET_SWAPCHAIN_IMAGE_INDEX_OUT_OF_BOUNDS,
    DEBUG_VUID_PRESENT_IMAGE_INDEX_OUT_OF_BOUNDS,
    DEBUG_VUID_RESIZE_SWAPCHAIN_IMAGES_IN_USE,
    DEBUG_VUID_RESIZE_SWAPCHAIN_UNFREED_IMAGE_VIEWS,
    DEBUG_VUID_GET_NATIVE_HANDLE_TYPE_UNSUPPORTED,
    DEBUG_VUID_GET_NATIVE_HANDLE_INVALID_OBJECT,
    DEBUG_VUID_CREATE_SAMPLER_MAX_ANISOTROPY_EXCEEDED,
    DEBUG_VUID_CREATE_SAMPLER_INVALID_LOD_RANGE,
    DEBUG_VUID_COUNT
} DebugVuid;

typedef enum PipelineBindPoint {
    PIPELINE_BIND_POINT_GRAPHICS = 0,
    PIPELINE_BIND_POINT_COMPUTE,
    PIPELINE_BIND_POINT_RAY_TRACING
} PipelineBindPoint;

typedef enum CmdBufferState {
    CMD_BUFFER_STATE_INITIAL = 0,
    CMD_BUFFER_STATE_RECORDING,
    CMD_BUFFER_STATE_EXECUTABLE,
    CMD_BUFFER_STATE_PENDING
} CmdBufferState;

typedef struct AdapterDebug {
    const GraphicsBackend* backend;
    PalAdapter* base;
    PalAdapterFeatures features;
    uint64_t nativeHandleCaps;
    PalAdapterCapabilities caps;
    PalAdapterInfo info;
} AdapterDebug;

typedef struct DeviceDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalDevice* base;
    PalAdapterFeatures enabledFeatures;
    uint32_t unfreedChildCount;
} DeviceDebug;

typedef struct QueueDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalQueue* base;
    DeviceDebug* device;
    PalQueueType type;
} QueueDebug;

typedef struct MemoryDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalMemory* base;
    DeviceDebug* device;
    PalMemoryType type;
    uint64_t memoryMask;
    uint64_t size;
    PalBool isBound;
} MemoryDebug;

typedef struct BufferDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalBuffer* base;
    DeviceDebug* device;
    MemoryDebug* boundMemory;
    PalBufferUsages usages;
    PalBufferMemoryUsage memoryUsage;
    uint64_t size;
    PalMemoryRequirements memReqs;
    PalBool isMapped;
} BufferDebug;

typedef struct SurfaceDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalSurface* base;
    DeviceDebug* device;
} SurfaceDebug;

typedef struct SwapchainDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalSwapchain* base;
    DeviceDebug* device;
    ImageDebug* images;
    uint32_t imageCount;
    uint32_t acquiredImageCount;
    uint32_t unfreedImageViewCount;
} SwapchainDebug;

typedef struct ImageDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalImage* base;
    DeviceDebug* device;
    SwapchainDebug* swapchain;
    MemoryDebug* boundMemory;
    PalImageMemoryUsage memoryUsage;
    PalImageInfo info;
    PalMemoryRequirements memReqs;
} ImageDebug;

typedef struct ImageViewDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalImageView* base;
    DeviceDebug* device;
    ImageDebug* image;
    PalFormat format;
} ImageViewDebug;

typedef struct SamplerDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalSampler* base;
    DeviceDebug* device;
} SamplerDebug;

typedef struct FenceDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalFence* base;
    DeviceDebug* device;
    uint32_t inUseCount;
} FenceDebug;

typedef struct SemaphoreDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalSemaphore* base;
    DeviceDebug* device;
    PalBool isTimeline;
    uint32_t inUseCount;
} SemaphoreDebug;

typedef struct ShaderDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalShader* base;
    DeviceDebug* device;
} ShaderDebug;

typedef struct PipelineLayoutDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalPipelineLayout* base;
    DeviceDebug* device;
    DescriptorSetLayoutDebug** setLayouts;
    uint32_t setLayoutCount;
    PalPushConstantInfo pushConstantInfo;
    PalBool usePushConstant;
} PipelineLayoutDebug;

typedef struct PipelineDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalPipeline* base;
    DeviceDebug* device;
    PipelineLayoutDebug* layout;
    PipelineBindPoint bindPoint;
    uint32_t shaderGroupCount;
} PipelineDebug;

typedef struct AccelerationStructureDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalAccelerationStructure* base;
    DeviceDebug* device;
    PalAccelerationStructureType type;
} AccelerationStructureDebug;

typedef struct ShaderBindingTableDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalShaderBindingTable* base;
    DeviceDebug* device;
    PipelineDebug* pipeline;
    uint32_t recordCount;
} ShaderBindingTableDebug;

typedef struct DescriptorSetLayoutDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalDescriptorSetLayout* base;
    DeviceDebug* device;
    PalDescriptorSetLayoutBinding* bindings;
    uint32_t bindingCount;
    PalDescriptorIndexingFlags flags;
} DescriptorSetLayoutDebug;

typedef struct DescriptorPoolDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalDescriptorPool* base;
    DeviceDebug* device;
    PalDescriptorIndexingFlags flags;
} DescriptorPoolDebug;

typedef struct DescriptorSetDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalDescriptorSet* base;
    DeviceDebug* device;
    DescriptorPoolDebug* pool;
    DescriptorSetLayoutDebug* layout;
} DescriptorSetDebug;

typedef struct CommandPoolDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalCommandPool* base;
    DeviceDebug* device;
    QueueDebug* queue;
    uint32_t unfreedBufferCount;
} CommandPoolDebug;

typedef struct CommandBufferDebug {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    PalCommandBuffer* base;
    DeviceDebug* device;
    CommandPoolDebug* pool;
    PalCommandBufferType type;
    CmdBufferState state;
    PalBool inRenderPass;
    PalBool hasRenderPassInheritance;
    PalRenderingLayoutInfo inheritedLayout;
    PalFormat* inheritedColorFormats;
    PalRenderingLayoutInfo activeRenderPassLayout;
    PalFormat* activeRenderPassColorFormats;
    PipelineDebug* boundPipeline;
} CommandBufferDebug;

typedef struct Debug {
    const PalAllocator* allocator;
    uint32_t unfreedObjectCount;
    PalGraphicsDebugger debugger;
    AdapterDebug* adapters;
} Debug;

// clang-format off
ATTR_PRINTF(4, 5)
void logDebugMessage(
    PalDebugMessageSeverity severity,
    PalDebugMessageType type,
    const char* funcName,
    const char* fmt,
    ...);
// clang-format on

void logValidationMessage(
    const char* funcName,
    DebugVuid vuid,
    ...);

extern const GraphicsBackend g_DebugBackend;
extern Debug g_Debug;

#define LOG_DEBUG_MESSAGE(severity, type, ...) logDebugMessage((severity), (type), __func__, __VA_ARGS__)
#define LOG_VALIDATION_ERROR(...) logValidationMessage(__func__, __VA_ARGS__)

#endif // DEBUG_HELPER_H