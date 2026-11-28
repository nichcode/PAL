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

#include "shared.h"
#include "pal2/event/driver.h"
#include <string.h>

struct PalEventDriver 
{
    PalBool freeQueue;
    PalEventQueue* queue;
    const PalAllocator* allocator;
    PalEventCallback callback;
    void* userData;
    PalDispatchMode modes[PAL_EVENT_TYPE_COUNT];
};

PalEventQueue* createDefaultQueue(const PalAllocator* allocator);

void destroyDefaultQueue(
    const PalAllocator* allocator,
    PalEventQueue* queue);

PalResult PAL_CALL palCreateEventDriver(
    const PalEventDriverCreateInfo* info,
    PalEventDriver** eventDriver)
{
    if (!info || !eventDriver) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->queue && (!info->queue->push || !info->queue->poll)) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalEventDriver* driver = palAllocate(info->allocator, sizeof(PalEventDriver), 0);
    if (!driver) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(driver, 0, sizeof(PalEventDriver));
    driver->allocator = info->allocator;

    if (info->queue) {
        // user supplied an event queue
        driver->queue = info->queue;
        driver->freeQueue = PAL_FALSE;
    } else {
        PalEventQueue* queue = createDefaultQueue(info->allocator);
        if (!queue) {
            palFree(info->allocator, driver);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
        }

        driver->queue = queue;
        driver->freeQueue = PAL_TRUE;
    }

    driver->callback = info->callback;
    driver->userData = info->userData;

    *eventDriver = driver;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyEventDriver(PalEventDriver* eventDriver)
{
    ASSERT(eventDriver != nullptr, "The specified event driver is null");

    const PalAllocator* allocator = eventDriver->allocator;
    if (eventDriver->freeQueue) {
        destroyDefaultQueue(allocator, eventDriver->queue);
    }

    palFree(allocator, eventDriver);
}

void PAL_CALL palSetEventDispatchMode(
    PalEventDriver* eventDriver,
    PalEventType type,
    PalDispatchMode mode)
{
    ASSERT(eventDriver != nullptr, "The specified event driver is null");
    ASSERT(type < PAL_EVENT_TYPE_COUNT, "Invalid event type");
    ASSERT(mode < PAL_DISPATCH_MODE_COUNT, "Invalid dispatch mode");

    eventDriver->modes[type] = mode;
}

PalDispatchMode PAL_CALL palGetEventDispatchMode(
    PalEventDriver* eventDriver,
    PalEventType type)
{
    ASSERT(eventDriver != nullptr, "The specified event driver is null");
    ASSERT(type < PAL_EVENT_TYPE_COUNT, "Invalid event type");

    return eventDriver->modes[type];
}

void PAL_CALL palPushEvent(
    PalEventDriver* eventDriver,
    const PalEvent* event)
{
    ASSERT(eventDriver != nullptr, "The specified event driver is null");
    ASSERT(event != nullptr, "The specified event is null");
    ASSERT(event->type < PAL_EVENT_TYPE_COUNT, "Invalid event type");

    PalDispatchMode mode = eventDriver->modes[event->type];
    if (mode == PAL_DISPATCH_MODE_NONE) {
        return;
    }

    if (mode == PAL_DISPATCH_MODE_CALLBACK) {
        if (eventDriver->callback) {
            eventDriver->callback(eventDriver->userData, event);
        }
        return;
    }

    if (mode == PAL_DISPATCH_MODE_POLL) {
        eventDriver->queue->push(eventDriver->queue->userData, event);
    }
}

PalBool PAL_CALL palPollEvent(
    PalEventDriver* eventDriver,
    PalEvent* event)
{
    ASSERT(eventDriver != nullptr, "The specified event driver is null");
    ASSERT(event != nullptr, "The specified event is null");

    return eventDriver->queue->poll(eventDriver->queue->userData, event);
}