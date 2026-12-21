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

#ifndef BACKEND_THREAD_H
#define BACKEND_THREAD_H

#include "pal2/thread/condvar.h"
#include "pal2/thread/mutex.h"
#include "pal2/thread/thread.h"
#include "pal2/thread/tls.h"
#include "shared.h"

/**
 * Backend contract for the thread module.
 *
 * Every backend must implement every function declared here. A function
 * that says it has the same semantics and rules as a public `pal*` function
 * has only the backend requirements. A function with no public counterpart
 * is documented in full. These rules apply to all of them:
 *
 * - Non-null required pointers, non-zero required sizes/counts, and enum
 *   bounds (`< *_COUNT`) are validated by the caller before reaching the
 *   backend. Do not re-validate them unless explicitly noted.
 * - The backend must validate anything that depends on native OS state,
 *   object state, or platform limits.
 */

/* =========================================================================
 * Thread
 * ========================================================================= */

/**
 * This function has the same semantics and rules as palCreateThread().
 *
 * Additional rules:
 * - `info->allocator` and `info->arg` may be `nullptr`.
 * - Must validate `info->stackSize` against platform limits when non-zero.
 * - The value returned by the entry function must be kept so
 *   `backendJoinThread()` can return it.
 */
PalResult backendCreateThread(
    const PalThreadCreateInfo* info,
    PalThread** thread);

/**
 * This function has the same semantics and rules as palJoinThread().
 *
 * Additional rules:
 * - `retval` may be `nullptr`.
 * - Detached or already-joined handles are caller undefined behavior.
 * - Map non-joinable or self-join OS errors to `PAL_RESULT_CODE_INVALID_HANDLE`.
 * - On success the platform releases the native thread resources.
 */
PalResult backendJoinThread(
    PalThread* thread,
    void** retval);

/** This function has the same semantics and rules as palDetachThread(). */
void backendDetachThread(PalThread* thread);

/**
 * This function has the same semantics and rules as palSleep().
 *
 * Additional rules:
 * - A sleep can return early because of a signal or an interrupt.
 *   Resume with the remaining time (for example, on `EINTR`).
 */
void backendSleep(uint64_t milliseconds);

/**
 * This function has the same semantics and rules as palYield().
 *
 * Additional rules:
 * - It can do nothing if the platform has no implementation.
 */
void backendYield(void);

/**
 * This function has the same semantics and rules as palGetCurrentThread().
 *
 * Additional rules:
 * - May return `nullptr` on threads not created by `backendCreateThread()`.
 * - When non-null, the returned handle must be valid and usable by other threads.
 */
PalThread* backendGetCurrentThread(void);

/** This function has the same semantics and rules as palGetThreadFeatures(). */
PalThreadFeatures backendGetThreadFeatures(void);

/** This function has the same semantics and rules as palGetThreadPriority(). */
PalThreadPriority backendGetThreadPriority(PalThread* thread);

/** This function has the same semantics and rules as palGetThreadAffinity(). */
uint64_t backendGetThreadAffinity(PalThread* thread);

/**
 * This function has the same semantics and rules as palGetThreadName().
 *
 * Additional rules:
 * - `buffer` may be `nullptr`.
 * - `size` may be `nullptr` when `buffer` is not `nullptr`.
 * - `size` includes the trailing null terminator (`0` if unavailable).
 * - `buffer` must always be null-terminated; text that does not fit is truncated.
 */
void backendGetThreadName(
    PalThread* thread,
    size_t bufferSize,
    size_t* size,
    char* buffer);

/** This function has the same semantics and rules as palSetThreadPriority(). */
PalResult backendSetThreadPriority(
    PalThread* thread,
    PalThreadPriority priority);

/**
 * This function has the same semantics and rules as palSetThreadAffinity().
 *
 * Additional rules:
 * - Must validate that `mask` contains at least one valid CPU core on the system
 *   and return `PAL_RESULT_CODE_INVALID_ARGUMENT` otherwise.
 */
PalResult backendSetThreadAffinity(
    PalThread* thread,
    uint64_t mask);

/**
 * This function has the same semantics and rules as palSetThreadName().
 *
 * Additional rules:
 * - `name` must be truncated to the required or maximum size of the name
 *   for the platform.
 */
PalResult backendSetThreadName(
    PalThread* thread,
    const char* name);

/* =========================================================================
 * Thread Local Storage (TLS)
 * ========================================================================= */

/**
 * This function has the same semantics and rules as palCreateTLS().
 *
 * Additional rules:
 * - Register `destructor` with native thread-exit teardown when supported.
 * - `PalTLSId(0)` is not a valid id.
 */
PalTLSId backendCreateTLS(PalTlsDestructorFn destructor);

/** This function has the same semantics and rules as palDestroyTLS(). */
void backendDestroyTLS(PalTLSId tls);

/** This function has the same semantics and rules as palGetTLS(). */
void* backendGetTLS(PalTLSId tls);

/** This function has the same semantics and rules as palSetTLS(). */
void backendSetTLS(
    PalTLSId tls,
    void* data);

/* =========================================================================
 * Mutex
 * ========================================================================= */

/**
 * This function has the same semantics and rules as palCreateMutex().
 *
 * Additional rules:
 * - `allocator` may be `nullptr` (use default allocator).
 * - The native mutex type may be recursive or not, the caller assumes non-recursive.
 * - The mutex and the condition variable must work together. The native
 *   mutex must be usable by `backendWaitCondVar()`.
 */
PalResult backendCreateMutex(
    const PalAllocator* allocator,
    PalMutex** mutex);

/** This function has the same semantics and rules as palDestroyMutex(). */
void backendDestroyMutex(PalMutex* mutex);

/** This function has the same semantics and rules as palLockMutex(). */
void backendLockMutex(PalMutex* mutex);

/** This function has the same semantics and rules as palUnlockMutex(). */
void backendUnlockMutex(PalMutex* mutex);

/* =========================================================================
 * Condition Variable
 * ========================================================================= */

/**
 * This function has the same semantics and rules as palCreateCondVar().
 *
 * Additional rules:
 * - `allocator` may be `nullptr` (use default allocator).
 * - Use a monotonic native source; a system clock must not be used.
 */
PalResult backendCreateCondVar(
    const PalAllocator* allocator,
    PalCondVar** condVar);

/** This function has the same semantics and rules as palDestroyCondVar(). */
void backendDestroyCondVar(PalCondVar* condVar);

/** This function has the same semantics and rules as palWaitCondVar(). */
PalResult backendWaitCondVar(
    PalCondVar* condVar,
    PalMutex* mutex);

/** This function has the same semantics and rules as palWaitCondVarTimeout(). */
PalResult backendWaitCondVarTimeout(
    PalCondVar* condVar,
    PalMutex* mutex,
    uint64_t milliseconds);

/** This function has the same semantics and rules as palSignalCondVar(). */
void backendSignalCondVar(PalCondVar* condVar);

/** This function has the same semantics and rules as palBroadcastCondVar(). */
void backendBroadcastCondVar(PalCondVar* condVar);

#endif // BACKEND_THREAD_H