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

#include "platform.h"
#include "pal2/thread/thread.h"

PalResult PAL_CALL palCreateThread(
    const PalThreadCreateInfo* info,
    PalThread** thread)
{
    if (!info || !thread || !info->entry) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return platformCreateThread(info, thread);
}

PalResult PAL_CALL palJoinThread(
    PalThread* thread,
    void** retval)
{
    if (!thread) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_HANDLE, PAL_RESULT_SOURCE_NONE, 0);
    }

    return platformJoinThread(thread, retval);
}

void PAL_CALL palDetachThread(PalThread* thread)
{
    ASSERT(thread != nullptr, "The specified thread is null");

    platformDetachThread(thread);
}

void PAL_CALL palSleep(uint64_t milliseconds)
{
    platformSleep(milliseconds);
}

void PAL_CALL palYield(void)
{
    platformYield();
}

PalThread* PAL_CALL palGetCurrentThread(void)
{
    return platformGetCurrentThread();
}

PalThreadFeatures PAL_CALL palGetThreadFeatures(void)
{
    return platformGetThreadFeatures();
}

PalThreadPriority PAL_CALL palGetThreadPriority(PalThread* thread)
{
    ASSERT(thread != nullptr, "The specified thread is null");

    return platformGetThreadPriority(thread);
}

uint64_t PAL_CALL palGetThreadAffinity(PalThread* thread)
{
    ASSERT(thread != nullptr, "The specified thread is null");

    return platformGetThreadAffinity(thread);
}

void PAL_CALL palGetThreadName(
    PalThread* thread,
    size_t bufferSize,
    size_t* size,
    char* buffer)
{
    ASSERT(thread != nullptr, "The specified thread is null");
    ASSERT(size != nullptr || buffer != nullptr, "Both size and buffer cannot be null");
    ASSERT(buffer == nullptr || bufferSize != 0, "The specified buffer size is zero");

    platformGetThreadName(thread, bufferSize, size, buffer);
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

    return platformSetThreadPriority(thread, priority);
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

    return platformSetThreadAffinity(thread, mask);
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

    return platformSetThreadName(thread, name);
}