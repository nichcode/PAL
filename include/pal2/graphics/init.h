/**
 * @file init.h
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

#ifndef PAL_GRAPHICS_INIT_H
#define PAL_GRAPHICS_INIT_H

#include "adapter.h"
#include "debug.h"
#include "pal2/core/base.h"
#include "pal2/core/memory.h"
#include "pal2/core/result.h"

struct PalGraphicsBackendInfo;

/**
 * @typedef PalGetGraphicsBackendInfoFn
 * @brief Custom graphics backend entry function.
 *
 * The function signature should look like this:
 * @code
 * PAL_BACKEND_EXPORT void PAL_CALL palGetGraphicsBackendInfo(PalGraphicsBackendInfo* info);
 * @endcode
 *
 * @param[out] info Output struct to receive the backend information.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 *
 * @sa palInitGraphics
 */
typedef void(PAL_CALL* PalGetGraphicsBackendInfoFn)(struct PalGraphicsBackendInfo* info);

/**
 * @brief Custom backends entry function
 * @ingroup pal_graphics
 */
#define PAL_GRAPHICS_BACKEND_ENTRY_NAME "palGetGraphicsBackendInfo"

/**
 * @brief Maximum number of custom backends.
 * @ingroup pal_graphics
 */
#define PAL_MAX_CUSTOM_BACKENDS 16

/**
 * @struct PalGraphicsBackendInfo
 * @brief Graphics backend information.
 *
 * The backend will not be copied, so it must remain valid for as long
 * as PAL may use it. All backend handle implementation must reserve the first field
 * as `void*`. The field will be used by the graphics system.
 *
 * all required function implementation of `version` must be valid, this will be validated
 * when @ref palInitGraphics() is called. See [Custom Graphics Backend Guide](@ref custom_gfx_backend)
 * for more information.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalGraphicsBackendInfo {
    const void* vtable;                      /**< Backend vtable. */
    PalGraphicsBackendVtableVersion version; /**< Backend vtable version. */
    uint32_t reserved;                       /**< Must be set to `0`. */
} PalGraphicsBackendInfo;

/**
 * @brief Initializes the graphics system.
 *
 * The function initializes the graphics system. If the graphics system has been
 * initialized, the function does nothing.
 *
 * `allocator` and `debugger` are not copied. If `debugger->callback` is `nullptr`,
 * the function will succeed but debugging will be disabled.
 *
 * This function will fail if a custom backend vtable does not meet its version requirements.
 * The backend vtables are not copied.
 *
 * Valid Usage:
 * - The allocator and the debugger with any state referenced by them must remain valid until @ref palShutdownGraphics()
 *   is called.
 * - `backendCount` must not be greater than @ref PAL_MAX_CUSTOM_BACKENDS.
 * - The backend vtables must remain valid until @ref palShutdownGraphics() is called.
 *
 * @param[in] debugger Debugger to use, or `nullptr` to disable debugging.
 * @param[in] allocator Allocator to use, or `nullptr` for the default.
 * @param[in] backendCount Number of custom backends.
 * @param[in] backends Custom backends array, or `nullptr` if `backendCount` is `0`.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety Must be called from the main thread.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_PLATFORM_FAILURE
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palShutdownGraphics
 */
PAL_API PalResult PAL_CALL palInitGraphics(
    const PalGraphicsDebugger* debugger,
    const PalAllocator* allocator,
    uint32_t backendCount,
    const PalGraphicsBackendInfo* backends);

/**
 * @brief Shuts down the graphics system.
 *
 * If the graphics system has not been initialized, the function returns silently.
 *
 * Valid Usage:
 * - All devices, swapchains and other objects created through the graphics system must be destroyed before this call.
 *
 * @thread-safety Must be called from the main thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palInitGraphics
 */
PAL_API void PAL_CALL palShutdownGraphics(void);

#endif // PAL_GRAPHICS_INIT_H