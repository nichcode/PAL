/**
 * @file debug.h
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

#ifndef PAL_GRAPHICS_DEBUG_H
#define PAL_GRAPHICS_DEBUG_H

#include "pal2/core/base.h"

/**
 * @typedef PalDebugMessageSeverity
 * @brief Debug message severity.
 *
 * Identifies how severe a debug message is.
 *
 * All values of this type follow the format `PAL_DEBUG_MESSAGE_SEVERITY_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalDebugMessageSeverity;

/**
 * @typedef PalDebugMessageType
 * @brief Debug message type.
 *
 * Identifies the category of a debug message.
 *
 * All values of this type follow the format `PAL_DEBUG_MESSAGE_TYPE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalDebugMessageType;

/**
 * @typedef PalVuid
 * @brief Debug message vuid.
 *
 * Identifies the vuid of the debug message.
 *
 * All values of this type follow the format `PAL_VUID_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef uint32_t PalVuid;

/**
 * @typedef PalDebugCallback
 * @brief Debug callback function.
 *
 * `msg` is only valid for the duration of the callback and must not be modified or freed by the callback;
 * the memory is owned by PAL.
 *
 * The callback may be called concurrently from multiple threads, so the implementation must be thread safe.
 *
 * The function signature should look like this:
 * @code
 * void PAL_CALL debugCallback(
 *     void* userData,
 *     PalDebugMessageSeverity severity,
 *     PalDebugMessageType type,
 *     const char* msg);
 * @endcode
 *
 * @param[in] userData User-defined data passed to the callback, or `nullptr`.
 * @param[in] severity Message severity.
 * @param[in] type Message type.
 * @param[in] msg Debug message (NULL-terminated UTF-8 string).
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palInitGraphics
 */
typedef void(PAL_CALL* PalDebugCallback)(
    void* userData,
    PalDebugMessageSeverity severity,
    PalDebugMessageType type,
    const char* msg);

/**
 * @defgroup debug_msg_severities Debug Message Severities
 * @ingroup pal_graphics
 * @{
 */
#define PAL_DEBUG_MESSAGE_SEVERITY_INFO 0    /**< Informational message. */
#define PAL_DEBUG_MESSAGE_SEVERITY_WARNING 1 /**< Warning message. */
#define PAL_DEBUG_MESSAGE_SEVERITY_ERROR 2   /**< Error message. */
#define PAL_DEBUG_MESSAGE_SEVERITY_COUNT 3   /**< Number of debug message severities. */
/** @} */

/**
 * @defgroup debug_msg_types Debug Message Types
 * @ingroup pal_graphics
 * @{
 */
#define PAL_DEBUG_MESSAGE_TYPE_GENERAL 0     /**< General message. */
#define PAL_DEBUG_MESSAGE_TYPE_VALIDATION 1  /**< Validation message. */
#define PAL_DEBUG_MESSAGE_TYPE_PERFORMANCE 2 /**< Performance message. */
#define PAL_DEBUG_MESSAGE_TYPE_COUNT 3       /**< Number of debug message types. */
/** @} */

/**
 * @defgroup debug_msg_vuids Debug Message Vuids
 * @ingroup pal_graphics
 * @{
 */
#define PAL_VUID_NONE 0
#define PAL_VUID_INIT_EXCEED_MAX_CUSTOM_BACKENDS 1
#define PAL_VUID_SHUTDOWN_UNFREED_OBJECTS 2
#define PAL_VUID_ENUMERATE_ADAPTERS_NOT_INITIALIZED 3
#define PAL_VUID_GET_HIGHEST_SHADER_TARGET_MULTIPLE_BITS 4
#define PAL_VUID_GET_HIGHEST_SHADER_TARGET_UNSUPPORTED_FORMAT 5
#define PAL_VUID_CREATE_DEVICE_UNSUPPORTED_FEATURES 6
#define PAL_VUID_DESTROY_DEVICE_UNFREED_CHILDREN 7
#define PAL_VUID_ALLOCATE_MEMORY_UNSUPPORTED_TYPE 8
#define PAL_VUID_ALLOCATE_MEMORY_INVALID_MASK 9
#define PAL_VUID_ALLOCATE_MEMORY_ZERO_SIZE 10
#define PAL_VUID_BIND_MEMORY_ALREADY_BOUND 11
#define PAL_VUID_MAP_MEMORY_NOT_HOST_VISIBLE 12
#define PAL_VUID_QUEUE_VTABLE2_REQUIRED 13
#define PAL_VUID_CREATE_IMAGE_EXCEEDS_LIMITS 14
#define PAL_VUID_BIND_IMAGE_MEMORY_REQUIREMENTS_MISMATCH 15
#define PAL_VUID_CREATE_IMAGE_VIEW_INCOMPATIBLE_TYPE 16
#define PAL_VUID_CREATE_IMAGE_VIEW_CUBE_ARRAY_FEATURE_REQUIRED 17
#define PAL_VUID_CREATE_SAMPLER_ANISOTROPY_FEATURE_REQUIRED 18
#define PAL_VUID_QUERY_SAMPLER_ANISOTROPY_FEATURE_REQUIRED 19
#define PAL_VUID_QUERY_MESH_SHADER_FEATURE_REQUIRED 20
#define PAL_VUID_RESET_FENCE_FEATURE_REQUIRED 21
#define PAL_VUID_CREATE_SEMAPHORE_TIMELINE_FEATURE_REQUIRED 22
#define PAL_VUID_WAIT_SEMAPHORE_NOT_TIMELINE 23
#define PAL_VUID_GET_SEMAPHORE_VALUE_NOT_TIMELINE 24
#define PAL_VUID_DESTROY_SYNC_OBJECT_IN_USE 25
#define PAL_VUID_DESTROY_COMMAND_POOL_UNFREED_BUFFERS 26
#define PAL_VUID_SUBMIT_COMMAND_BUFFER_STILL_RECORDING 27
#define PAL_VUID_CMD_NOT_IN_RECORDING_STATE 28
#define PAL_VUID_CMD_BEGIN_INVALID_STATE 29
#define PAL_VUID_CMD_BEGIN_SECONDARY_RENDER_PASS_FORBIDDEN 30
#define PAL_VUID_CMD_BEGIN_SECONDARY_LAYOUT_MISMATCH 31
#define PAL_VUID_CMD_BEGIN_SECONDARY_COMPUTE_NON_NULL_INFO 32
#define PAL_VUID_CMD_SECONDARY_FORBIDDEN_COMMAND 33
#define PAL_VUID_CMD_END_NOT_RECORDING 34
#define PAL_VUID_CMD_EXECUTE_PRIMARY_INVALID 35
#define PAL_VUID_CMD_EXECUTE_SECONDARY_INVALID 36
#define PAL_VUID_CMD_EXECUTE_SECONDARY_RENDER_PASS_MISMATCH 37
#define PAL_VUID_CMD_EXECUTE_SECONDARY_OUTSIDE_RENDER_PASS_REQUIRED 38
#define PAL_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS 39
#define PAL_VUID_CMD_DISPATCH_INSIDE_RENDER_PASS 40
#define PAL_VUID_CMD_COPY_MISSING_USAGE_FLAGS 41
#define PAL_VUID_CMD_SET_FSR_FEATURE_REQUIRED 42
#define PAL_VUID_CMD_DRAW_MESH_FEATURE_REQUIRED 43
#define PAL_VUID_CMD_DRAW_MESH_INDIRECT_FEATURE_REQUIRED 44
#define PAL_VUID_CMD_DRAW_MESH_INDIRECT_COUNT_FEATURE_REQUIRED 45
#define PAL_VUID_CMD_PIPELINE_NOT_BOUND 46
#define PAL_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE 47
#define PAL_VUID_CMD_BUILD_AS_FEATURE_REQUIRED 48
#define PAL_VUID_CMD_DRAW_INDIRECT_FEATURE_REQUIRED 49
#define PAL_VUID_CMD_DRAW_INDIRECT_COUNT_FEATURE_REQUIRED 50
#define PAL_VUID_CMD_AS_BARRIER_FEATURE_REQUIRED 51
#define PAL_VUID_CMD_OWNERSHIP_TRANSFER_VTABLE2_REQUIRED 52
#define PAL_VUID_CMD_DISPATCH_BASE_FEATURE_REQUIRED 53
#define PAL_VUID_CMD_DISPATCH_INDIRECT_FEATURE_REQUIRED 54
#define PAL_VUID_CMD_TRACE_RAYS_FEATURE_REQUIRED 55
#define PAL_VUID_CMD_TRACE_RAYS_INDIRECT_FEATURE_REQUIRED 56
#define PAL_VUID_CMD_TRACE_RAYS_INDIRECT_CPU_UPLOAD_FORBIDDEN 57
#define PAL_VUID_CMD_BIND_DESCRIPTOR_SET_INCOMPATIBLE_LAYOUT 58
#define PAL_VUID_CMD_SET_CULL_MODE_FEATURE_REQUIRED 59
#define PAL_VUID_CMD_SET_FRONT_FACE_FEATURE_REQUIRED 60
#define PAL_VUID_CMD_SET_PRIMITIVE_TOPOLOGY_FEATURE_REQUIRED 61
#define PAL_VUID_CMD_SET_DEPTH_TEST_FEATURE_REQUIRED 62
#define PAL_VUID_CMD_SET_DEPTH_WRITE_FEATURE_REQUIRED 63
#define PAL_VUID_CMD_SET_STENCIL_OP_FEATURE_REQUIRED 64
#define PAL_VUID_CREATE_BUFFER_ZERO_SIZE 65
#define PAL_VUID_CREATE_BUFFER_BDA_FEATURE_REQUIRED 66
#define PAL_VUID_CREATE_BUFFER_RT_FEATURE_REQUIRED 67
#define PAL_VUID_CREATE_BUFFER_INDIRECT_FEATURE_REQUIRED 68
#define PAL_VUID_BIND_BUFFER_MEMORY_REQUIREMENTS_MISMATCH 69
#define PAL_VUID_MAP_BUFFER_NO_MEMORY_BOUND 70
#define PAL_VUID_MAP_BUFFER_OUT_OF_BOUNDS 71
#define PAL_VUID_UNMAP_BUFFER_NOT_MAPPED 72
#define PAL_VUID_GET_BUFFER_BDA_MISSING_USAGE 73
#define PAL_VUID_ALLOCATE_DESCRIPTOR_SET_INDEXING_MISMATCH 74
#define PAL_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_MISMATCH 75
#define PAL_VUID_UPDATE_DESCRIPTOR_SET_NULL_DESCRIPTOR_FEATURE_REQUIRED 76
#define PAL_VUID_QUERY_DESCRIPTOR_INDEXING_FEATURE_REQUIRED 77
#define PAL_VUID_CREATE_GFX_PIPELINE_POLYGON_LINE_FEATURE_REQUIRED 78
#define PAL_VUID_CREATE_GFX_PIPELINE_SAMPLE_SHADING_FEATURE_REQUIRED 79
#define PAL_VUID_CREATE_GFX_PIPELINE_MULTIVIEW_FEATURE_REQUIRED 80
#define PAL_VUID_CREATE_GFX_PIPELINE_FSR_FEATURE_REQUIRED 81
#define PAL_VUID_CREATE_RT_PIPELINE_FEATURE_REQUIRED 82
#define PAL_VUID_QUERY_MULTIVIEW_FEATURE_REQUIRED 83
#define PAL_VUID_QUERY_MULTIVIEWPORT_FEATURE_REQUIRED 84
#define PAL_VUID_QUERY_RT_FEATURE_REQUIRED 85
#define PAL_VUID_QUERY_DEPTH_STENCIL_FEATURE_REQUIRED 86
#define PAL_VUID_QUERY_FSR_FEATURE_REQUIRED 87
#define PAL_VUID_AS_FEATURE_REQUIRED 88
#define PAL_VUID_CREATE_SBT_FEATURE_REQUIRED 89
#define PAL_VUID_CREATE_SBT_RECORD_COUNT_MISMATCH 90
#define PAL_VUID_SWAPCHAIN_FEATURE_REQUIRED 91
#define PAL_VUID_CREATE_SWAPCHAIN_QUEUE_NOT_GRAPHICS 92
#define PAL_VUID_GET_SWAPCHAIN_IMAGE_INDEX_OUT_OF_BOUNDS 93
#define PAL_VUID_PRESENT_IMAGE_INDEX_OUT_OF_BOUNDS 94
#define PAL_VUID_RESIZE_SWAPCHAIN_IMAGES_IN_USE 95
#define PAL_VUID_RESIZE_SWAPCHAIN_UNFREED_IMAGE_VIEWS 96
#define PAL_VUID_GET_NATIVE_HANDLE_TYPE_NOT_SINGLE_BIT 97
#define PAL_VUID_GET_NATIVE_HANDLE_TYPE_UNSUPPORTED 98
#define PAL_VUID_GET_NATIVE_HANDLE_INVALID_OBJECT 99
#define PAL_VUID_COUNT 100
/** @} */

/**
 * @struct PalGraphicsDebugger
 * @brief Graphics debugger.
 *
 * Passed to @ref palInitGraphics(). The struct and any state referenced by it are not copied and must
 * remain valid until @ref palShutdownGraphics() is called.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalGraphicsDebugger {
    void* userData;              /**< User-defined data passed to the callback, or `nullptr`. */
    PalDebugCallback callback;   /**< Debug callback function, or `nullptr` to disable debugging. */
    PalBool enableGPUValidation; /**< Whether to enable GPU-based validation. */
    PalBool denyGeneral;         /**< Do not receive general messages. */
    PalBool denyValidation;      /**< Do not receive validation messages. */
    PalBool denyPerformance;     /**< Do not receive performance messages. */
    PalBool denyInfoSeverity;    /**< Do not receive info severity messages. */
    PalBool denyWarningSeverity; /**< Do not receive warning severity messages. */
    PalBool denyErrorSeverity;   /**< Do not receive error severity messages. */
    uint32_t reserved;           /**< Must be set to `0`. */
} PalGraphicsDebugger;

#endif // PAL_GRAPHICS_DEBUG_H