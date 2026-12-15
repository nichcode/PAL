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

#include "pal2/opengl/context.h"
#include "backend_opengl.h"

PalResult PAL_CALL palCreateGLContext(
    const PalGLContextCreateInfo* info,
    PalGLContext** context)
{
    if (!g_GLInitialized) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!info || !info->fbConfig || !info->window || !context) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->profile >= PAL_GL_PROFILE_COUNT || info->reset >= PAL_GL_CONTEXT_RESET_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->release >= PAL_GL_RELEASE_BEHAVIOR_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return g_GLBackend->createContext(info, context);
}

void PAL_CALL palDestroyGLContext(PalGLContext* context)
{
    if (!g_GLInitialized || !context) {
        return;
    }

    g_GLBackend->destroyContext(context);
}

PalResult PAL_CALL palMakeContextCurrent(
    const PalGLWindow* window,
    PalGLContext* context)
{
    if (!g_GLInitialized) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (context && !window) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return g_GLBackend->makeContextCurrent(window, context);
}

PalResult PAL_CALL palSwapBuffers(
    const PalGLWindow* window,
    PalGLContext* context)
{
    if (!g_GLInitialized) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!window || !context) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return g_GLBackend->swapBuffers(window, context);
}

void PAL_CALL palSetSwapInterval(int32_t interval)
{
    if (!g_GLInitialized) {
        return;
    }

    g_GLBackend->setSwapInterval(interval);
}