#include "helper.h"

typedef struct AllocatorContext {
    uint32_t allocations;
    uint32_t deallocations;
} AllocatorContext;

typedef struct DebugContext {
    uint32_t messageCount;
} DebugContext;

static void* PAL_CALL mockAllocate(
    void* userData,
    size_t size,
    size_t alignment)
{
    void* block = palAllocate(nullptr, size, alignment);
    if (!block) {
        return nullptr;
    }

    AllocatorContext* context = (AllocatorContext*)userData;
    context->allocations++;
    return block;
}

static void PAL_CALL mockFree(
    void* userData,
    void* ptr)
{
    if (!ptr) {
        return;
    }

    palFree(nullptr, ptr);

    AllocatorContext* context = (AllocatorContext*)userData;
    context->deallocations++;
}

static void PAL_CALL mockDebugCallback(
    void* userData,
    PalDebugMessageSeverity severity,
    PalDebugMessageType type,
    const char* msg)
{
    (void)severity;
    (void)type;
    (void)msg;

    if (userData) {
        DebugContext* context = (DebugContext*)userData;
        context->messageCount++;
    }
}

static PalBool testInvalidInitArguments(void)
{
    PalResult result = palInitGraphics(nullptr, nullptr, 1, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for non-zero backendCount with nullptr backends");
        return PAL_FALSE;
    }

    PalGraphicsBackendInfo dummyBackends[PAL_MAX_CUSTOM_BACKENDS + 1] = {0};
    result = palInitGraphics(nullptr, nullptr, PAL_MAX_CUSTOM_BACKENDS + 1, dummyBackends);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT when backendCount exceeds PAL_MAX_CUSTOM_BACKENDS");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testDefaultInitAndShutdown(void)
{
    // shutdown before initialization should return silently
    palShutdownGraphics();

    PalResult result = palInitGraphics(nullptr, nullptr, 0, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed default palInitGraphics", result);
        return PAL_FALSE;
    }

    // calling palInitGraphics when already initialized should succeed and do nothing
    result = palInitGraphics(nullptr, nullptr, 0, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Second palInitGraphics call failed", result);
        palShutdownGraphics();
        return PAL_FALSE;
    }

    palShutdownGraphics();

    // repeated shutdown should return silently
    palShutdownGraphics();
    return PAL_TRUE;
}

static PalBool testCustomAllocatorAndDebugger(void)
{
    AllocatorContext allocCtx = {0};
    PalAllocator allocator = {0};
    allocator.allocate = mockAllocate;
    allocator.free = mockFree;
    allocator.userData = &allocCtx;

    // debugger with nullptr callback should succeed with debugging disabled
    PalGraphicsDebugger nullCallbackDebugger = {0};
    PalResult result = palInitGraphics(&nullCallbackDebugger, &allocator, 0, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed palInitGraphics with nullptr debugger callback", result);
        return PAL_FALSE;
    }
    palShutdownGraphics();

    DebugContext debugCtx = {0};
    PalGraphicsDebugger debugger = {0};
    debugger.userData = &debugCtx;
    debugger.callback = mockDebugCallback;
    debugger.enableGPUValidation = PAL_FALSE;
    debugger.denyGeneral = PAL_FALSE;
    debugger.denyValidation = PAL_FALSE;
    debugger.denyPerformance = PAL_FALSE;
    debugger.denyInfoSeverity = PAL_FALSE;
    debugger.denyWarningSeverity = PAL_FALSE;
    debugger.denyErrorSeverity = PAL_FALSE;
    debugger.reserved = 0;

    result = palInitGraphics(&debugger, &allocator, 0, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed palInitGraphics with custom allocator and debugger", result);
        return PAL_FALSE;
    }

    palShutdownGraphics();

    if (allocCtx.allocations != allocCtx.deallocations) {
        palLog(
            nullptr,
            "Custom allocator leak detected: allocations (%u) != deallocations (%u)",
            allocCtx.allocations,
            allocCtx.deallocations);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running graphics init test...");

    if (!testInvalidInitArguments()) {
        return -1;
    }

    if (!testDefaultInitAndShutdown()) {
        return -1;
    }

    if (!testCustomAllocatorAndDebugger()) {
        return -1;
    }

    return 0;
}