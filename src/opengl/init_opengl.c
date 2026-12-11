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

#include "pal2/opengl/init.h"
#include "platform.h"
#include <string.h>

typedef union GLSymbol {
    void* raw;
    PalLibrarySymbol symbol;
} GLSymbol;

PalResult PAL_CALL palInitGL(
    PalGLAPI api,
    const void* instance,
    const PalAllocator* allocator)
{
    if (g_GLInitialized) {
        return PAL_RESULT_SUCCESS;
    }

    if (!instance || api >= PAL_GL_API_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    uint32_t backendCount = 0;
    const GLBackend* const* backends = platformGetGLBackends(&backendCount);
    if (!backends || backendCount == 0) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult lastError = palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    for (uint32_t i = 0; i < backendCount; i++) {
        PalResult result = backends[i]->init(api, instance, allocator);
        if (result == PAL_RESULT_SUCCESS) {
            g_GLBackend = backends[i];
            g_GLInitialized = PAL_TRUE;
            return PAL_RESULT_SUCCESS;
        }

        lastError = result;
    }

    return lastError;
}

void PAL_CALL palShutdownGL(void)
{
    if (g_GLInitialized == PAL_FALSE) {
        return;
    }

    g_GLBackend->shutdown();
    g_GLBackend = nullptr;
    g_GLInitialized = PAL_FALSE;
    memset(&g_GLInfo, 0, sizeof(PalGLInfo));
}

const PalGLInfo* PAL_CALL palGetGLInfo(void)
{
    if (g_GLInitialized) {
        return &g_GLInfo;
    }
    return nullptr;
}

PalLibrarySymbol PAL_CALL palGetGLProcAddress(const char* name)
{
    if (!g_GLInitialized || !name) {
        return nullptr;
    }

    GLSymbol sym;
    sym.raw = g_GLBackend->getProcAddress(name);
    if (sym.raw) {
        return sym.symbol;
    }

    return nullptr;
}

const PalBool* PAL_CALL palGetSupportedGLAPIs(const void* instance)
{
    if (!instance) {
        return nullptr;
    }

    uint32_t backendCount = 0;
    const GLBackend* const* backends = platformGetGLBackends(&backendCount);
    if (!backends || backendCount == 0) {
        return nullptr;
    }

    static PalBool s_SupportedAPIs[PAL_GL_API_COUNT];
    memset(s_SupportedAPIs, 0, sizeof(s_SupportedAPIs));

    PalBool anySuccess = PAL_FALSE;
    for (uint32_t i = 0; i < backendCount; i++) {
        const PalBool* supported = backends[i]->getSupportedAPIs(instance);
        if (supported) {
            anySuccess = PAL_TRUE;
            for (uint32_t api = 0; api < PAL_GL_API_COUNT; api++) {
                if (supported[api]) {
                    s_SupportedAPIs[api] = PAL_TRUE;
                }
            }
        }
    }

    return anySuccess ? s_SupportedAPIs : nullptr;
}