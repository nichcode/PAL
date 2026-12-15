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

#include "pal2/thread/thread.h"
#include "backend_thread.h"

PalResult PAL_CALL palCreateThread(
    const PalThreadCreateInfo* info,
    PalThread** thread)
{
    if (!info || !thread || !info->entry) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return backendCreateThread(info, thread);
}

PalResult PAL_CALL palJoinThread(
    PalThread* thread,
    void** retval)
{
    if (!thread) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_HANDLE, PAL_RESULT_SOURCE_NONE, 0);
    }

    return backendJoinThread(thread, retval);
}

void PAL_CALL palDetachThread(PalThread* thread)
{
    if (!thread) {
        return;
    }

    backendDetachThread(thread);
}

void PAL_CALL palSleep(uint64_t milliseconds)
{
    backendSleep(milliseconds);
}

void PAL_CALL palYield(void)
{
    backendYield();
}

PalThread* PAL_CALL palGetCurrentThread(void)
{
    return backendGetCurrentThread();
}

PalThreadFeatures PAL_CALL palGetThreadFeatures(void)
{
    return backendGetThreadFeatures();
}

PalThreadPriority PAL_CALL palGetThreadPriority(PalThread* thread)
{
    if (!thread) {
        return PAL_THREAD_PRIORITY_NORMAL;
    }

    return backendGetThreadPriority(thread);
}

uint64_t PAL_CALL palGetThreadAffinity(PalThread* thread)
{
    if (!thread) {
        return 0;
    }

    return backendGetThreadAffinity(thread);
}

void PAL_CALL palGetThreadName(
    PalThread* thread,
    size_t bufferSize,
    size_t* size,
    char* buffer)
{
    if (!thread) {
        if (size) {
            *size = 0;
        }

        if (buffer && bufferSize > 0) {
            buffer[0] = '\0';
        }
        return;
    }

    if (!size && !buffer) {
        return;
    }

    if (buffer && bufferSize == 0) {
        return;
    }

    backendGetThreadName(thread, bufferSize, size, buffer);
}

PalResult PAL_CALL palSetThreadPriority(
    PalThread* thread,
    PalThreadPriority priority)
{
    if (!thread) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_HANDLE, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (priority >= PAL_THREAD_PRIORITY_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return backendSetThreadPriority(thread, priority);
}

PalResult PAL_CALL palSetThreadAffinity(
    PalThread* thread,
    uint64_t mask)
{
    if (!thread) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_HANDLE, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (mask == 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return backendSetThreadAffinity(thread, mask);
}

PalResult PAL_CALL palSetThreadName(
    PalThread* thread,
    const char* name)
{
    if (!thread) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_HANDLE, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!name) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return backendSetThreadName(thread, name);
}