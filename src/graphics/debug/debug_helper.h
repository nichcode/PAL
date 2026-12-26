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

#if defined(_MSC_VER)
#include <intrin.h>
#endif // _MSC_VER

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h>
typedef DWORD DebugThreadId;
#else
#include <pthread.h>
typedef pthread_t DebugThreadId;
#endif // _WIN32

/* First member of every object. */
#define DEBUG_OBJECT_BASE(InnerType)                                                                                   \
    struct {                                                                                                           \
        const GraphicsBackend* backend;                                                                                \
        InnerType* inner; /* NOLINT(bugprone-macro-parentheses) */                                                     \
        struct DeviceDebug* device;                                                                                    \
        PalNativeHandleType type;                                                                                      \
        PalBool inUse;                                                                                                 \
    } base

typedef struct ObjectDebug {
    DEBUG_OBJECT_BASE(void);
} ObjectDebug;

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

typedef struct AdapterDebug {
    DEBUG_OBJECT_BASE(PalAdapter);
    uint32_t nativeHandleCaps;
    PalAdapterFeatures features;
    PalAdapterInfo info;
    PalAdapterCapabilities caps;
} AdapterDebug;

struct DeviceDebug {
    DEBUG_OBJECT_BASE(PalDevice);
    AdapterDebug* adapter;
    uint32_t childObjectCount;
    PalAdapterFeatures enabledFeatures;
};

typedef struct MemoryDebug {
    DEBUG_OBJECT_BASE(PalMemory);
    PalMemoryType type;
    uint64_t memoryMask;
    uint64_t size;
} MemoryDebug;

typedef struct BufferDebug {
    DEBUG_OBJECT_BASE(PalBuffer);
    PalBool isMapped;
    PalBool isBound;
    uint64_t size;
    PalBufferUsages usages;
    PalMemoryType memoryType;
    PalMemoryRequirements requirements;
} BufferDebug;

typedef struct ImageDebug {
    DEBUG_OBJECT_BASE(PalImage);
    PalBool isBound;
    PalBool belongsToSwapchain;
    PalImageType type;
    PalFormat format;
    PalSampleCount sampleCount;
    SwapchainDebug* swapchain;
    PalMemoryRequirements requirements;
} ImageDebug;

typedef struct ImageViewDebug {
    DEBUG_OBJECT_BASE(PalImageView);
    PalFormat format;
    PalSampleCount sampleCount;
    SwapchainDebug* swapchain;
} ImageViewDebug;

typedef struct SamplerDebug {
    DEBUG_OBJECT_BASE(PalSampler);
} SamplerDebug;

typedef struct SurfaceDebug {
    DEBUG_OBJECT_BASE(PalSurface);
} SurfaceDebug;

typedef struct QueueDebug {
    DEBUG_OBJECT_BASE(PalQueue);
    PalQueueType type;
} QueueDebug;

typedef struct FenceDebug {
    DEBUG_OBJECT_BASE(PalFence);
} FenceDebug;

typedef struct SemaphoreDebug {
    DEBUG_OBJECT_BASE(PalSemaphore);
    PalBool isTimeline;
} SemaphoreDebug;

struct SwapchainDebug {
    DEBUG_OBJECT_BASE(PalSwapchain);
    uint32_t aliveViewCount;
    uint32_t imageCount;
    uint32_t acquiredCount;
    ImageDebug* images;
    PalBool* acquiredImages;
};

typedef struct DescriptorSetLayoutDebug {
    DEBUG_OBJECT_BASE(PalDescriptorSetLayout);
    PalDescriptorIndexingFlags descriptorIndexingFlags;
    uint32_t bindingCount;
    PalDescriptorSetLayoutBinding* bindings;
} DescriptorSetLayoutDebug;

typedef struct DescriptorSetDebug {
    DEBUG_OBJECT_BASE(PalDescriptorSet);
    DescriptorSetLayoutDebug* layout;
} DescriptorSetDebug;

typedef struct DescriptorPoolDebug {
    DEBUG_OBJECT_BASE(PalDescriptorPool);
    PalDescriptorIndexingFlags descriptorIndexingFlags;
    uint32_t setCount;
    uint32_t usedSetCount;
    DescriptorSetDebug* sets;
} DescriptorPoolDebug;

typedef struct ShaderDebug {
    DEBUG_OBJECT_BASE(PalShader);
    PalShaderEntryInfo* entries;
    PalShaderReflectionInfo* reflections;
    PalBool* hasReflections;
    uint32_t entryCount;
} ShaderDebug;

typedef struct PipelineLayoutDebug {
    DEBUG_OBJECT_BASE(PalPipelineLayout);
    uint32_t setLayoutCount;
    DescriptorSetLayoutDebug** setLayouts;
    PalBool usePushConstant;
    PalPushConstantInfo pushConstantInfo;
} PipelineLayoutDebug;

typedef struct PipelineDebug {
    DEBUG_OBJECT_BASE(PalPipeline);
    PipelineBindPoint bindPoint;
    PipelineLayoutDebug* layout;
    uint32_t shaderGroupCount;
    uint32_t* shaderGroupMaxDataSizes;
} PipelineDebug;

typedef struct AccelerationStructureDebug {
    DEBUG_OBJECT_BASE(PalAccelerationStructure);
} AccelerationStructureDebug;

typedef struct ShaderBindingTableDebug {
    DEBUG_OBJECT_BASE(PalShaderBindingTable);
    PipelineDebug* pipeline;
} ShaderBindingTableDebug;

typedef struct CommandPoolDebug {
    DEBUG_OBJECT_BASE(PalCommandPool);
    uint32_t allocatedBufferCount;
} CommandPoolDebug;

typedef struct CommandBufferDebug {
    DEBUG_OBJECT_BASE(PalCommandBuffer);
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
    DebugThreadId mainThreadId;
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

static inline PalBool enterDebugObject(uint32_t* inUse)
{
#if defined(_MSC_VER)
    return _InterlockedExchange((volatile long*)inUse, 1) == 0;
#else
    return __atomic_exchange_n(inUse, 1, __ATOMIC_ACQUIRE) == 0;
#endif // _MSC_VER
}

static inline void leaveDebugObject(uint32_t* inUse)
{
#if defined(_MSC_VER)
    _InterlockedExchange((volatile long*)inUse, 0);
#else
    __atomic_store_n(inUse, 0, __ATOMIC_RELEASE);
#endif // _MSC_VER
}

static inline void incrementCounter(uint32_t* counter)
{
#if defined(_MSC_VER)
    _InterlockedIncrement((volatile long*)counter);
#else
    __atomic_fetch_add(counter, 1, __ATOMIC_RELAXED);
#endif // _MSC_VER
}

static inline void decrementCounter(uint32_t* counter)
{
#if defined(_MSC_VER)
    uint32_t prev = (uint32_t)_InterlockedDecrement((volatile long*)counter) + 1;
#else
    uint32_t prev = __atomic_fetch_sub(counter, 1, __ATOMIC_RELAXED);
#endif // _MSC_VER

    ASSERT(prev > 0, "Destroying more debug objects than created");
    (void)prev;
}

static inline uint32_t loadCounter(const uint32_t* counter)
{
#if defined(_MSC_VER)
    return (uint32_t)_InterlockedCompareExchange((volatile long*)counter, 0, 0);
#else
    return __atomic_load_n(counter, __ATOMIC_ACQUIRE);
#endif // _MSC_VER
}

static inline DebugThreadId getCurrentDebugThreadId(void)
{
#if _WIN32
    return GetCurrentThreadId();
#else
    return pthread_self();
#endif // _WIN32
}

static inline PalBool isSameDebugThreadId(
    DebugThreadId a,
    DebugThreadId b)
{
#if _WIN32
    return a == b ? PAL_TRUE : PAL_FALSE;
#else
    return pthread_equal(a, b) != 0 ? PAL_TRUE : PAL_FALSE;
#endif // _WIN32
}

#define DEBUG_LOG_ERROR(vuid, ...) debugLog(PAL_DEBUG_MESSAGE_SEVERITY_ERROR, (vuid), __VA_ARGS__)
#define DEBUG_LOG_WARNING(vuid, ...) debugLog(PAL_DEBUG_MESSAGE_SEVERITY_WARNING, (vuid), __VA_ARGS__)
#define DEBUG_LOG_INFO(vuid, ...) debugLog(PAL_DEBUG_MESSAGE_SEVERITY_INFO, (vuid), __VA_ARGS__)

#define ENTER_DEBUG_OBJECT(obj, ...)                                                                                   \
    do {                                                                                                               \
        if (!enterDebugObject(&(obj)->base.inUse)) {                                                                   \
            DEBUG_LOG_ERROR(__VA_ARGS__);                                                                              \
        }                                                                                                              \
    } while (0)

#define LEAVE_DEBUG_OBJECT(obj) leaveDebugObject(&(obj)->base.inUse)

#define CHECK_MAIN_THREAD(...)                                                                                         \
    do {                                                                                                               \
        if (!isSameDebugThreadId(getCurrentDebugThreadId(), g_Debug.mainThreadId)) {                                     \
            DEBUG_LOG_ERROR(__VA_ARGS__);                                                                              \
        }                                                                                                              \
    } while (0)

#endif // DEBUG_HELPER_H