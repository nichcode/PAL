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

#include "thread/backend_thread.h"
#include "pal2/thread/mutex.h"

#if PLATFORM_POSIX
#include "posix_thread.h"

PalResult backendCreateMutex(
    const PalAllocator* allocator,
    PalMutex** mutex)
{
    PalMutex* pmutex = palAllocate(allocator, sizeof(PalMutex), 0);
    if (!pmutex) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    int ret = pthread_mutex_init(&pmutex->handle, nullptr);
    if (ret != 0) {
        palFree(allocator, pmutex);
        return palMakeResult(
            PAL_RESULT_CODE_PLATFORM_FAILURE,
            PAL_RESULT_SOURCE_POSIX,
            (uint32_t)ret);
    }

    pmutex->allocator = allocator;
    *mutex = pmutex;

    return PAL_RESULT_SUCCESS;
}

void backendDestroyMutex(PalMutex* mutex)
{
    pthread_mutex_destroy(&mutex->handle);
    palFree(mutex->allocator, mutex);
}

void backendLockMutex(PalMutex* mutex)
{
    pthread_mutex_lock(&mutex->handle);
}

void backendUnlockMutex(PalMutex* mutex)
{
    pthread_mutex_unlock(&mutex->handle);
}

#endif // PLATFORM_POSIX