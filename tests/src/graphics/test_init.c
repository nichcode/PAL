#include "helper.h"
#include "pal2/graphics/vtable1.h"
#include "pal2/graphics/vtable2.h"

typedef struct AllocatorContext {
    uint32_t allocations;
    uint32_t deallocations;
} AllocatorContext;

typedef struct DebugContext {
    uint32_t messageCount;
} DebugContext;

typedef struct MockAdapter {
    void* internalHeader;
} MockAdapter;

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

static MockAdapter s_MockAdapter = {0};

static PalResult PAL_CALL mockEnumerateAdapters(
    uint32_t* count,
    PalAdapter** adapters)
{
    if (!adapters) {
        *count = 1;
        return PAL_RESULT_SUCCESS;
    }

    if (*count > 0) {
        *count = 1;
        adapters[0] = (PalAdapter*)&s_MockAdapter;
    }

    return PAL_RESULT_SUCCESS;
}

static void PAL_CALL mockGetAdapterInfo(
    PalAdapter* adapter,
    PalAdapterInfo* info)
{
    (void)adapter;
    memset(info, 0, sizeof(*info));
    strcpy(info->name, "Mock Adapter");
    strcpy(info->backendName, "MockBackend");
    info->type = PAL_ADAPTER_TYPE_VIRTUAL;
    info->apiType = PAL_ADAPTER_API_TYPE_UNKNOWN;
    info->vtableVersion = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_1;
}

static void PAL_CALL mockGetAdapterCapabilities(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps)
{
    (void)adapter;
    memset(caps, 0, sizeof(*caps));
}

static PalAdapterFeatures PAL_CALL mockGetAdapterFeatures(PalAdapter* adapter)
{
    (void)adapter;
    return PAL_ADAPTER_FEATURE_NONE;
}

static uint32_t PAL_CALL mockGetHighestSupportedShaderTarget(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat)
{
    (void)adapter;
    (void)shaderFormat;
    return 0;
}

static PalResult PAL_CALL mockCreateDevice(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** device)
{
    (void)adapter;
    (void)features;
    (void)device;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

static PalBool PAL_CALL mockCanQueueShareOwnership(
    PalQueue* a,
    PalQueue* b)
{
    (void)a;
    (void)b;
    return PAL_FALSE;
}

static PalBool PAL_CALL mockCanQueueUseUsageState(
    PalQueue* queue,
    PalUsageState state)
{
    (void)queue;
    (void)state;
    return PAL_FALSE;
}

static PalBool PAL_CALL mockCanQueueUsePipelineStages(
    PalQueue* queue,
    PalPipelineStages stages)
{
    (void)queue;
    (void)stages;
    return PAL_FALSE;
}

static void PAL_CALL mockCmdImageOwnershipTransfer(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    (void)srcCmdBuffer;
    (void)dstCmdBuffer;
    (void)image;
    (void)subresourceRange;
    (void)srcUsageState;
    (void)srcPipelineStages;
}

static void PAL_CALL mockCmdBufferOwnershipTransfer(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    (void)srcCmdBuffer;
    (void)dstCmdBuffer;
    (void)buffer;
    (void)srcUsageState;
    (void)srcPipelineStages;
}

static PalBool testDefaultInitAndShutdown(void)
{
    // Shutdown before initialization should return silently
    palShutdownGraphics();

    PalResult result = palInitGraphics(nullptr, nullptr, 0, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed default palInitGraphics", result);
        return PAL_FALSE;
    }

    // Calling palInitGraphics when already initialized should succeed and do nothing
    result = palInitGraphics(nullptr, nullptr, 0, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Second palInitGraphics call failed", result);
        palShutdownGraphics();
        return PAL_FALSE;
    }

    palShutdownGraphics();

    // Repeated shutdown should return silently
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

    PalResult result = palInitGraphics(&debugger, &allocator, 0, nullptr);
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

static PalBool testCustomBackendRegistration(void)
{
    PalGraphicsBackendVtable1 vtable1 = {0};
    vtable1.enumerateAdapters = mockEnumerateAdapters;
    vtable1.getAdapterInfo = mockGetAdapterInfo;
    vtable1.getAdapterCapabilities = mockGetAdapterCapabilities;
    vtable1.getAdapterFeatures = mockGetAdapterFeatures;
    vtable1.getHighestSupportedShaderTarget = mockGetHighestSupportedShaderTarget;
    vtable1.createDevice = mockCreateDevice;

    PalGraphicsBackendInfo backendInfo = {0};
    backendInfo.vtable = &vtable1;
    backendInfo.version = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_1;
    backendInfo.reserved = 0;

    PalResult result = palInitGraphics(nullptr, nullptr, 1, &backendInfo);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed palInitGraphics with valid custom vtable1 backend", result);
        return PAL_FALSE;
    }

    uint32_t count = 0;
    result = palEnumerateAdapters(&count, nullptr);
    if (result != PAL_RESULT_SUCCESS || count == 0) {
        logResultError("Failed to enumerate adapters with custom backend", result);
        palShutdownGraphics();
        return PAL_FALSE;
    }

    PalAdapter** adapters = palAllocate(nullptr, sizeof(PalAdapter*) * count, 0);
    if (!adapters) {
        palLog(nullptr, "Failed to allocate adapter array");
        palShutdownGraphics();
        return PAL_FALSE;
    }

    result = palEnumerateAdapters(&count, adapters);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to get adapters with custom backend", result);
        palFree(nullptr, adapters);
        palShutdownGraphics();
        return PAL_FALSE;
    }

    PalBool foundMockAdapter = PAL_FALSE;
    for (uint32_t i = 0; i < count; i++) {
        PalAdapterInfo info = {0};
        palGetAdapterInfo(adapters[i], &info);
        if (strcmp(info.backendName, "MockBackend") == 0) {
            foundMockAdapter = PAL_TRUE;
            break;
        }
    }

    palFree(nullptr, adapters);
    palShutdownGraphics();

    if (!foundMockAdapter) {
        palLog(nullptr, "Custom backend adapter was not enumerated");
        return PAL_FALSE;
    }

    // Valid custom vtable2 backend
    PalGraphicsBackendVtable2 vtable2 = {0};
    vtable2.vtable1 = &vtable1;
    vtable2.canQueueShareOwnership = mockCanQueueShareOwnership;
    vtable2.canQueueUseUsageState = mockCanQueueUseUsageState;
    vtable2.canQueueUsePipelineStages = mockCanQueueUsePipelineStages;
    vtable2.cmdImageOwnershipTransfer = mockCmdImageOwnershipTransfer;
    vtable2.cmdBufferOwnershipTransfer = mockCmdBufferOwnershipTransfer;

    PalGraphicsBackendInfo backend2Info = {0};
    backend2Info.vtable = &vtable2;
    backend2Info.version = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2;
    backend2Info.reserved = 0;

    result = palInitGraphics(nullptr, nullptr, 1, &backend2Info);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed palInitGraphics with valid custom vtable2 backend", result);
        return PAL_FALSE;
    }

    palShutdownGraphics();
    return PAL_TRUE;
}

static PalBool testInvalidArguments(void)
{
    // backendCount > 0 with nullptr backends array
    PalResult result = palInitGraphics(nullptr, nullptr, 1, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT when backendCount > 0 and backends is nullptr");
        return PAL_FALSE;
    }

    // backendCount > PAL_MAX_CUSTOM_BACKENDS
    PalGraphicsBackendInfo dummyBackends[PAL_MAX_CUSTOM_BACKENDS + 1] = {0};
    result = palInitGraphics(nullptr, nullptr, PAL_MAX_CUSTOM_BACKENDS + 1, dummyBackends);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT when backendCount exceeds PAL_MAX_CUSTOM_BACKENDS");
        return PAL_FALSE;
    }

    // custom backend vtable1 missing required vtable1 functions
    PalGraphicsBackendVtable1 incompleteVtable1 = {0};
    PalGraphicsBackendInfo incompleteBackend = {0};
    incompleteBackend.vtable = &incompleteVtable1;
    incompleteBackend.version = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_1;
    incompleteBackend.reserved = 0;

    result = palInitGraphics(nullptr, nullptr, 1, &incompleteBackend);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for incomplete vtable1");
        return PAL_FALSE;
    }

    // custom backend vtable2 missing required vtable2 functions
    PalGraphicsBackendVtable2 incompleteVtable2 = {0};
    PalGraphicsBackendInfo incompleteBackend2 = {0};
    incompleteBackend2.vtable = &incompleteVtable2;
    incompleteBackend2.version = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2;
    incompleteBackend2.reserved = 0;

    result = palInitGraphics(nullptr, nullptr, 1, &incompleteBackend2);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for incomplete vtable2");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running graphics init test...");

    if (!testDefaultInitAndShutdown()) {
        return -1;
    }

    if (!testCustomAllocatorAndDebugger()) {
        return -1;
    }

    if (!testCustomBackendRegistration()) {
        return -1;
    }

    if (!testInvalidArguments()) {
        return -1;
    }

    return 0;
}