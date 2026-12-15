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

#include "debug_helper.h"
#include <stdarg.h>
#include <stdio.h>

Debug g_Debug = {0};

// clang-format off
static const char* const s_VuidMessages[DEBUG_VUID_COUNT] = {
    [DEBUG_VUID_NONE] = "No validation error.",
    [DEBUG_VUID_SHUTDOWN_UNFREED_OBJECTS] = "PAL specification requires all devices, surfaces, and child objects to be destroyed before shutdown (%u remaining).",
    [DEBUG_VUID_GET_HIGHEST_SHADER_TARGET_MULTIPLE_BITS] = "PAL specification requires shaderFormat (0x%x) to have exactly one bit set.",
    [DEBUG_VUID_GET_HIGHEST_SHADER_TARGET_UNSUPPORTED_FORMAT] = "PAL specification requires shaderFormat (0x%x) to be supported by adapter (%p).",
    [DEBUG_VUID_ADAPTER_VTABLE3_REQUIRED] = "PAL specification requires adapter (%p) to support PAL_GRAPHICS_BACKEND_VTABLE_VERSION_3 or later for this operation.",
    [DEBUG_VUID_CREATE_DEVICE_UNSUPPORTED_FEATURES] = "PAL specification requires all requested device features (0x%llx) to be supported by adapter (%p).",
    [DEBUG_VUID_DESTROY_DEVICE_UNFREED_CHILDREN] = "PAL specification requires all child objects belonging to device (%p) to be destroyed before destroying the device (%u remaining).",
    [DEBUG_VUID_ALLOCATE_MEMORY_UNSUPPORTED_TYPE] = "PAL specification requires memory type (%u) to be a valid supported PalMemoryType (< %u).",
    [DEBUG_VUID_ALLOCATE_MEMORY_INVALID_MASK] = "PAL specification requires memory type (%u) to be compatible with resource memoryMask (0x%llx).",

    [DEBUG_VUID_ALLOCATE_MEMORY_ZERO_SIZE] = "PAL specification requires allocation size to be greater than 0.",
    [DEBUG_VUID_BIND_MEMORY_ALREADY_BOUND] = "PAL specification requires resource (%p) not to have device memory already bound.",
    [DEBUG_VUID_BIND_MEMORY_INCOMPATIBLE_MASK] = "PAL specification requires memory (%p) mask (0x%llx) and type (%u) to match resource (%p) requirements (mask: 0x%llx, supportedTypes: 0x%x).",
    [DEBUG_VUID_MAP_MEMORY_NOT_HOST_VISIBLE] = "PAL specification requires buffer (%p) memory to be PAL_MEMORY_TYPE_CPU_UPLOAD or PAL_MEMORY_TYPE_CPU_READBACK before mapping.",
    [DEBUG_VUID_QUEUE_VTABLE2_REQUIRED] = "PAL specification requires queue (%p) backend to support PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2 or later for this operation.",
    [DEBUG_VUID_CREATE_QUEUE_EXCEEDS_LIMIT] = "PAL specification requires queue count for type (%u) on device (%p) not to exceed adapter limit (%u).",
    [DEBUG_VUID_CREATE_IMAGE_EXCEEDS_LIMITS] = "PAL specification requires image extent (%ux%ux%u), mipLevels (%u), arrayLayers (%u), and sampleCount (%u) to stay within adapter limits.",
    [DEBUG_VUID_BIND_IMAGE_MEMORY_REQUIREMENTS_MISMATCH] = "PAL specification requires memory offset (%llu) and size (%llu) for image (%p) to satisfy alignment (%llu) and required size (%llu).",
    [DEBUG_VUID_CREATE_IMAGE_VIEW_INCOMPATIBLE_TYPE] = "PAL specification requires image view type (%u) to be compatible with image (%p) type (%u).",
    [DEBUG_VUID_CREATE_IMAGE_VIEW_CUBE_ARRAY_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_IMAGE_VIEW_CUBE_ARRAY to be enabled on device (%p) to create a cube array image view.",

    [DEBUG_VUID_CREATE_SAMPLER_ANISOTROPY_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY to be enabled on device (%p) when enableAnisotropy is PAL_TRUE.",
    [DEBUG_VUID_QUERY_SAMPLER_ANISOTROPY_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY to be enabled on device (%p) to query anisotropy capabilities.",
    [DEBUG_VUID_CREATE_SHADER_FEATURE_REQUIRED] = "PAL specification requires the corresponding shader feature flag (0x%llx) to be enabled on device (%p) for shader stage (%u).",
    [DEBUG_VUID_QUERY_MESH_SHADER_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_MESH_SHADER to be enabled on device (%p) to query mesh shader capabilities.",
    [DEBUG_VUID_RESET_FENCE_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_FENCE_RESET to be enabled on device (%p) before resetting fence (%p).",
    [DEBUG_VUID_CREATE_SEMAPHORE_TIMELINE_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE to be enabled on device (%p) to create a timeline semaphore.",
    [DEBUG_VUID_WAIT_SEMAPHORE_NOT_TIMELINE] = "PAL specification requires semaphore (%p) to be a timeline semaphore for host wait operations.",
    [DEBUG_VUID_SIGNAL_SEMAPHORE_NOT_TIMELINE] = "PAL specification requires semaphore (%p) to be a timeline semaphore for signal operations.",
    [DEBUG_VUID_GET_SEMAPHORE_VALUE_NOT_TIMELINE] = "PAL specification requires semaphore (%p) to be a timeline semaphore to query its counter value.",
    [DEBUG_VUID_DESTROY_SYNC_OBJECT_IN_USE] = "PAL specification requires synchronization object (%p) not to be in use by a pending queue submission when destroyed.",

    [DEBUG_VUID_DESTROY_COMMAND_POOL_UNFREED_BUFFERS] = "PAL specification requires all command buffers allocated from command pool (%p) to be freed before destroying the pool (%u remaining).",
    [DEBUG_VUID_SUBMIT_COMMAND_BUFFER_STILL_RECORDING] = "PAL specification requires command buffer (%p) to be in the executable state (not recording) before submission.",
    [DEBUG_VUID_CMD_NOT_IN_RECORDING_STATE] = "PAL specification requires command buffer (%p) to be in the recording state before recording commands.",
    [DEBUG_VUID_CMD_BEGIN_INVALID_STATE] = "PAL specification requires command buffer (%p) to be in the initial or reset state before calling palCmdBegin.",
    [DEBUG_VUID_CMD_BEGIN_SECONDARY_RENDER_PASS_FORBIDDEN] = "PAL specification forbids secondary command buffer (%p) from beginning or ending a rendering pass.",
    [DEBUG_VUID_CMD_BEGIN_SECONDARY_LAYOUT_MISMATCH] = "PAL specification requires secondary command buffer (%p) rendering layout info to match the active rendering pass.",
    [DEBUG_VUID_CMD_BEGIN_SECONDARY_COMPUTE_NON_NULL_INFO] = "PAL specification requires info to be nullptr when beginning a secondary command buffer (%p) executed outside a rendering pass.",
    [DEBUG_VUID_CMD_SECONDARY_FORBIDDEN_COMMAND] = "PAL specification forbids recording this command into secondary command buffer (%p).",
    [DEBUG_VUID_CMD_END_NOT_RECORDING] = "PAL specification requires command buffer (%p) to be in the recording state before calling palCmdEnd.",
    [DEBUG_VUID_CMD_EXECUTE_PRIMARY_INVALID] = "PAL specification requires command buffer (%p) to be PAL_COMMAND_BUFFER_TYPE_PRIMARY and in the recording state.",

    [DEBUG_VUID_CMD_EXECUTE_SECONDARY_INVALID] = "PAL specification requires secondary command buffer (%p) to be PAL_COMMAND_BUFFER_TYPE_SECONDARY and in the executable state.",
    [DEBUG_VUID_CMD_EXECUTE_SECONDARY_RENDER_PASS_MISMATCH] = "PAL specification requires secondary command buffer (%p) rendering layout to match the active rendering pass in primary command buffer (%p).",
    [DEBUG_VUID_CMD_EXECUTE_SECONDARY_OUTSIDE_RENDER_PASS_REQUIRED] = "PAL specification requires secondary command buffer (%p) begun with nullptr info to be executed outside a rendering pass.",
    [DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS] = "PAL specification requires an active rendering pass in command buffer (%p) before recording draw commands.",
    [DEBUG_VUID_CMD_DISPATCH_INSIDE_RENDER_PASS] = "PAL specification requires dispatch commands in command buffer (%p) to be recorded outside a rendering pass.",
    [DEBUG_VUID_CMD_COPY_MISSING_USAGE_FLAGS] = "PAL specification requires source (%p) and destination (%p) resources to have TRANSFER_SRC and TRANSFER_DST usage flags.",
    [DEBUG_VUID_CMD_SET_FSR_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE to be enabled on device (%p) to set fragment shading rate.",
    [DEBUG_VUID_CMD_DRAW_MESH_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_MESH_SHADER to be enabled on device (%p) to record mesh draw commands.",
    [DEBUG_VUID_CMD_DRAW_MESH_INDIRECT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_MESH_SHADER and PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH to be enabled on device (%p) for indirect mesh draws.",
    [DEBUG_VUID_CMD_DRAW_MESH_INDIRECT_COUNT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_MESH_SHADER and PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH_COUNT to be enabled on device (%p) for indirect count mesh draws.",

    [DEBUG_VUID_CMD_PIPELINE_NOT_BOUND] = "PAL specification requires a compatible pipeline to be bound in command buffer (%p) before recording this command.",
    [DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE] = "PAL specification requires indirect argument buffer (%p) to be created with PAL_BUFFER_USAGE_INDIRECT.",
    [DEBUG_VUID_CMD_BUILD_AS_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_RAY_TRACING to be enabled on device (%p) to build acceleration structures.",
    [DEBUG_VUID_CMD_DRAW_INDIRECT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_INDIRECT_DRAW to be enabled on device (%p) for indirect draw commands.",
    [DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT to be enabled on device (%p) for indirect count draw commands.",
    [DEBUG_VUID_CMD_AS_BARRIER_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_RAY_TRACING to be enabled on device (%p) to issue acceleration structure barriers.",
    [DEBUG_VUID_CMD_OWNERSHIP_TRANSFER_VTABLE2_REQUIRED] = "PAL specification requires command buffer (%p) backend to support PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2 or later for ownership transfers.",
    [DEBUG_VUID_CMD_DISPATCH_BASE_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_DISPATCH_BASE to be enabled on device (%p) to record dispatch base commands.",
    [DEBUG_VUID_CMD_DISPATCH_INDIRECT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH to be enabled on device (%p) to record dispatch indirect commands.",
    [DEBUG_VUID_CMD_TRACE_RAYS_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_RAY_TRACING to be enabled on device (%p) to trace rays.",

    [DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_RAY_TRACING and PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING to be enabled on device (%p) for indirect ray tracing.",
    [DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_CPU_UPLOAD_FORBIDDEN] = "PAL specification forbids indirect ray tracing argument buffer (%p) from using PAL_MEMORY_TYPE_CPU_UPLOAD.",
    [DEBUG_VUID_CMD_BIND_DESCRIPTOR_SET_INCOMPATIBLE_LAYOUT] = "PAL specification requires descriptor set (%p) layout to be compatible with pipeline layout (%p) at set index (%u).",
    [DEBUG_VUID_CMD_SET_CULL_MODE_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE to be enabled on device (%p) to dynamically set cull mode.",
    [DEBUG_VUID_CMD_SET_FRONT_FACE_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE to be enabled on device (%p) to dynamically set front face.",
    [DEBUG_VUID_CMD_SET_PRIMITIVE_TOPOLOGY_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY to be enabled on device (%p) to dynamically set primitive topology.",
    [DEBUG_VUID_CMD_SET_DEPTH_TEST_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE to be enabled on device (%p) to dynamically set depth test enable.",
    [DEBUG_VUID_CMD_SET_DEPTH_WRITE_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE to be enabled on device (%p) to dynamically set depth write enable.",
    [DEBUG_VUID_CMD_SET_STENCIL_OP_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP to be enabled on device (%p) to dynamically set stencil operations.",
    [DEBUG_VUID_CREATE_BUFFER_ZERO_SIZE] = "PAL specification requires buffer size to be greater than 0.",

    [DEBUG_VUID_CREATE_BUFFER_BDA_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS to be enabled on device (%p) to use PAL_BUFFER_USAGE_DEVICE_ADDRESS.",
    [DEBUG_VUID_CREATE_BUFFER_RT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_RAY_TRACING to be enabled on device (%p) for acceleration structure buffer usage flags (0x%x).",
    [DEBUG_VUID_CREATE_BUFFER_INDIRECT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_INDIRECT_DRAW or PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH to be enabled on device (%p) for PAL_BUFFER_USAGE_INDIRECT.",
    [DEBUG_VUID_BIND_BUFFER_MEMORY_REQUIREMENTS_MISMATCH] = "PAL specification requires memory offset (%llu) and size (%llu) for buffer (%p) to satisfy alignment (%llu) and required size (%llu).",
    [DEBUG_VUID_MAP_BUFFER_NO_MEMORY_BOUND] = "PAL specification requires device memory to be bound to buffer (%p) before mapping.",
    [DEBUG_VUID_MAP_BUFFER_OUT_OF_BOUNDS] = "PAL specification requires map offset (%llu) + size (%llu) not to exceed buffer size (%llu) for buffer (%p).",
    [DEBUG_VUID_UNMAP_BUFFER_NOT_MAPPED] = "PAL specification requires buffer (%p) to be currently mapped before calling palUnmapBuffer.",
    [DEBUG_VUID_GET_BUFFER_BDA_MISSING_USAGE] = "PAL specification requires buffer (%p) to be created with PAL_BUFFER_USAGE_DEVICE_ADDRESS to query its device address.",
    [DEBUG_VUID_ALLOCATE_DESCRIPTOR_SET_INDEXING_MISMATCH] = "PAL specification requires descriptor indexing enablement on layout (%p) to match descriptor pool (%p).",
    [DEBUG_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_MISMATCH] = "PAL specification requires all resources in descriptor write to belong to the same device (%p) as descriptor set (%p).",

    [DEBUG_VUID_UPDATE_DESCRIPTOR_SET_NULL_DESCRIPTOR_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_NULL_DESCRIPTORS to be enabled on device (%p) to write a NULL handle into descriptor set (%p).",
    [DEBUG_VUID_QUERY_DESCRIPTOR_INDEXING_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING to be enabled on device (%p) to query descriptor indexing capabilities.",
    [DEBUG_VUID_CREATE_GFX_PIPELINE_POLYGON_LINE_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_POLYGON_MODE_LINE to be enabled on device (%p) when polygonMode is PAL_POLYGON_MODE_LINE.",
    [DEBUG_VUID_CREATE_GFX_PIPELINE_SAMPLE_SHADING_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_SAMPLE_RATE_SHADING to be enabled on device (%p) when enableSampleShading is PAL_TRUE.",
    [DEBUG_VUID_CREATE_GFX_PIPELINE_MULTIVIEW_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_MULTI_VIEW to be enabled on device (%p) when renderingLayout->viewCount > 1.",
    [DEBUG_VUID_CREATE_GFX_PIPELINE_FSR_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE to be enabled on device (%p) when fragmentShadingRateState is non-null.",
    [DEBUG_VUID_CREATE_RT_PIPELINE_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_RAY_TRACING to be enabled on device (%p) to create a ray tracing pipeline.",
    [DEBUG_VUID_QUERY_MULTIVIEW_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_MULTI_VIEW to be enabled on device (%p) to query multi-view capabilities.",
    [DEBUG_VUID_QUERY_MULTIVIEWPORT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_MULTI_VIEWPORT to be enabled on device (%p) to query multi-viewport capabilities.",
    [DEBUG_VUID_QUERY_RT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_RAY_TRACING to be enabled on device (%p) to query ray tracing capabilities.",

    [DEBUG_VUID_QUERY_DEPTH_STENCIL_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE to be enabled on device (%p) to query depth/stencil capabilities.",
    [DEBUG_VUID_QUERY_FSR_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE to be enabled on device (%p) to query fragment shading rate capabilities.",
    [DEBUG_VUID_AS_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_RAY_TRACING to be enabled on device (%p) for acceleration structure operations.",
    [DEBUG_VUID_CREATE_SBT_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_RAY_TRACING to be enabled on device (%p) to create a shader binding table.",
    [DEBUG_VUID_CREATE_SBT_RECORD_COUNT_MISMATCH] = "PAL specification requires shader binding table recordCount (%u) to match ray tracing pipeline (%p) shaderGroupCount (%u).",
    [DEBUG_VUID_SWAPCHAIN_FEATURE_REQUIRED] = "PAL specification requires PAL_ADAPTER_FEATURE_SWAPCHAIN to be enabled on device (%p) for surface and swapchain operations.",
    [DEBUG_VUID_CREATE_SWAPCHAIN_QUEUE_NOT_GRAPHICS] = "PAL specification requires queue (%p) to be a graphics queue (PAL_QUEUE_TYPE_GRAPHICS) to create a swapchain.",
    [DEBUG_VUID_GET_SWAPCHAIN_IMAGE_INDEX_OUT_OF_BOUNDS] = "PAL specification requires swapchain image index (%u) to be less than swapchain (%p) imageCount (%u).",
    [DEBUG_VUID_PRESENT_IMAGE_INDEX_OUT_OF_BOUNDS] = "PAL specification requires present imageIndex (%u) to be less than swapchain (%p) imageCount (%u).",
    [DEBUG_VUID_RESIZE_SWAPCHAIN_IMAGES_IN_USE] = "PAL specification requires all acquired images from swapchain (%p) to be presented before resizing.",

    [DEBUG_VUID_RESIZE_SWAPCHAIN_UNFREED_IMAGE_VIEWS] = "PAL specification requires all image views created from swapchain (%p) images to be destroyed before resizing (%u remaining).",
    [DEBUG_VUID_GET_NATIVE_HANDLE_TYPE_UNSUPPORTED] = "PAL specification requires handleType (%u) to be supported by the object's adapter (caps: 0x%llx).",
    [DEBUG_VUID_GET_NATIVE_HANDLE_INVALID_OBJECT] = "PAL specification requires object (%p) to be a valid, non-null handle compatible with native handle type (%u)."
};
// clang-format on

static void logDebugMessageArgs(
    PalDebugMessageSeverity severity,
    PalDebugMessageType type,
    const char* funcName,
    const char* fmt,
    va_list args)
{
    // clang-format off
    if (!g_Debug.debugger.callback                                                               ||
        (severity == PAL_DEBUG_MESSAGE_SEVERITY_INFO && g_Debug.debugger.denyInfoSeverity)       ||
        (severity == PAL_DEBUG_MESSAGE_SEVERITY_WARNING && g_Debug.debugger.denyWarningSeverity) ||
        (severity == PAL_DEBUG_MESSAGE_SEVERITY_ERROR && g_Debug.debugger.denyErrorSeverity)     ||
        (type == PAL_DEBUG_MESSAGE_TYPE_GENERAL && g_Debug.debugger.denyGeneral)                 ||
        (type == PAL_DEBUG_MESSAGE_TYPE_VALIDATION && g_Debug.debugger.denyValidation)           ||
        (type == PAL_DEBUG_MESSAGE_TYPE_PERFORMANCE && g_Debug.debugger.denyPerformance)) {
        return;
    }
    // clang-format on

    char fullMessage[512];
    int offset = snprintf(fullMessage, sizeof(fullMessage), "%s: ", funcName ? funcName : "PAL");
    if (offset < 0) {
        offset = 0;
    }

    if ((size_t)offset < sizeof(fullMessage)) {
        formatMsgArgs(fmt ? fmt : "", args, fullMessage + offset, sizeof(fullMessage) - (size_t)offset);
    }

    g_Debug.debugger.callback(g_Debug.debugger.userData, severity, type, fullMessage);
}

void logDebugMessage(
    PalDebugMessageSeverity severity,
    PalDebugMessageType type,
    const char* funcName,
    const char* fmt,
    ...)
{
    va_list args;
    va_start(args, fmt);
    logDebugMessageArgs(severity, type, funcName, fmt, args);
    va_end(args);
}

void logValidationMessage(
    const char* funcName,
    DebugVuid vuid,
    ...)
{
    const char* fmt = (vuid > DEBUG_VUID_NONE && vuid < DEBUG_VUID_COUNT && s_VuidMessages[vuid])
                          ? s_VuidMessages[vuid]
                          : s_VuidMessages[DEBUG_VUID_NONE];

    va_list args;
    va_start(args, vuid);
    logDebugMessageArgs(PAL_DEBUG_MESSAGE_SEVERITY_ERROR, PAL_DEBUG_MESSAGE_TYPE_VALIDATION, funcName, fmt, args);
    va_end(args);
}