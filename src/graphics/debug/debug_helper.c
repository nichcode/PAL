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

Debug g_Debug = {0};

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

    if ((size_t)offset >= sizeof(msg)) {
        offset = (int)(sizeof(msg) - 1);
    }

    if (fmt && fmt[0] != '\0' && (size_t)offset < sizeof(msg)) {
        va_list args;
        va_start(args, fmt);
        formatMsgArgs(fmt, args, msg + offset, sizeof(msg) - (size_t)offset);
        va_end(args);
    }

    // Append trailing newline for visual spacing after the message
    size_t len = strlen(msg);
    if (len + 1 < sizeof(msg)) {
        msg[len] = '\n';
        msg[len + 1] = '\0';
    } else {
        msg[sizeof(msg) - 2] = '\n';
        msg[sizeof(msg) - 1] = '\0';
    }

    g_Debug.debugger.callback(g_Debug.debugger.userData, severity, PAL_DEBUG_MESSAGE_TYPE_VALIDATION, msg);
}