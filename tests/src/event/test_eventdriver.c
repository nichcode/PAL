#include "pal2/core/log.h"
#include "pal2/event/driver.h"
#include <string.h>

#define MAX_EVENTS 64

typedef struct QueueData {
    uint32_t head;
    uint32_t tail;
    PalEvent data[MAX_EVENTS];
} QueueData;

typedef struct AllocatorContext {
    uint32_t allocations;
    uint32_t deallocations;
} AllocatorContext;

static void PAL_CALL eventPush(
    void* userData,
    const PalEvent* event)
{
    QueueData* data = userData;
    data->data[data->tail++ % MAX_EVENTS] = *event;
}

static PalBool PAL_CALL eventPoll(
    void* userData,
    PalEvent* outEvent)
{
    QueueData* data = userData;
    if (data->head == data->tail) {
        return PAL_FALSE;
    }

    *outEvent = data->data[data->head++ % MAX_EVENTS];
    return PAL_TRUE;
}

static void* PAL_CALL customAllocate(
    void* userData,
    size_t size,
    size_t alignment)
{
    void* ptr = palAllocate(nullptr, size, alignment);
    if (ptr) {
        AllocatorContext* ctx = userData;
        ctx->allocations++;
    }
    return ptr;
}

static void PAL_CALL customFree(
    void* userData,
    void* ptr)
{
    if (!ptr) {
        return;
    }

    palFree(nullptr, ptr);
    AllocatorContext* ctx = userData;
    ctx->deallocations++;
}

static PalBool testDefaultQueue(void)
{
    PalEventDriverCreateInfo createInfo = {0};

    PalEventDriver* eventDriver = nullptr;
    PalResult result = palCreateEventDriver(&createInfo, &eventDriver);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create event driver");
        return PAL_FALSE;
    }

    palDestroyEventDriver(eventDriver);
    return PAL_TRUE;
}

static PalBool testInvalidDriverCreation(void)
{
    PalEventDriver* eventDriver = nullptr;
    PalEventDriverCreateInfo createInfo = {0};

    if (palGetResultCode(palCreateEventDriver(nullptr, &eventDriver)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when info is nullptr");
        return PAL_FALSE;
    }

    if (palGetResultCode(palCreateEventDriver(&createInfo, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when eventDriver is nullptr");
        return PAL_FALSE;
    }

    PalEventQueue badQueue = {0};
    badQueue.push = eventPush;
    badQueue.poll = nullptr;
    createInfo.queue = &badQueue;

    if (palGetResultCode(palCreateEventDriver(&createInfo, &eventDriver)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when custom queue poll is nullptr");
        return PAL_FALSE;
    }

    badQueue.push = nullptr;
    badQueue.poll = eventPoll;
    if (palGetResultCode(palCreateEventDriver(&createInfo, &eventDriver)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when custom queue push is nullptr");
        return PAL_FALSE;
    }

    palDestroyEventDriver(nullptr);
    return PAL_TRUE;
}

static PalBool testCustomQueue(void)
{
    PalEventQueue* queue = palAllocate(nullptr, sizeof(PalEventQueue), 0);
    if (!queue) {
        palLog(nullptr, "Failed to allocate event queue");
        return PAL_FALSE;
    }

    QueueData* queueData = palAllocate(nullptr, sizeof(QueueData), 0);
    if (!queueData) {
        palFree(nullptr, queue);
        palLog(nullptr, "Failed to allocate event queue data");
        return PAL_FALSE;
    }

    memset(queue, 0, sizeof(PalEventQueue));
    memset(queueData, 0, sizeof(QueueData));
    queue->userData = queueData;
    queue->poll = eventPoll;
    queue->push = eventPush;

    PalEventDriverCreateInfo createInfo = {0};
    createInfo.queue = queue;

    PalEventDriver* eventDriver = nullptr;
    PalResult result = palCreateEventDriver(&createInfo, &eventDriver);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(nullptr, queueData);
        palFree(nullptr, queue);
        palLog(nullptr, "Failed to create event driver");
        return PAL_FALSE;
    }

    PalEvent ignored = {0};
    ignored.type = PAL_EVENT_TYPE_USER;
    ignored.data = 1;
    palPushEvent(eventDriver, &ignored);

    palSetEventDispatchMode(eventDriver, PAL_EVENT_TYPE_USER, PAL_DISPATCH_MODE_POLL);

    PalEvent pushed = {0};
    pushed.type = PAL_EVENT_TYPE_USER;
    pushed.data = 42;
    palPushEvent(eventDriver, &pushed);

    PalEvent polled = {0};
    PalBool ok = palPollEvent(eventDriver, &polled) && (polled.data == 42);
    if (!ok) {
        palLog(nullptr, "Failed to poll expected event from custom queue");
    }

    palDestroyEventDriver(eventDriver);
    palFree(nullptr, queueData);
    palFree(nullptr, queue);

    return ok;
}

static PalBool testCustomAllocatorDriver(void)
{
    AllocatorContext allocContext = {0};
    PalAllocator allocator = {0};
    allocator.allocate = customAllocate;
    allocator.free = customFree;
    allocator.userData = &allocContext;

    PalEventDriverCreateInfo createInfo = {0};
    createInfo.allocator = &allocator;

    PalEventDriver* eventDriver = nullptr;
    if (palCreateEventDriver(&createInfo, &eventDriver) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create event driver with custom allocator");
        return PAL_FALSE;
    }

    palDestroyEventDriver(eventDriver);

    if (allocContext.allocations != 2 || allocContext.deallocations != 2) {
        palLog(nullptr, "Expected 2 allocations and 2 deallocations for default queue driver");
        return PAL_FALSE;
    }

    allocContext.allocations = 0;
    allocContext.deallocations = 0;

    QueueData queueData = {0};
    PalEventQueue queue = {0};
    queue.push = eventPush;
    queue.poll = eventPoll;
    queue.userData = &queueData;

    createInfo.queue = &queue;
    if (palCreateEventDriver(&createInfo, &eventDriver) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create event driver with custom queue and allocator");
        return PAL_FALSE;
    }

    palDestroyEventDriver(eventDriver);

    if (allocContext.allocations != 1 || allocContext.deallocations != 1) {
        palLog(nullptr, "Expected 1 allocation and 1 deallocation for custom queue driver");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running event driver test...");

    if (!testInvalidDriverCreation()) {
        return -1;
    }

    if (!testDefaultQueue()) {
        return -1;
    }

    if (!testCustomQueue()) {
        return -1;
    }

    if (!testCustomAllocatorDriver()) {
        return -1;
    }

    return 0;
}