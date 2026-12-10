#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include "pal2/video/init.h"

typedef struct AllocatorContext {
    uint32_t allocations;
    uint32_t deallocations;
} AllocatorContext;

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

static PalBool testInvalidInputsAndUninitializedState(void)
{
    if (palGetVideoFeatures() != 0) {
        palLog(nullptr, "Expected 0 features before palInitVideo");
        return PAL_FALSE;
    }

    if (palGetInstance() != nullptr) {
        palLog(nullptr, "Expected nullptr instance before palInitVideo");
        return PAL_FALSE;
    }

    PalVideoDriver untouched = {0};
    untouched.type = PAL_VIDEO_DRIVER_TYPE_COUNT;
    untouched.id = 999;
    palGetVideoDriver(&untouched);
    if (untouched.type != PAL_VIDEO_DRIVER_TYPE_COUNT || untouched.id != 999) {
        palLog(nullptr, "palGetVideoDriver modified output while uninitialized");
        return PAL_FALSE;
    }

    uint32_t zeroCount = 0;
    PalVideoDriver dummyDriver = {0};
    palEnumerateVideoDrivers(nullptr, nullptr);
    palEnumerateVideoDrivers(&zeroCount, &dummyDriver);
    palSetVideoDriver(nullptr);
    palGetVideoDriver(nullptr);
    palUpdateVideo();
    palShutdownVideo();

    return PAL_TRUE;
}

static PalBool testDefaultVideoDriver(void)
{
    AllocatorContext allocContext = {0};
    PalAllocator allocator = {0};
    allocator.allocate = customAllocate;
    allocator.free = customFree;
    allocator.userData = &allocContext;

    PalResult result = palInitVideo(&allocator, nullptr, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to initialize video system");
        return PAL_FALSE;
    }

    /* Second palInitVideo call while active must succeed as a no-op */
    result = palInitVideo(nullptr, nullptr, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Repeated palInitVideo call did not return PAL_RESULT_SUCCESS");
        palShutdownVideo();
        return PAL_FALSE;
    }

    if (palGetInstance() == nullptr) {
        palLog(nullptr, "Video instance is nullptr");
        palShutdownVideo();
        return PAL_FALSE;
    }

    if (palGetVideoFeatures() == 0) {
        palLog(nullptr, "Video features reported as 0");
        palShutdownVideo();
        return PAL_FALSE;
    }

    /* palSetVideoDriver while already initialized must be ignored */
    PalVideoDriver activeBefore = {0};
    palGetVideoDriver(&activeBefore);

    PalVideoDriver ignored = {0};
    ignored.type = PAL_VIDEO_DRIVER_TYPE_UNKNOWN;
    ignored.id = UINT32_MAX;
    palSetVideoDriver(&ignored);

    PalVideoDriver activeAfter = {0};
    palGetVideoDriver(&activeAfter);
    if (activeAfter.type != activeBefore.type || activeAfter.id != activeBefore.id) {
        palLog(nullptr, "palSetVideoDriver was not ignored while video was initialized");
        palShutdownVideo();
        return PAL_FALSE;
    }

    palShutdownVideo();

    if (palGetInstance() != nullptr || palGetVideoFeatures() != 0) {
        palLog(nullptr, "Video state was not reset after palShutdownVideo");
        return PAL_FALSE;
    }

    if (allocContext.allocations != allocContext.deallocations) {
        palLog(nullptr, "Custom allocator leaked memory during video init/shutdown");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testSelectedVideoDriver(void)
{
    uint32_t driverCount = 0;
    palEnumerateVideoDrivers(&driverCount, nullptr);
    if (driverCount == 0) {
        palLog(nullptr, "No video drivers enumerated");
        return PAL_FALSE;
    }

    PalVideoDriver* drivers = palAllocate(nullptr, sizeof(PalVideoDriver) * driverCount, 0);
    if (!drivers) {
        palLog(nullptr, "Failed to allocate memory");
        return PAL_FALSE;
    }

    palEnumerateVideoDrivers(&driverCount, drivers);

    /* Pick the last enumerated driver that is available on this machine (features != 0) */
    PalVideoDriver selectedDriver = drivers[0];
    for (uint32_t i = driverCount; i > 0; i--) {
        if (drivers[i - 1].features != 0) {
            selectedDriver = drivers[i - 1];
            break;
        }
    }

    PalVideoDriver usedDriver = {0};

    palSetVideoDriver(&selectedDriver);
    PalResult result = palInitVideo(nullptr, nullptr, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(nullptr, drivers);
        palLog(nullptr, "Failed to initialize video system");
        return PAL_FALSE;
    }

    palGetVideoDriver(&usedDriver);
    palShutdownVideo();
    palFree(nullptr, drivers);

    if (usedDriver.features != selectedDriver.features) {
        palLog(nullptr, "Video driver features did not match requested driver");
        return PAL_FALSE;
    }

    if (usedDriver.id != selectedDriver.id) {
        palLog(nullptr, "Video driver ID did not match requested driver");
        return PAL_FALSE;
    }

    if (usedDriver.type != selectedDriver.type) {
        palLog(nullptr, "Video driver type did not match requested driver");
        return PAL_FALSE;
    }

    /* Unsupported driver must be ignored and fall back to a valid default */
    PalVideoDriver unsupported = {0};
    unsupported.type = PAL_VIDEO_DRIVER_TYPE_UNKNOWN;
    unsupported.id = UINT32_MAX;
    palSetVideoDriver(&unsupported);

    result = palInitVideo(nullptr, nullptr, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Video system failed to fall back when given unsupported driver");
        return PAL_FALSE;
    }

    palGetVideoDriver(&usedDriver);
    palShutdownVideo();

    if (usedDriver.type == PAL_VIDEO_DRIVER_TYPE_UNKNOWN) {
        palLog(nullptr, "Expected valid fallback driver type");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running video driver test...");

    if (!testInvalidInputsAndUninitializedState()) {
        return -1;
    }

    if (!testDefaultVideoDriver()) {
        return -1;
    }

    if (!testSelectedVideoDriver()) {
        return -1;
    }

    return 0;
}