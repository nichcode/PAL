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

/* =========================================================================
 * Helper
 * ========================================================================= */

void debugTrackObjectCreate(void)
{
#if defined(_MSC_VER)
    _InterlockedIncrement((volatile long*)&g_Debug.unfreedObjectCount);
#else
    __atomic_fetch_add(&g_Debug.unfreedObjectCount, 1, __ATOMIC_RELAXED);
#endif
}

void debugTrackObjectDestroy(void)
{
    ASSERT(g_Debug.unfreedObjectCount > 0, "Destroying more debug objects than created");

#if defined(_MSC_VER)
    _InterlockedDecrement((volatile long*)&g_Debug.unfreedObjectCount);
#else
    __atomic_fetch_sub(&g_Debug.unfreedObjectCount, 1, __ATOMIC_RELAXED);
#endif
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL initGraphicsDebug(
    const PalGraphicsDebugger* debugger,
    const PalAllocator* allocator)
{
    g_Debug.allocator = allocator;
    g_Debug.unfreedObjectCount = 0;
    g_Debug.debugger = *debugger;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL shutdownGraphicsDebug(void)
{
    if (g_Debug.unfreedObjectCount > 0) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_SHUTDOWN_UNFREED_OBJECTS,
            g_Debug.unfreedObjectCount);
    }

    if (g_Debug.adapters) {
        palFree(g_Debug.allocator, g_Debug.allocator);
        g_Debug.adapters = nullptr;
    }

    memset(&g_Debug, 0, sizeof(g_Debug));
    memset(&g_Debug.debugger, 0, sizeof(g_Debug.debugger));
}