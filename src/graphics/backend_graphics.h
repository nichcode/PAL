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

#ifndef BACKEND_GRAPHICS_H
#define BACKEND_GRAPHICS_H

#include "pal2/core/memory.h"
#include "pal2/graphics/init.h"
#include "pal2/graphics/vtable3.h"
#include "shared.h"

/**
 * Backend contract for the graphics module.
 *
 * Every internal backend must implement the lifecycle functions declared here
 * as well as `PalGraphicsBackendVtable1` (and optionally `PalGraphicsBackendVtable2`).
 * See `pal2/graphics/vtable1.h` and `pal2/graphics/vtable2.h` for the vtable
 * validation contract. These rules apply to all of them:
 *
 * - For `PalResult`-returning functions, non-null required pointers, non-zero
 *   required sizes/counts, and enum bounds (`< *_COUNT`) are validated by the
 *   caller at runtime before reaching the backend.
 * - For `void` and query/getter hot-path functions, precondition checks are
 *   only validated if debugging is turned on.
 * - Cross-handle backend compatibility (such as `srcCmdBuffer` and `dstCmdBuffer`
 *   belonging to the same backend in ownership transfers, and `vtbl2` availability)
 *   is validated by the caller before reaching the backend.
 * - The backend must validate anything that depends on native driver state,
 *   object state, hardware capabilities, or cross-parameter rules.
 */

/**
 * Initializes the graphics backend.
 *
 * Additional rules:
 * - `debugger` and `allocator` may be `nullptr`.
 * - Must validate `debugger` if not `nullptr` and fail cleanly if the native
 *   graphics API is unavailable on the system.
 * - `debugger->disableDriverValidation` disables backend validation and leaves valdation to PAL only.
 */
typedef PalResult(PAL_CALL* InitGraphicsFn)(
    const PalGraphicsDebugger* debugger,
    const PalAllocator* allocator);

/** Shuts down the graphics backend. */
typedef void(PAL_CALL* ShutdownGraphicsFn)(void);

typedef struct GraphicsBackend {
    PalBool isCore;
    InitGraphicsFn init;
    ShutdownGraphicsFn shutdown;

    const PalGraphicsBackendVtable1* vtbl1;
    const PalGraphicsBackendVtable2* vtbl2;
    const PalGraphicsBackendVtable3* vtbl3;
} GraphicsBackend;

#define GRAPHICS_HANDLE(name)                                                                                          \
    struct name {                                                                                                      \
        const GraphicsBackend* backend;                                                                                \
    };

GRAPHICS_HANDLE(PalAdapter)
GRAPHICS_HANDLE(PalDevice)
GRAPHICS_HANDLE(PalQueue)
GRAPHICS_HANDLE(PalMemory)
GRAPHICS_HANDLE(PalSwapchain)
GRAPHICS_HANDLE(PalImage)
GRAPHICS_HANDLE(PalImageView)
GRAPHICS_HANDLE(PalShader)
GRAPHICS_HANDLE(PalBuffer)

GRAPHICS_HANDLE(PalFence)
GRAPHICS_HANDLE(PalSemaphore)
GRAPHICS_HANDLE(PalCommandPool)
GRAPHICS_HANDLE(PalCommandBuffer)
GRAPHICS_HANDLE(PalPipeline)
GRAPHICS_HANDLE(PalAccelerationStructure)
GRAPHICS_HANDLE(PalPipelineLayout)
GRAPHICS_HANDLE(PalDescriptorSetLayout)
GRAPHICS_HANDLE(PalDescriptorPool)
GRAPHICS_HANDLE(PalDescriptorSet)
GRAPHICS_HANDLE(PalSampler)
GRAPHICS_HANDLE(PalSurface)
GRAPHICS_HANDLE(PalShaderBindingTable)

extern PalBool g_GraphicsInitialized;
extern PalBool g_HasDebugBackend;
extern const PalAllocator* g_Allocator;

/** Gets all supported internal backends per platform. */
const GraphicsBackend* const* graphicsGetBackends(uint32_t* count);

/** Gets all active backends registered during initialization. */
const GraphicsBackend* graphicsGetActiveBackends(uint32_t* count);

PalBool checkShaderStageSupport(
    PalAdapterFeatures features,
    const PalShaderCreateInfo* info);

PalResult PAL_CALL builtinShaderReflector(
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info);

#endif // BACKEND_GRAPHICS_H