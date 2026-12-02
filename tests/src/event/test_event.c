#include "pal2/core/log.h"
#include "pal2/event/driver.h"

typedef struct EventContext {
    uint32_t counter;
    PalEvent lastEvent;
} EventContext;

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

static PalBool pushCallback(void)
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
        event.userId = 0;

        palPushEvent(eventDriver, &event);
    }

    palDestroyEventDriver(eventDriver);
    if (context.counter != PAL_DEFAULT_QUEUE_EVENT_COUNT) {
        palLog(nullptr, "Callback event count mismatch");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool pushPoll(void)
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
        event.userId = 0;

        palPushEvent(eventDriver, &event);
    }

    PalEvent event = {0};
    uint64_t expectedFirstData = 1;
    while (palPollEvent(eventDriver, &event)) {
        if (event.data != expectedFirstData++) {
            palLog(nullptr, "Polled event order or overwrite mismatch");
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

static PalBool customQueue(void)
{
    EventContext context = {0};
    PalEventQueue queue = {0};
    queue.push = onCustomPush;
    queue.poll = onCustomPoll;
    queue.userData = &context;

    PalEventDriverCreateInfo createInfo = {0};
    createInfo.queue = &queue;

    PalEventDriver* eventDriver = nullptr;
    if (palCreateEventDriver(&createInfo, &eventDriver) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create event driver with custom queue");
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
    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running event test...");

    if (!pushCallback()) {
        return -1;
    }

    if (!pushPoll()) {
        return -1;
    }

    if (!customQueue()) {
        return -1;
    }

    return 0;
}