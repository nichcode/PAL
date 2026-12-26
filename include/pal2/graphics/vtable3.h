/**
 * @file vtable3.h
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

#ifndef PAL_GRAPHICS_VTABLE3_H
#define PAL_GRAPHICS_VTABLE3_H

#include "vtable2.h"

/* =========================================================================
 * Adapter
 * ========================================================================= */

/**
 * @typedef GetNativeHandleCapabilitiesFn
 * @brief Function pointer for @ref palGetNativeHandleCapabilities().
 *
 * This function has the same semantics and rules as palGetNativeHandleCapabilities().
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef uint32_t(PAL_CALL* GetNativeHandleCapabilitiesFn)(PalAdapter* adapter);

/**
 * @typedef GetNativeHandleFn
 * @brief Function pointer for @ref palGetNativeHandle().
 *
 * This function has the same semantics and rules as palGetNativeHandle().
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* GetNativeHandleFn)(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle);

/* =========================================================================
 * Shader
 * ========================================================================= */

/**
 * @typedef ReflectShaderFn
 * @brief Function pointer for @ref palReflectShader().
 *
 * This function has the same semantics and rules as palReflectShader().
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef PalResult(PAL_CALL* ReflectShaderFn)(
    PalAdapter* adapter,
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info);

/**
 * @struct PalGraphicsBackendVtable3
 * @brief Graphics backend vtable version 3.
 *
 * Every function pointer in this struct is required and must not be `nullptr`
 * when the backend advertises @ref PAL_GRAPHICS_BACKEND_VTABLE_VERSION_3 or
 * later.
 *
 * Validation contract:
 * - For `PalResult`-returning functions, non-null required pointers, non-zero
 *   required sizes/counts, and enum bounds (`< *_COUNT`) are always validated by
 *   PAL before reaching the backend. For `void` and query functions, they are
 *   validated by PAL when debugging is enabled.
 * - Vtable version availability is validated by PAL before reaching the backend.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef struct PalGraphicsBackendVtable3 {
    const PalGraphicsBackendVtable2* vtable2;
    GetNativeHandleCapabilitiesFn getNativeHandleCapabilities;
    GetNativeHandleFn getNativeHandle;
    ReflectShaderFn reflectShaderF;
} PalGraphicsBackendVtable3;

#endif // PAL_GRAPHICS_VTABLE3_H