#include "pal2/core/log.h"
#include "pal2/event/driver.h"

typedef struct EventContext {
    uint32_t counter;
    PalEvent lastEvent;
} EventContext;

typedef struct TestAllocatorContext {
    uint32_t allocations;
    uint32_t deallocations;
} TestAllocatorContext;

static void* PAL_CALL testAllocate(
    void* userData,
    size_t size,
    size_t alignment)
{
    void* ptr = palAllocate(nullptr, size, alignment);
    if (ptr) {
        TestAllocatorContext* ctx = userData;
        ctx->allocations++;
    }
    return ptr;
}

static void PAL_CALL testFree(
    void* userData,
    void* ptr)
{
    if (!ptr) {
        return;
    }

    palFree(nullptr, ptr);
    TestAllocatorContext* ctx = userData;
    ctx->deallocations++;
}

static void PAL_CALL onEvent(
    void* userData,
    const PalEvent* event)
{
    EventContext* context = userData;
    context->counter++;
    context->lastEvent = *event;
}

static void PAL_CALL onCustomPush(
    void* userData,
    const PalEvent* event)
{
    EventContext* context = userData;
    context->counter++;
    context->lastEvent = *event;
}

static PalBool PAL_CALL onCustomPoll(
    void* userData,
    PalEvent* event)
{
    EventContext* context = userData;
    if (context->counter == 0) {
        return PAL_FALSE;
    }

    *event = context->lastEvent;
    context->counter--;
    return PAL_TRUE;
}

static PalBool testInvalidInputs(void)
{
    PalEventDriver* driver = nullptr;
    PalEventDriverCreateInfo createInfo = {0};

    if (palGetResultCode(palCreateEventDriver(nullptr, &driver)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when info is nullptr");
        return PAL_FALSE;
    }

    if (palGetResultCode(palCreateEventDriver(&createInfo, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when eventDriver is nullptr");
        return PAL_FALSE;
    }

    /* custom queue missing push or poll must fail */
    PalEventQueue badQueue = {0};
    badQueue.push = onCustomPush;
    badQueue.poll = nullptr;
    createInfo.queue = &badQueue;

    if (palGetResultCode(palCreateEventDriver(&createInfo, &driver)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when custom queue poll is nullptr");
        return PAL_FALSE;
    }

    badQueue.push = nullptr;
    badQueue.poll = onCustomPoll;
    if (palGetResultCode(palCreateEventDriver(&createInfo, &driver)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when custom queue push is nullptr");
        return PAL_FALSE;
    }

    /* Null driver and out-of-bounds enum guards must safely no-op */
    palDestroyEventDriver(nullptr);
    palSetEventDispatchMode(nullptr, PAL_EVENT_TYPE_USER, PAL_DISPATCH_MODE_POLL);
    if (palGetEventDispatchMode(nullptr, PAL_EVENT_TYPE_USER) != PAL_DISPATCH_MODE_NONE) {
        palLog(nullptr, "Expected PAL_DISPATCH_MODE_NONE for nullptr driver");
        return PAL_FALSE;
    }

    createInfo.queue = nullptr;
    if (palCreateEventDriver(&createInfo, &driver) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create event driver for bounds check");
        return PAL_FALSE;
    }

    /* All event types must initialize to PAL_DISPATCH_MODE_NONE */
    for (uint32_t i = 0; i < PAL_EVENT_TYPE_COUNT; i++) {
        if (palGetEventDispatchMode(driver, i) != PAL_DISPATCH_MODE_NONE) {
            palLog(nullptr, "Event type did not default to PAL_DISPATCH_MODE_NONE");
            palDestroyEventDriver(driver);
            return PAL_FALSE;
        }
    }

    /* Out-of-bounds type and mode must be safely ignored */
    palSetEventDispatchMode(driver, PAL_EVENT_TYPE_COUNT, PAL_DISPATCH_MODE_POLL);
    palSetEventDispatchMode(driver, PAL_EVENT_TYPE_USER, PAL_DISPATCH_MODE_COUNT);
    if (palGetEventDispatchMode(driver, PAL_EVENT_TYPE_USER) != PAL_DISPATCH_MODE_NONE ||
        palGetEventDispatchMode(driver, PAL_EVENT_TYPE_COUNT) != PAL_DISPATCH_MODE_NONE) {
        palLog(nullptr, "Out-of-bounds dispatch mode or type was not ignored");
        palDestroyEventDriver(driver);
        return PAL_FALSE;
    }

    /* Callback mode with nullptr callback must discard safely without crashing */
    palSetEventDispatchMode(driver, PAL_EVENT_TYPE_USER, PAL_DISPATCH_MODE_CALLBACK);
    PalEvent event = {0};
    event.type = PAL_EVENT_TYPE_USER;
    palPushEvent(driver, &event);

    /* Null/invalid push and poll guards */
    palPushEvent(nullptr, &event);
    palPushEvent(driver, nullptr);
    event.type = PAL_EVENT_TYPE_COUNT;
    palPushEvent(driver, &event);

    if (palPollEvent(nullptr, &event) || palPollEvent(driver, nullptr)) {
        palLog(nullptr, "Expected PAL_FALSE from palPollEvent with nullptr arguments");
        palDestroyEventDriver(driver);
        return PAL_FALSE;
    }

    palDestroyEventDriver(driver);
    return PAL_TRUE;
}

static PalBool createDefaultEventQueue(
    EventContext* context,
    PalEventDriver** eventDriver)
{
    PalEventDriverCreateInfo createInfo = {0};
    createInfo.allocator = nullptr;
    createInfo.callback = onEvent;
    createInfo.queue = nullptr;
    createInfo.userData = context;

    PalEventDriver* driver = nullptr;
    PalResult result = palCreateEventDriver(&createInfo, &driver);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create event driver");
        return PAL_FALSE;
    }

    *eventDriver = driver;
    return PAL_TRUE;
}

static PalBool testPushCallback(void)
{
    PalEventDriver* eventDriver = nullptr;
    EventContext context = {0};

    if (!createDefaultEventQueue(&context, &eventDriver)) {
        return PAL_FALSE;
    }

    PalEvent ignoredEvent = {0};
    ignoredEvent.type = PAL_EVENT_TYPE_USER;
    palPushEvent(eventDriver, &ignoredEvent);
    if (context.counter != 0) {
        palLog(nullptr, "Event with PAL_DISPATCH_MODE_NONE was not discarded");
        palDestroyEventDriver(eventDriver);
        return PAL_FALSE;
    }

    for (uint32_t i = 0; i < PAL_EVENT_TYPE_COUNT; i++) {
        palSetEventDispatchMode(eventDriver, i, PAL_DISPATCH_MODE_CALLBACK);
        if (palGetEventDispatchMode(eventDriver, i) != PAL_DISPATCH_MODE_CALLBACK) {
            palLog(nullptr, "Failed to set event dispatch mode");
            palDestroyEventDriver(eventDriver);
            return PAL_FALSE;
        }
    }

    for (uint32_t i = 0; i < PAL_DEFAULT_QUEUE_EVENT_COUNT; i++) {
        PalEvent event = {0};
        event.type = i % PAL_EVENT_TYPE_COUNT;
        event.data = 1;
        event.data2 = 2;
        event.userId = 77;

        palPushEvent(eventDriver, &event);
    }

    if (context.lastEvent.data != 1 || context.lastEvent.data2 != 2 || context.lastEvent.userId != 77) {
        palLog(nullptr, "Callback event payload mismatch");
        palDestroyEventDriver(eventDriver);
        return PAL_FALSE;
    }

    palDestroyEventDriver(eventDriver);
    if (context.counter != PAL_DEFAULT_QUEUE_EVENT_COUNT) {
        palLog(nullptr, "Callback event count mismatch");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testPushPoll(void)
{
    PalEventDriver* eventDriver = nullptr;
    EventContext context = {0};

    if (!createDefaultEventQueue(&context, &eventDriver)) {
        return PAL_FALSE;
    }

    for (uint32_t i = 0; i < PAL_EVENT_TYPE_COUNT; i++) {
        palSetEventDispatchMode(eventDriver, i, PAL_DISPATCH_MODE_POLL);
    }

    for (uint32_t i = 0; i < PAL_DEFAULT_QUEUE_EVENT_COUNT + 1; i++) {
        PalEvent event = {0};
        event.type = i % PAL_EVENT_TYPE_COUNT;
        event.data = i;
        event.data2 = 2;
        event.userId = 88;

        palPushEvent(eventDriver, &event);
    }

    PalEvent event = {0};
    uint64_t expectedFirstData = 1;
    while (palPollEvent(eventDriver, &event)) {
        if (event.data != expectedFirstData++ || event.data2 != 2 || event.userId != 88) {
            palLog(nullptr, "Polled event order, payload, or overwrite mismatch");
            palDestroyEventDriver(eventDriver);
            return PAL_FALSE;
        }
        context.counter++;
    }

    palDestroyEventDriver(eventDriver);
    if (context.counter != PAL_DEFAULT_QUEUE_EVENT_COUNT) {
        palLog(nullptr, "Polled event count mismatch");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testCustomQueueAndAllocator(void)
{
    TestAllocatorContext allocCtx = {0};
    PalAllocator allocator = {0};
    allocator.allocate = testAllocate;
    allocator.free = testFree;
    allocator.userData = &allocCtx;

    EventContext context = {0};
    PalEventQueue queue = {0};
    queue.push = onCustomPush;
    queue.poll = onCustomPoll;
    queue.userData = &context;

    PalEventDriverCreateInfo createInfo = {0};
    createInfo.allocator = &allocator;
    createInfo.queue = &queue;

    PalEventDriver* eventDriver = nullptr;
    if (palCreateEventDriver(&createInfo, &eventDriver) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create event driver with custom queue and allocator");
        return PAL_FALSE;
    }

    palSetEventDispatchMode(eventDriver, PAL_EVENT_TYPE_USER, PAL_DISPATCH_MODE_POLL);

    PalEvent pushed = {0};
    pushed.type = PAL_EVENT_TYPE_USER;
    pushed.data = 99;
    palPushEvent(eventDriver, &pushed);

    PalEvent polled = {0};
    if (!palPollEvent(eventDriver, &polled) || polled.data != 99) {
        palLog(nullptr, "Custom event queue push/poll failed");
        palDestroyEventDriver(eventDriver);
        return PAL_FALSE;
    }

    palDestroyEventDriver(eventDriver);

    if (allocCtx.allocations == 0 || allocCtx.allocations != allocCtx.deallocations) {
        palLog(nullptr, "Custom allocator allocations/deallocations mismatch");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running event test...");

    if (!testInvalidInputs()) {
        return -1;
    }

    if (!testPushCallback()) {
        return -1;
    }

    if (!testPushPoll()) {
        return -1;
    }

    if (!testCustomQueueAndAllocator()) {
        return -1;
    }

    return 0;
}