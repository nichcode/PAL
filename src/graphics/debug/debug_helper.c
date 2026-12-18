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
#include "shared.h"
#include <stdio.h>
#include <string.h>

static const char* s_AdapterFeatureNames[] = {
    [1] = "PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY",
    [2] = "PAL_ADAPTER_FEATURE_SAMPLE_RATE_SHADING",
    [3] = "PAL_ADAPTER_FEATURE_MULTI_VIEWPORT",
    [4] = "PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE",
    [5] = "PAL_ADAPTER_FEATURE_TESSELLATION_SHADER",
    [6] = "PAL_ADAPTER_FEATURE_GEOMETRY_SHADER",
    [7] = "PAL_ADAPTER_FEATURE_SHADER_FLOAT16",
    [8] = "PAL_ADAPTER_FEATURE_SHADER_FLOAT64",
    [9] = "PAL_ADAPTER_FEATURE_SHADER_INT16",
    [10] = "PAL_ADAPTER_FEATURE_SHADER_INT64",
    [11] = "PAL_ADAPTER_FEATURE_RAY_TRACING",
    [12] = "PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING",
    [13] = "PAL_ADAPTER_FEATURE_MESH_SHADER",
    [14] = "PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE",
    [15] = "PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING",
    [16] = "PAL_ADAPTER_FEATURE_SWAPCHAIN",
    [17] = "PAL_ADAPTER_FEATURE_MULTI_VIEW",
    [18] = "PAL_ADAPTER_FEATURE_IMAGE_VIEW_CUBE_ARRAY",
    [19] = "PAL_ADAPTER_FEATURE_FENCE_RESET",
    [20] = "PAL_ADAPTER_FEATURE_POLYGON_MODE_LINE",
    [21] = "PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE",
    [22] = "PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE",
    [23] = "PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY",
    [24] = "PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE",
    [25] = "PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE",
    [26] = "PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP",
    [27] = "PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE",
    [28] = "PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE_ATTACHMENT",
    [29] = "PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS",
    [30] = "PAL_ADAPTER_FEATURE_INDIRECT_DRAW",
    [31] = "PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH",
    [32] = "PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT",
    [33] = "PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH",
    [34] = "PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH_COUNT",
    [35] = "PAL_ADAPTER_FEATURE_DISPATCH_BASE",
    [36] = "PAL_ADAPTER_FEATURE_NULL_DESCRIPTORS",
    [37] = "PAL_ADAPTER_FEATURE_RAY_QUERY",
};

static void formatAdapterFeatures(
    PalAdapterFeatures features,
    char* buffer,
    size_t bufferSize)
{
    size_t offset = 0;
    buffer[0] = '\0';

    for (uint32_t bit = 1; bit <= 37; bit++) {
        if ((features & (1ULL << bit)) != 0) {
            int written = snprintf(
                buffer + offset,
                bufferSize - offset,
                "%s%s",
                offset > 0 ? ", " : "",
                s_AdapterFeatureNames[bit]);

            if (written < 0 || (size_t)written >= bufferSize - offset) {
                break;
            }

            offset += (size_t)written;
        }
    }
}

static PalBool isMessageAllowed(PalDebugMessageSeverity severity)
{
    if (!g_Debug.debugger.callback || g_Debug.debugger.denyValidation) {
        return PAL_FALSE;
    }

    if (severity == PAL_DEBUG_MESSAGE_SEVERITY_ERROR && g_Debug.debugger.denyErrorSeverity) {
        return PAL_FALSE;
    }

    if (severity == PAL_DEBUG_MESSAGE_SEVERITY_WARNING && g_Debug.debugger.denyWarningSeverity) {
        return PAL_FALSE;
    }

    if (severity == PAL_DEBUG_MESSAGE_SEVERITY_INFO && g_Debug.debugger.denyInfoSeverity) {
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

void debugLog(
    PalDebugMessageSeverity severity,
    DebugVuid vuid,
    const char* fmt,
    ...)
{
    if (!isMessageAllowed(severity)) {
        return;
    }

    char msg[1024];
    int offset = snprintf(msg, sizeof(msg), "[%s] %s", debugVuidName(vuid), debugVuidMessage(vuid));
    if (offset < 0) {
        return;
    }

    if (fmt && fmt[0] != '\0' && (size_t)offset < sizeof(msg)) {
        va_list args;
        va_start(args, fmt);
        formatMsgArgs(fmt, args, msg + offset, sizeof(msg) - (size_t)offset);
        va_end(args);
    }

    g_Debug.debugger.callback(g_Debug.debugger.userData, severity, PAL_DEBUG_MESSAGE_TYPE_VALIDATION, msg);
}