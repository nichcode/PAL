#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include "pal2/video/init.h"

static PalBool defaultVideoDriver(void)
{
    PalResult result = palInitVideo(nullptr, nullptr, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to initialize video system");
        return PAL_FALSE;
    }

    if (palGetInstance() == nullptr) {
        palLog(nullptr, "Video instance is nullptr");
        palShutdownVideo();
        return PAL_FALSE;
    }

    palShutdownVideo();
    return PAL_TRUE;
}

static PalBool videoDriver(void)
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
    PalVideoDriver selectedDriver = drivers[driverCount - 1]; // select the last one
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

    // clang-format off
    if (usedDriver.features == selectedDriver.features && 
        usedDriver.id == selectedDriver.id &&
        usedDriver.type == selectedDriver.type) {
        return PAL_TRUE;
    }
    // clang-format on

    palLog(nullptr, "Video driver used was not the requested");
    return PAL_FALSE;
}

int main(void)
{
    palLog(nullptr, "Running video driver test...");

    if (!defaultVideoDriver()) {
        return -1;
    }

    if (!videoDriver()) {
        return -1;
    }

    return 0;
}