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

#ifndef OPENGL_PLATFORM_H
#define OPENGL_PLATFORM_H

#include "pal2/opengl/context.h"
#include "pal2/opengl/fbconfig.h"
#include "pal2/opengl/init.h"
#include "shared.h"

/**
 * Platform contract for the opengl module.
 *
 * Every platform must implement every function declared here. A function
 * that says it has the same semantics and rules as a public `pal*` function
 * has only the platform requirements. A function with no public counterpart
 * is documented in full. These rules apply to all of them:
 *
 * - Non-null required pointers, non-zero required sizes/counts, and enum
 *   bounds (`< *_COUNT`) are validated by the caller before reaching the
 *   backend. Do not re-validate them unless explicitly noted.
 * - The backend must validate anything that depends on native driver state,
 *   object state, hardware capabilities, or cross-parameter rules.
 */

/* =========================================================================
 * Init
 * ========================================================================= */

/**
 * This function has the same semantics and rules as palInitGL().
 *
 * Additional rules:
 * - Must validate that `api` is supported for `instance`.
 * - On success, must populate `g_GLInfo`.
 */
typedef PalResult (*InitGLFn)(
    PalGLAPI api,
    const void* instance,
    const PalAllocator* allocator);

/** This function has the same semantics and rules as palShutdownGL(). */
typedef void (*ShutdownGLFn)(void);

/**
 * This function has the same semantics and rules as palGetSupportedGLAPIs().
 *
 * Additional rules:
 * - Must work before `InitGLFn` is called (no allocator is available yet).
 * - The returned array must point to static storage valid until the next call;
 *   do not heap-allocate.
 */
typedef const PalBool* (*GetSupportedGLAPIsFn)(const void* instance);

/** This function has the same semantics and rules as palGetGLProcAddress(). */
typedef void* (*GetGLProcAddressFn)(const char* name);

/* =========================================================================
 * Framebuffer Configuration
 * ========================================================================= */

/** This function has the same semantics and rules as palEnumerateGLFBConfigs(). */
typedef PalResult (*EnumerateGLFBConfigsFn)(
    uint32_t* count,
    PalGLFBConfig* configs);

/* =========================================================================
 * Context
 * ========================================================================= */

/**
 * This function has the same semantics and rules as palCreateGLContext().
 *
 * Additional rules:
 * - `info->shareContext` may be `nullptr`.
 * - Must validate `info->fbConfig` (and its `index`), `info->window` handles,
 *   `info->profile`, requested `major`/`minor` version, and
 *   that `info->shareContext` (if non-null) belongs to the same instance/display.
 */
typedef PalResult (*CreateGLContextFn)(
    const PalGLContextCreateInfo* info,
    PalGLContext** outContext);

/** This function has the same semantics and rules as palDestroyGLContext(). */
typedef void (*DestroyGLContextFn)(PalGLContext* context);

/**
 * This function has the same semantics and rules as palMakeContextCurrent().
 *
 * Additional rules:
 * - Both `window` and `context` may be `nullptr`.
 * - When `context` is not `nullptr`, must validate that `window` is compatible
 *   with `context`.
 */
typedef PalResult (*MakeContextCurrentFn)(
    const PalGLWindow* window,
    PalGLContext* context);

/**
 * This function has the same semantics and rules as palSwapBuffers().
 *
 * Additional rules:
 * - Must validate that `window` and `context` are compatible.
 */
typedef PalResult (*SwapBuffersFn)(
    const PalGLWindow* window,
    PalGLContext* context);

/** This function has the same semantics and rules as palSetSwapInterval(). */
typedef void (*SetSwapIntervalFn)(int32_t interval);

/** A opengl backend. */
typedef struct GLBackend {
    InitGLFn init;
    ShutdownGLFn shutdown;
    EnumerateGLFBConfigsFn enumerateFBConfigs;
    GetSupportedGLAPIsFn getSupportedAPIs;
    GetGLProcAddressFn getProcAddress;

    CreateGLContextFn createContext;
    DestroyGLContextFn destroyContext;
    MakeContextCurrentFn makeContextCurrent;
    SwapBuffersFn swapBuffers;
    SetSwapIntervalFn setSwapInterval;
} GLBackend;

extern const GLBackend* g_GLBackend; /**< Active opengl backend. */
extern PalGLInfo g_GLInfo;
extern PalBool g_GLInitialized;

/** Gets all supported backends per platform. */
const GLBackend* const* platformGetGLBackends(uint32_t* count);

PalBool checkString(
    const char* string,
    const char* strings);

#endif // OPENGL_PLATFORM_H