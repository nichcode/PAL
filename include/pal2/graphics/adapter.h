/**
 * @file adapter.h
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

#ifndef PAL_GRAPHICS_ADAPTER_H
#define PAL_GRAPHICS_ADAPTER_H

#include "pal2/core/base.h"
#include "pal2/core/result.h"

/**
 * @typedef PalAdapterFeatures
 * @brief Adapter features.
 *
 * Identifies the optional features of an adapter.
 *
 * This is a bitmask of all supported features of an adapter.
 *
 * All values of this type follow the format `PAL_ADAPTER_FEATURE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint64_t PalAdapterFeatures;

/**
 * @typedef PalAdapterType
 * @brief Adapter type.
 *
 * Identifies the kind of an adapter.
 *
 * All values of this type follow the format `PAL_ADAPTER_TYPE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalAdapterType;

/**
 * @typedef PalAdapterApiType
 * @brief Adapter API type.
 *
 * Identifies the graphics API behind an adapter.
 *
 * Custom backends that do not fit the declared API types may use
 * `PAL_ADAPTER_API_TYPE_UNKNOWN`.
 *
 * All values of this type follow the format `PAL_ADAPTER_API_TYPE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalAdapterApiType;

/**
 * @typedef PalShaderFormats
 * @brief Shader formats.
 *
 * Identifies the code formats of a shader.
 *
 * This is a bitmask of all supported shader formats of an adapter.
 *
 * All values of this type follow the format `PAL_SHADER_FORMAT_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalShaderFormats;

/**
 * @typedef PalNativeHandleType
 * @brief Native graphics handle type.
 *
 * Identifies the native handle of a graphics object.
 *
 * All values of this type follow the format `PAL_NATIVE_HANDLE_TYPE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef uint32_t PalNativeHandleType;

/**
 * @typedef PalNativeHandle
 * @brief Native graphics object handle.
 *
 * Identifies the native handle of a graphics object. This holds either a ponter
 * or an integer depending on the native handle type. Call @ref PAL_HANDLE_TO_PTR
 * to convert the handle a pointer if needed.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef uint64_t PalNativeHandle;

/**
 * @typedef PalGraphicsBackendVtableVersion
 * @brief Graphics backend vtable version.
 *
 * Identifies the version of a graphics backend vtable.
 *
 * All values of this type follow the format `PAL_GRAPHICS_BACKEND_VTABLE_VERSION_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalGraphicsBackendVtableVersion;

/**
 * @struct PalAdapter
 * @brief Opaque handle to an adapter.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalAdapter PalAdapter;

/**
 * @brief Maximum size of the adapter name, including the NULL terminator.
 * @ingroup pal_graphics
 */
#define PAL_ADAPTER_NAME_SIZE 128

/**
 * @brief Maximum size of the backend name, including the NULL terminator.
 * @ingroup pal_graphics
 */
#define PAL_ADAPTER_BACKEND_NAME_SIZE 32

/**
 * @brief Encodes a shader target.
 * @ingroup pal_graphics
 */
#define PAL_MAKE_SHADER_TARGET(major, minor) ((uint32_t)((major) << 8) | (minor))

/**
 * @brief Gets the major part of a shader target.
 * @ingroup pal_graphics
 */
#define PAL_SHADER_TARGET_MAJOR(target) ((uint32_t)(target) >> 8)

/**
 * @brief Gets the minor part of a shader target.
 * @ingroup pal_graphics
 */
#define PAL_SHADER_TARGET_MINOR(target) ((uint32_t)(target) & 0xFF)

/**
 * @brief Converts a graphics native handle to a pointer.
 * @ingroup pal_graphics
 */
#define PAL_HANDLE_TO_PTR(type, handle) ((type)(uintptr_t)(handle))

/**
 * @defgroup adapter_features Adapter Features
 * @ingroup pal_graphics
 * @{
 */
#define PAL_ADAPTER_FEATURE_NONE 0                                  /**< No adapter features. */
#define PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY (1ULL << 1)          /**< Anisotropic texture filtering. */
#define PAL_ADAPTER_FEATURE_SAMPLE_RATE_SHADING (1ULL << 2)         /**< Per-sample shading. */
#define PAL_ADAPTER_FEATURE_MULTI_VIEWPORT (1ULL << 3)              /**< Multiple viewports. */
#define PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE (1ULL << 4)          /**< Timeline semaphores. */
#define PAL_ADAPTER_FEATURE_TESSELLATION_SHADER (1ULL << 5)         /**< Tessellation shaders. */
#define PAL_ADAPTER_FEATURE_GEOMETRY_SHADER (1ULL << 6)             /**< Geometry shaders. */
#define PAL_ADAPTER_FEATURE_SHADER_FLOAT16 (1ULL << 7)              /**< 16-bit floats in shaders. */
#define PAL_ADAPTER_FEATURE_SHADER_FLOAT64 (1ULL << 8)              /**< 64-bit floats in shaders. */
#define PAL_ADAPTER_FEATURE_SHADER_INT16 (1ULL << 9)                /**< 16-bit integers in shaders. */
#define PAL_ADAPTER_FEATURE_SHADER_INT64 (1ULL << 10)               /**< 64-bit integers in shaders. */
#define PAL_ADAPTER_FEATURE_RAY_TRACING (1ULL << 11)                /**< Ray tracing pipelines. */
#define PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING (1ULL << 12)       /**< Indirect ray tracing dispatch. */
#define PAL_ADAPTER_FEATURE_MESH_SHADER (1ULL << 13)                /**< Mesh and task shaders. */
#define PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE (1ULL << 14)      /**< Variable shading rate. */
#define PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING (1ULL << 15)        /**< Bindless/descriptor indexing. */
#define PAL_ADAPTER_FEATURE_SWAPCHAIN (1ULL << 16)                  /**< Presenting to surfaces. */
#define PAL_ADAPTER_FEATURE_MULTI_VIEW (1ULL << 17)                 /**< Rendering to multiple views in one pass. */
#define PAL_ADAPTER_FEATURE_IMAGE_VIEW_CUBE_ARRAY (1ULL << 18)      /**< Cube map array image views. */
#define PAL_ADAPTER_FEATURE_FENCE_RESET (1ULL << 19)                /**< Resetting fences. */
#define PAL_ADAPTER_FEATURE_POLYGON_MODE_LINE (1ULL << 20)          /**< Wireframe rendering. */
#define PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE (1ULL << 21)          /**< Cull mode set at record time. */
#define PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE (1ULL << 22)         /**< Front face set at record time. */
#define PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY (1ULL << 23) /**< Primitive topology set at record time. */
#define PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE (1ULL << 24)  /**< Depth test toggle set at record time. */
#define PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE (1ULL << 25) /**< Depth write toggle set at record time. */
#define PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP (1ULL << 26)         /**< Stencil ops set at record time. */
#define PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE (1ULL << 27)      /**< Depth/stencil resolve. */
#define PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE_ATTACHMENT (1ULL << 28) /**< Variable shading rate attachment. */
#define PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS (1ULL << 29)            /**< Buffer device addresses. */
#define PAL_ADAPTER_FEATURE_INDIRECT_DRAW (1ULL << 30)                    /**< Indirect draws. */
#define PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH (1ULL << 31)                /**< Indirect compute dispatch. */
#define PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT (1ULL << 32)              /**< Indirect draws with a GPU-side count. */
#define PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH (1ULL << 33)               /**< Indirect mesh draws. */
#define PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH_COUNT (1ULL << 34) /**< Indirect mesh draws with a GPU-side count. */
#define PAL_ADAPTER_FEATURE_DISPATCH_BASE (1ULL << 35)            /**< Compute dispatch with a base work group. */
#define PAL_ADAPTER_FEATURE_NULL_DESCRIPTORS (1ULL << 36)         /**< Empty descriptors. */
#define PAL_ADAPTER_FEATURE_RAY_QUERY (1ULL << 37)                /**< Ray queries from non ray tracing shaders. */
#define PAL_ADAPTER_FEATURE_SHADER_REFLECTION (1ULL << 38)        /**< Shader reflection. */
/** @} */

/**
 * @defgroup adapter_types Adapter Types
 * @ingroup pal_graphics
 * @{
 */
#define PAL_ADAPTER_TYPE_UNKNOWN 0    /**< Unknown adapter type to PAL. */
#define PAL_ADAPTER_TYPE_DISCRETE 1   /**< Dedicated GPU. */
#define PAL_ADAPTER_TYPE_INTEGRATED 2 /**< Integrated GPU. */
#define PAL_ADAPTER_TYPE_VIRTUAL 3    /**< Virtualized GPU. */
#define PAL_ADAPTER_TYPE_CPU 4        /**< Software/CPU renderer. */
#define PAL_ADAPTER_TYPE_COUNT 5      /**< Number of adapter types. */
/** @} */

/**
 * @defgroup adapter_api_types Adapter API Types
 * @ingroup pal_graphics
 * @{
 */
#define PAL_ADAPTER_API_TYPE_UNKNOWN 0  /**< Unknown adapter API type to PAL. */
#define PAL_ADAPTER_API_TYPE_VULKAN 1   /**< Vulkan. */
#define PAL_ADAPTER_API_TYPE_D3D12 2    /**< Direct3D 12. */
#define PAL_ADAPTER_API_TYPE_METAL 3    /**< Metal. */
#define PAL_ADAPTER_API_TYPE_D3D11 4    /**< Direct3D 11. */
#define PAL_ADAPTER_API_TYPE_D3D9 5     /**< Direct3D 9. */
#define PAL_ADAPTER_API_TYPE_OPENGL 6   /**< OpenGL. */
#define PAL_ADAPTER_API_TYPE_OPENGLES 7 /**< OpenGL ES. */
#define PAL_ADAPTER_API_TYPE_WEBGPU 8   /**< WebGPU. */
#define PAL_ADAPTER_API_TYPE_COUNT 9    /**< Number of adapter API types. */
/** @} */

/**
 * @defgroup shader_formats Adapter Shader Formats
 * @ingroup pal_graphics
 * @{
 */
#define PAL_SHADER_FORMAT_UNKNOWN 0          /**< Unknown shader format to PAL. */
#define PAL_SHADER_FORMAT_SPIRV (1U << 0)    /**< SPIR-V bytecode. */
#define PAL_SHADER_FORMAT_DXIL (1U << 1)     /**< DXIL bytecode. */
#define PAL_SHADER_FORMAT_DXBC (1U << 2)     /**< DXBC bytecode. */
#define PAL_SHADER_FORMAT_METALLIB (1U << 3) /**< Metal library (metallib) binary. */
#define PAL_SHADER_FORMAT_MSL (1U << 4)      /**< Metal Shading Language (MSL) source. */
#define PAL_SHADER_FORMAT_GLSL (1U << 5)     /**< GLSL source. */
#define PAL_SHADER_FORMAT_HLSL (1U << 6)     /**< HLSL source. */
#define PAL_SHADER_FORMAT_WGSL (1U << 7)     /**< WGSL source. */
/** @} */

/**
 * @defgroup native_handle_types Native Handle Types
 * @ingroup pal_graphics
 * @{
 */
#define PAL_NATIVE_HANDLE_TYPE_ADAPTER 0                 /**< Native adapter handle. */
#define PAL_NATIVE_HANDLE_TYPE_DEVICE 1                  /**< Native device handle. */
#define PAL_NATIVE_HANDLE_TYPE_QUEUE 2                   /**< Native queue handle. */
#define PAL_NATIVE_HANDLE_TYPE_COMMAND_POOL 3            /**< Native command pool handle. */
#define PAL_NATIVE_HANDLE_TYPE_COMMAND_BUFFER 4          /**< Native command buffer handle. */
#define PAL_NATIVE_HANDLE_TYPE_BUFFER 5                  /**< Native buffer handle. */
#define PAL_NATIVE_HANDLE_TYPE_IMAGE 6                   /**< Native image handle. */
#define PAL_NATIVE_HANDLE_TYPE_IMAGE_VIEW 7              /**< Native image view handle. */
#define PAL_NATIVE_HANDLE_TYPE_SAMPLER 8                 /**< Native sampler handle. */
#define PAL_NATIVE_HANDLE_TYPE_PIPELINE 9                /**< Native pipeline handle. */
#define PAL_NATIVE_HANDLE_TYPE_PIPELINE_LAYOUT 10        /**< Native pipeline layout handle. */
#define PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET 11         /**< Native descriptor set handle. */
#define PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_POOL 12        /**< Native descriptor pool handle. */
#define PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET_LAYOUT 13  /**< Native descriptor set layout handle. */
#define PAL_NATIVE_HANDLE_TYPE_FENCE 14                  /**< Native fence handle. */
#define PAL_NATIVE_HANDLE_TYPE_SEMAPHORE 15              /**< Native semaphore handle. */
#define PAL_NATIVE_HANDLE_TYPE_SURFACE 16                /**< Native surface handle. */
#define PAL_NATIVE_HANDLE_TYPE_SWAPCHAIN 17              /**< Native swapchain handle. */
#define PAL_NATIVE_HANDLE_TYPE_SHADER 18                 /**< Native shader handle. */
#define PAL_NATIVE_HANDLE_TYPE_ACCELERATION_STRUCTURE 19 /**< Native acceleration structure handle. */
#define PAL_NATIVE_HANDLE_TYPE_MEMORY 20                 /**< Native memory handle. */
#define PAL_NATIVE_HANDLE_TYPE_SHADER_BINDING_TABLE 21   /**< Native memory handle. */
#define PAL_NATIVE_HANDLE_TYPE_COUNT 22                  /**< Number of native handle types. */
/** @} */

/**
 * @defgroup gfx_backend_table_version Graphics Backend Vtable Version
 * @ingroup pal_graphics
 * @{
 */
#define PAL_GRAPHICS_BACKEND_VTABLE_VERSION_1 0     /**< Version 1 (@ref PalGraphicsBackendVtable1). */
#define PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2 1     /**< Version 2 (@ref PalGraphicsBackendVtable2). */
#define PAL_GRAPHICS_BACKEND_VTABLE_VERSION_3 2     /**< Version 3 (@ref PalGraphicsBackendVtable3). */
#define PAL_GRAPHICS_BACKEND_VTABLE_VERSION_COUNT 3 /**< Number of graphics backend vtable versions. */
/** @} */

/**
 * @struct PalAdapterInfo
 * @brief Adapter information.
 *
 * Filled in by @ref palGetAdapterInfo().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalAdapterInfo {
    uint64_t vram;                                   /**< Total video memory in bytes. */
    uint64_t sharedMemory;                           /**< Total shared memory in bytes. */
    uint64_t driverVersion;                          /**< Driver version. */
    uint32_t vendorId;                               /**< Vendor identifier of the adapter. */
    uint32_t deviceId;                               /**< Device identifier of the adapter. */
    PalShaderFormats shaderFormats;                  /**< Bitmask of supported shader formats. */
    PalAdapterType type;                             /**< Adapter type. */
    PalAdapterApiType apiType;                       /**< Adapter API type. */
    char name[PAL_ADAPTER_NAME_SIZE];                /**< Adapter name (NULL-terminated). */
    char backendName[PAL_ADAPTER_BACKEND_NAME_SIZE]; /**< Adapter backend name (NULL-terminated). */
    PalGraphicsBackendVtableVersion vtableVersion;   /**< Backend vtable version. */
} PalAdapterInfo;

/**
 * @struct PalImageCapabilities
 * @brief Adapter image capabilities.
 *
 * Filled in by @ref palGetAdapterCapabilities() as part of @ref PalAdapterCapabilities.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalImageCapabilities {
    uint32_t maxWidth;       /**< Maximum width in pixels. */
    uint32_t maxHeight;      /**< Maximum height in pixels. */
    uint32_t maxDepth;       /**< Maximum depth in pixels. */
    uint32_t maxArrayLayers; /**< Maximum array layers. */
    uint32_t maxMipLevels;   /**< Maximum mipmap levels. */
} PalImageCapabilities;

/**
 * @struct PalResourceCapabilities
 * @brief Adapter resource capabilities.
 *
 * Filled in by @ref palGetAdapterCapabilities() as part of @ref PalAdapterCapabilities.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalResourceCapabilities {
    uint32_t maxPerStageSampledImages;         /**< Maximum sampled images per shader stage. */
    uint32_t maxPerSetSampledImages;           /**< Maximum sampled images per descriptor set. */
    uint32_t maxPerStageStorageImages;         /**< Maximum storage images per shader stage. */
    uint32_t maxPerSetStorageImages;           /**< Maximum storage images per descriptor set. */
    uint32_t maxPerStageSamplers;              /**< Maximum samplers per shader stage. */
    uint32_t maxPerSetSamplers;                /**< Maximum samplers per descriptor set. */
    uint32_t maxPerStageStorageBuffers;        /**< Maximum storage buffers per shader stage. */
    uint32_t maxPerSetStorageBuffers;          /**< Maximum storage buffers per descriptor set. */
    uint32_t maxPerStageUniformBuffers;        /**< Maximum uniform buffers per shader stage. */
    uint32_t maxPerSetUniformBuffers;          /**< Maximum uniform buffers per descriptor set. */
    uint32_t maxPerStageAccelerationStructure; /**< Maximum acceleration structures per shader stage. */
    uint32_t maxPerSetAccelerationStructure;   /**< Maximum acceleration structures per descriptor set. */
    uint32_t maxBoundSets;                     /**< Maximum bound descriptor sets. */
} PalResourceCapabilities;

/**
 * @struct PalComputeCapabilities
 * @brief Adapter compute capabilities.
 *
 * Filled in by @ref palGetAdapterCapabilities() as part of @ref PalAdapterCapabilities.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalComputeCapabilities {
    uint32_t maxWorkGroupInvocations; /**< Maximum invocations across all workgroups. */
    uint32_t maxWorkGroupCount[3];    /**< Maximum workgroups per dimension. */
    uint32_t maxWorkGroupSize[3];     /**< Maximum workgroup size per dimension. */
} PalComputeCapabilities;

/**
 * @struct PalViewportCapabilities
 * @brief Adapter viewport capabilities.
 *
 * Filled in by @ref palGetAdapterCapabilities() as part of @ref PalAdapterCapabilities.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalViewportCapabilities {
    uint32_t maxWidth;    /**< Maximum width in pixels. */
    uint32_t maxHeight;   /**< Maximum height in pixels. */
    float minBoundsRange; /**< Minimum coordinate range. */
    float maxBoundsRange; /**< Maximum coordinate range. */
} PalViewportCapabilities;

/**
 * @struct PalAdapterCapabilities
 * @brief Adapter capabilities.
 *
 * Filled in by @ref palGetAdapterCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalAdapterCapabilities {
    uint32_t maxComputeQueues;            /**< Maximum compute queues that can be created. */
    uint32_t maxGraphicsQueues;           /**< Maximum graphics queues that can be created. */
    uint32_t maxCopyQueues;               /**< Maximum copy queues that can be created. */
    uint32_t maxColorAttachments;         /**< Maximum number of simultaneous color attachments. */
    uint32_t maxUniformBufferSize;        /**< Maximum uniform buffer size in bytes. */
    uint32_t maxStorageBufferSize;        /**< Maximum storage buffer size in bytes. */
    uint32_t maxPushConstantSize;         /**< Maximum push constants size in bytes. */
    uint32_t maxVertexLayouts;            /**< Maximum vertex layouts. */
    uint32_t maxVertexAttributes;         /**< Maximum vertex attributes across all vertex layouts. */
    uint32_t maxTessellationPatchPoint;   /**< Maximum tessellation patch point. */
    PalViewportCapabilities viewportCaps; /**< Viewport capabilities. */
    PalImageCapabilities imageCaps;       /**< Image capabilities. */
    PalResourceCapabilities resourceCaps; /**< Resource capabilities. */
    PalComputeCapabilities computeCaps;   /**< Compute capabilities. */
} PalAdapterCapabilities;

/**
 * @brief Enumerates available adapters.
 *
 * This function enumerates both PAL adapters and custom-backend adapters. This is a two-call function,
 * set `adapters` to `nullptr` and `count` to `0` to get the number of available adapters. Allocate the
 * array and call this function again with `adapters` set to the allocated array and `count` set to the
 * capacity of the array.
 *
 * If the specified count is less than the number of available adapters, only the adapters that fit in the
 * array will be written. The adapter handles are owned by PAL and must not be modified or freed.
 *
 * If two adapters have the same API type, both will be returned. Get the adapter information with
 * @ref palGetAdapterInfo() and check PalAdapterInfo::backendName to differentiate between the custom and
 * internal adapters.
 *
 * Call this function once and cache the result. Subsequent calls invalidate the previously returned adapter
 * handles. Only enumerate again if an adapter has been removed or added.
 *
 * Valid Usage:
 * - The graphics system must be initialized before this call.
 * - [NOT_MAIN_THREAD] Must be called from the main thread (the thread that called `palInitGraphics`).
 *
 * @param[in, out] count Capacity of the adapter array.
 * @param[out] adapters Output array to receive the adapters, or `nullptr` to get the number of adapters.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety Must be called from the main thread.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_INVALID_OPERATION
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API PalResult PAL_CALL palEnumerateAdapters(
    uint32_t* count,
    PalAdapter** adapters);

/**
 * @brief Gets information about an adapter.
 *
 * Valid Usage:
 * - [INVALID_ARGUMENT] `adapter` and `info` must not be `nullptr`.
 *
 * @param[in] adapter Adapter to get its information.
 * @param[out] info Output struct to receive the adapter information.
 *
 * @thread-safety `info` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palEnumerateAdapters
 */
PAL_API void PAL_CALL palGetAdapterInfo(
    PalAdapter* adapter,
    PalAdapterInfo* info);

/**
 * @brief Gets capabilities of an adapter.
 *
 * Valid Usage:
 * - [INVALID_ARGUMENT] `adapter` and `caps` must not be `nullptr`.
 *
 * @param[in] adapter Adapter to get its capabilities.
 * @param[out] caps Output struct to receive the adapter capabilities.
 *
 * @thread-safety `caps` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palEnumerateAdapters
 */
PAL_API void PAL_CALL palGetAdapterCapabilities(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps);

/**
 * @brief Gets the supported features of an adapter.
 *
 * @param[in] adapter Adapter to get its features.
 * @return Adapter features on success or `0` on failure.
 *
 * @thread-safety Thread safe.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palEnumerateAdapters
 */
PAL_API PalAdapterFeatures PAL_CALL palGetAdapterFeatures(PalAdapter* adapter);

/**
 * @brief Gets the highest supported shader target for an adapter.
 *
 * This function gets the highest supported shader target per shader format
 * on the specified adapter.
 *
 * The returned shader target is encoded with `PAL_MAKE_SHADER_TARGET` constant.
 * Use `PAL_SHADER_TARGET_MAJOR` and `PAL_SHADER_TARGET_MINOR` to get the major and
 * minor parts of the target.
 *
 * Valid Usage:
 * - [SHADER_FORMAT_MULTIPLE_BITS] `shaderFormat` must have only a single bit set.
 *
 * @param[in] adapter Adapter to query its highest shader target.
 * @param[in] shaderFormat Shader format. Must only have a single bit set.
 * @return Highest supported shader target, or `0` if the format is unsupported.
 *
 * @thread-safety Thread safe.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palEnumerateAdapters
 */
PAL_API uint32_t PAL_CALL palGetHighestSupportedShaderTarget(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat);

/**
 * @brief Gets native handle capabilities of an adapter.
 *
 * This function returns a mask of all supported native handle types of an adapter.
 * A specific handle type may be check with @ref palIsSupported().
 *
 * Valid Usage:
 * - [VTABLE_VERSION_UNSUPPORTED] `adapter` must support @ref PAL_GRAPHICS_BACKEND_VTABLE_VERSION_3 or later.
 *
 * @param[in] adapter Adapter to qet its native handle capabilities.
 * @return Adapter native handle capabilities on success or `0` on failure.
 *
 * @thread-safety Thread safe.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 *
 * @sa palIsSupported
 * @sa palGetNativeHandle
 */
PAL_API uint32_t PAL_CALL palGetNativeHandleCapabilities(PalAdapter* adapter);

/**
 * @brief Gets the underlying backend native handle for a PAL graphics object.
 *
 * This function extracts the backend-specific handle (such as a Vulkan handle,
 * Direct3D 12 COM, etc.) from the specified PAL handle. Use @ref PAL_HANDLE_TO_PTR
 * to convert the returned @ref PalNativeHandle to a pointer if needed.
 *
 * Valid Usage:
 * - [VTABLE_VERSION_UNSUPPORTED] The adapter of `handle` must support @ref PAL_GRAPHICS_BACKEND_VTABLE_VERSION_3 or
 *   later.
 * - [NATIVE_HANDLE_TYPE_UNSUPPORTED] `type` must be a valid @ref PalNativeHandleType supported by the adapter of
 *   `handle`.
 * - [NATIVE_HANDLE_MISMATCH] `handle` must be a valid PAL handle matching `type`.
 *
 * @param[in] type Type of native handle to extract.
 * @param[in] handle PAL object handle matching `type`.
 * @param[out] nativeHandle Pointer to receive the extracted `PalNativeHandle`.
 * @return `PAL_RESULT_SUCCESS` on success, or an error result code on failure.
 *
 * @thread-safety Thread safe.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 *
 * @sa palGetNativeHandleCapabilities
 * @sa PAL_HANDLE_TO_PTR
 */
PAL_API PalResult PAL_CALL palGetNativeHandle(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle);

#endif // PAL_GRAPHICS_ADAPTER_H