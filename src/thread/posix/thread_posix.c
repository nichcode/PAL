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

#define _GNU_SOURCE
#include "pal2/thread/thread.h"
#include "thread/platform.h"

#if PLATFORM_POSIX
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>

#define THREAD_STATE_JOINABLE 0
#define THREAD_STATE_DETACHED 1
#define THREAD_STATE_EXITED 2

struct PalThread {
    pthread_t pthread;
    PalBool hasAllocator;
    PalAllocator allocator;
    PalThreadFn entry;
    void* arg;
    pthread_mutex_t stateMutex;
    int state;
};

static pthread_once_t s_CurrentThreadKeyOnce = PTHREAD_ONCE_INIT;
static pthread_key_t s_CurrentThreadKey;
static int s_CurrentThreadKeyStatus = 0;

static void initCurrentThreadKey(void)
{
    s_CurrentThreadKeyStatus = pthread_key_create(&s_CurrentThreadKey, nullptr);
}

static PalBool ensureCurrentThreadKey(void)
{
    int ret = pthread_once(&s_CurrentThreadKeyOnce, initCurrentThreadKey);
    return (ret == 0 && s_CurrentThreadKeyStatus == 0) ? PAL_TRUE : PAL_FALSE;
}

static void freeThread(PalThread* thread)
{
    pthread_mutex_destroy(&thread->stateMutex);
    const PalAllocator* allocator = thread->hasAllocator ? &thread->allocator : nullptr;
    palFree(allocator, thread);
}

static void* threadTrampoline(void* raw)
{
    PalThread* thread = raw;
    if (ensureCurrentThreadKey()) {
        pthread_setspecific(s_CurrentThreadKey, thread);
    }

    void* retval = thread->entry(thread->arg);

    if (ensureCurrentThreadKey()) {
        pthread_setspecific(s_CurrentThreadKey, nullptr);
    }

    PalBool shouldFree = PAL_FALSE;
    pthread_mutex_lock(&thread->stateMutex);
    if (thread->state == THREAD_STATE_DETACHED) {
        shouldFree = PAL_TRUE;
    } else {
        thread->state = THREAD_STATE_EXITED;
    }
    pthread_mutex_unlock(&thread->stateMutex);

    if (shouldFree) {
        freeThread(thread);
    }

    return retval;
}

PalResult platformCreateThread(
    const PalThreadCreateInfo* info,
    PalThread** thread)
{
    if (!ensureCurrentThreadKey()) {
        return palMakeResult(
            PAL_RESULT_CODE_PLATFORM_FAILURE,
            PAL_RESULT_SOURCE_POSIX,
            (uint32_t)s_CurrentThreadKeyStatus);
    }

    PalThread* handle = palAllocate(info->allocator, sizeof(PalThread), 0);
    if (!handle) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(handle, 0, sizeof(*handle));
    if (info->allocator) {
        handle->hasAllocator = PAL_TRUE;
        handle->allocator = *info->allocator;
    }
    handle->entry = info->entry;
    handle->arg = info->arg;
    handle->state = THREAD_STATE_JOINABLE;

    int mutexRet = pthread_mutex_init(&handle->stateMutex, nullptr);
    if (mutexRet != 0) {
        const PalAllocator* allocator = handle->hasAllocator ? &handle->allocator : nullptr;
        palFree(allocator, handle);
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_POSIX, (uint32_t)mutexRet);
    }

    int ret = 0;
    if (info->stackSize == 0) {
        ret = pthread_create(&handle->pthread, nullptr, threadTrampoline, handle);
    } else {
        pthread_attr_t attr;
        ret = pthread_attr_init(&attr);
        if (ret != 0) {
            freeThread(handle);
            return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_POSIX, (uint32_t)ret);
        }

        ret = pthread_attr_setstacksize(&attr, info->stackSize);
        if (ret != 0) {
            pthread_attr_destroy(&attr);
            freeThread(handle);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_POSIX, (uint32_t)ret);
        }

        ret = pthread_create(&handle->pthread, &attr, threadTrampoline, handle);
        pthread_attr_destroy(&attr);
    }

    if (ret != 0) {
        freeThread(handle);
        PalResultCode code = (ret == EAGAIN)   ? PAL_RESULT_CODE_OUT_OF_MEMORY
                             : (ret == EINVAL) ? PAL_RESULT_CODE_INVALID_ARGUMENT
                                               : PAL_RESULT_CODE_PLATFORM_FAILURE;
        return palMakeResult(code, PAL_RESULT_SOURCE_POSIX, (uint32_t)ret);
    }

    *thread = handle;
    return PAL_RESULT_SUCCESS;
}

PalResult platformJoinThread(
    PalThread* thread,
    void** retval)
{
    int ret = pthread_join(thread->pthread, retval);
    if (ret != 0) {
        PalResultCode code = (ret == EDEADLK || ret == EINVAL) ? PAL_RESULT_CODE_INVALID_HANDLE
                                                               : PAL_RESULT_CODE_PLATFORM_FAILURE;
        return palMakeResult(code, PAL_RESULT_SOURCE_POSIX, (uint32_t)ret);
    }

    freeThread(thread);
    return PAL_RESULT_SUCCESS;
}

void platformDetachThread(PalThread* thread)
{
    pthread_detach(thread->pthread);

    PalBool shouldFree = PAL_FALSE;
    pthread_mutex_lock(&thread->stateMutex);
    if (thread->state == THREAD_STATE_EXITED) {
        shouldFree = PAL_TRUE;
    } else {
        thread->state = THREAD_STATE_DETACHED;
    }
    pthread_mutex_unlock(&thread->stateMutex);

    if (shouldFree) {
        freeThread(thread);
    }
}

void platformSleep(uint64_t milliseconds)
{
    struct timespec req;
    req.tv_sec = (time_t)(milliseconds / 1000ULL);
    req.tv_nsec = (long)(milliseconds % 1000ULL) * 1000000L;

    struct timespec rem;
    while (nanosleep(&req, &rem) == -1 && errno == EINTR) {
        req = rem;
    }
}

void platformYield(void)
{
    sched_yield();
}

PalThread* platformGetCurrentThread(void)
{
    if (!ensureCurrentThreadKey()) {
        return nullptr;
    }

    return (PalThread*)pthread_getspecific(s_CurrentThreadKey);
}

PalThreadFeatures platformGetThreadFeatures(void)
{
    PalThreadFeatures features = 0;
    features |= PAL_THREAD_FEATURE_STACK_SIZE;

#ifdef __linux__
    features |= PAL_THREAD_FEATURE_AFFINITY;
    features |= PAL_THREAD_FEATURE_NAME;
#endif // __linux__

    return features;
}

PalThreadPriority platformGetThreadPriority(PalThread* thread)
{
    (void)thread;

    return PAL_THREAD_PRIORITY_NORMAL;
}

uint64_t platformGetThreadAffinity(PalThread* thread)
{
#ifdef __linux__
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);

    if (pthread_getaffinity_np(thread->pthread, sizeof(cpuset), &cpuset) != 0) {
        return 0;
    }

    uint64_t mask = 0;
    for (int i = 0; i < 64; ++i) {
        if (CPU_ISSET((size_t)i, &cpuset)) {
            mask |= (1ULL << i);
        }
    }
    return mask;
#else
    (void)thread;
    return 0;
#endif // __linux__
}

void platformGetThreadName(
    PalThread* thread,
    size_t bufferSize,
    size_t* size,
    char* buffer)
{
#ifdef __linux__
    char tmp[16] = {0};

    if (pthread_getname_np(thread->pthread, tmp, sizeof(tmp)) != 0) {
        if (size) {
            *size = 0;
        }
        if (buffer && bufferSize > 0) {
            buffer[0] = '\0';
        }
        return;
    }

    size_t len = strlen(tmp) + 1;
    if (size) {
        *size = len;
    }

    if (buffer && bufferSize > 0) {
        size_t copyLen = (len < bufferSize) ? (len - 1) : (bufferSize - 1);
        memcpy(buffer, tmp, copyLen);
        buffer[copyLen] = '\0';
    }
#else
    (void)thread;
    if (size) {
        *size = 0;
    }
    if (buffer && bufferSize > 0) {
        buffer[0] = '\0';
    }
#endif // __linux__
}

PalResult platformSetThreadPriority(
    PalThread* thread,
    PalThreadPriority priority)
{
    (void)thread;
    (void)priority;

    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

PalResult platformSetThreadAffinity(
    PalThread* thread,
    uint64_t mask)
{
#ifdef __linux__
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);

    for (int i = 0; i < 64; ++i) {
        if (mask & (1ULL << i)) {
            CPU_SET((size_t)i, &cpuset);
        }
    }

    int ret = pthread_setaffinity_np(thread->pthread, sizeof(cpuset), &cpuset);
    if (ret != 0) {
        PalResultCode code = (ret == EINVAL) ? PAL_RESULT_CODE_INVALID_ARGUMENT : PAL_RESULT_CODE_INVALID_HANDLE;
        return palMakeResult(code, PAL_RESULT_SOURCE_POSIX, (uint32_t)ret);
    }

    return PAL_RESULT_SUCCESS;
#else
    (void)thread;
    (void)mask;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
#endif // __linux__
}

PalResult platformSetThreadName(
    PalThread* thread,
    const char* name)
{
#ifdef __linux__
    char truncated[16];
    size_t i = 0;
    while (name[i] != '\0' && i < sizeof(truncated) - 1) {
        truncated[i] = name[i];
        i++;
    }
    truncated[i] = '\0';

    int ret = pthread_setname_np(thread->pthread, truncated);
    if (ret != 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_HANDLE, PAL_RESULT_SOURCE_POSIX, (uint32_t)ret);
    }

    return PAL_RESULT_SUCCESS;
#else
    (void)thread;
    (void)name;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
#endif // __linux__
}

#endif // PLATFORM_POSIX