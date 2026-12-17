/**
 * @file vtable2.h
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

#ifndef PAL_GRAPHICS_VTABLE2_H
#define PAL_GRAPHICS_VTABLE2_H

#include "vtable1.h"

/* =========================================================================
 * Queue
 * ========================================================================= */

/**
 * @typedef CanQueueShareOwnershipFn
 * @brief Function pointer for @ref palCanQueueShareOwnership().
 *
 * This function has the same semantics and rules as palCanQueueShareOwnership().
 *
 * @since Added in version 2.1
 * @ingroup pal_graphics
 */
typedef PalBool(PAL_CALL* CanQueueShareOwnershipFn)(
    PalQueue* a,
    PalQueue* b);

/**
 * @typedef CanQueueUseUsageStateFn
 * @brief Function pointer for @ref palCanQueueUseUsageState().
 *
 * This function has the same semantics and rules as palCanQueueUseUsageState().
 *
 * @since Added in version 2.1
 * @ingroup pal_graphics
 */
typedef PalBool(PAL_CALL* CanQueueUseUsageStateFn)(
    PalQueue* queue,
    PalUsageState state);

/**
 * @typedef CanQueueUsePipelineStagesFn
 * @brief Function pointer for @ref palCanQueueUsePipelineStages().
 *
 * This function has the same semantics and rules as palCanQueueUsePipelineStages().
 *
 * @since Added in version 2.1
 * @ingroup pal_graphics
 */
typedef PalBool(PAL_CALL* CanQueueUsePipelineStagesFn)(
    PalQueue* queue,
    PalPipelineStages stages);

/* =========================================================================
 * Commands
 * ========================================================================= */

/**
 * @typedef CmdImageOwnershipTransferFn
 * @brief Function pointer for @ref palCmdImageOwnershipTransfer().
 *
 * This function has the same semantics and rules as palCmdImageOwnershipTransfer().
 *
 * @since Added in version 2.1
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdImageOwnershipTransferFn)(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages);

/**
 * @typedef CmdBufferOwnershipTransferFn
 * @brief Function pointer for @ref palCmdBufferOwnershipTransfer().
 *
 * This function has the same semantics and rules as palCmdBufferOwnershipTransfer().
 *
 * @since Added in version 2.1
 * @ingroup pal_graphics
 */
typedef void(PAL_CALL* CmdBufferOwnershipTransferFn)(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages);

/**
 * @struct PalGraphicsBackendVtable2
 * @brief Graphics backend vtable version 2.
 *
 * Every function pointer in this struct is required and must not be `nullptr`
 * when the backend advertises @ref PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2 or
 * later.
 *
 * Validation contract:
 * - For `PalResult`-returning functions, non-null required pointers, non-zero
 *   required sizes/counts, and enum bounds (`< *_COUNT`) are always validated by
 *   PAL before reaching the backend. For `void` and query functions, they are
 *   validated by PAL when debugging is enabled.
 * - Cross-handle backend compatibility and vtable version availability are
 *   validated by PAL before reaching the backend.
 * - Semantic preconditions, object state, feature enablement, and resource limits
 *   documented under `Valid Usage:` in the public headers are validated by PAL's
 *   debug layer when debugging is enabled.
 *
 * @since Added in version 2.1
 * @ingroup pal_graphics
 */
typedef struct PalGraphicsBackendVtable2 {
    const PalGraphicsBackendVtable1* vtable1;
    CanQueueShareOwnershipFn canQueueShareOwnership;
    CanQueueUseUsageStateFn canQueueUseUsageState;
    CanQueueUsePipelineStagesFn canQueueUsePipelineStages;
    CmdImageOwnershipTransferFn cmdImageOwnershipTransfer;
    CmdBufferOwnershipTransferFn cmdBufferOwnershipTransfer;
} PalGraphicsBackendVtable2;

#endif // PAL_GRAPHICS_VTABLE2_H