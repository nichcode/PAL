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
#include "pal2/graphics/init.h"
#include <string.h>

typedef struct DebugState {
    const PalAllocator* allocator;
    uint32_t unfreedObjectCount;
} DebugState;

static DebugState s_DebugState = {0};

/* =========================================================================
 * Helper
 * ========================================================================= */

void debugTrackObjectCreate(void)
{
#if defined(_MSC_VER)
    _InterlockedIncrement((volatile long*)&s_DebugState.unfreedObjectCount);
#else
    __atomic_fetch_add(&s_DebugState.unfreedObjectCount, 1, __ATOMIC_RELAXED);
#endif
}

void debugTrackObjectDestroy(void)
{
    ASSERT(s_DebugState.unfreedObjectCount > 0, "Destroying more debug objects than created");

#if defined(_MSC_VER)
    _InterlockedDecrement((volatile long*)&s_DebugState.unfreedObjectCount);
#else
    __atomic_fetch_sub(&s_DebugState.unfreedObjectCount, 1, __ATOMIC_RELAXED);
#endif
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL initGraphicsDebug(
    const PalGraphicsDebugger* debugger,
    const PalAllocator* allocator)
{
    s_DebugState.allocator = allocator;
    s_DebugState.unfreedObjectCount = 0;
    g_Debugger = *debugger;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL shutdownGraphicsDebug(void)
{
    if (s_DebugState.unfreedObjectCount > 0) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_SHUTDOWN_UNFREED_OBJECTS,
            s_DebugState.unfreedObjectCount);
    }

    memset(&s_DebugState, 0, sizeof(s_DebugState));
    memset(&g_Debugger, 0, sizeof(g_Debugger));
}