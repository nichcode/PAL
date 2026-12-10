#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include "pal2/video/init.h"
#include "pal2/video/monitor.h"
#include <string.h>

static void logMonitorMode(
    const PalMonitorMode* mode,
    uint32_t index)
{
    if (index == UINT32_MAX) {
        palLog(nullptr, " Current Mode:");
        palLog(nullptr, "  Size: (%u, %u)", mode->width, mode->height);
        palLog(nullptr, "  RefreshRate: %u", mode->refreshRate);
        palLog(nullptr, "  Bits Per Pixel: %u", mode->bpp);

    } else {
        palLog(nullptr, "  Mode Index: %u", index);
        palLog(nullptr, "   Size: (%u, %u)", mode->width, mode->height);
        palLog(nullptr, "   RefreshRate: %u", mode->refreshRate);
        palLog(nullptr, "   Bits Per Pixel: %u", mode->bpp);
    }

    palLog(nullptr, "");
}

static void logMonitorInfo(const PalMonitorInfo* info)
{
    palLog(nullptr, "Monitor Name: %s", info->name);
    palLog(nullptr, " Position: (%d, %d)", info->x, info->y);
    palLog(nullptr, " Size: (%u, %u)", info->width, info->height);
    palLog(nullptr, " DPI: %u", info->dpi);
    palLog(nullptr, " RefreshRate: %u", info->refreshRate);
    palLog(nullptr, " Primary: %s", info->primary ? "True" : "False");

    const char* orientationToString = "Landscape";
    switch (info->orientation) {
    case PAL_ORIENTATION_PORTRAIT:
        orientationToString = "Portrait";
        break;

    case PAL_ORIENTATION_LANDSCAPE_FLIPPED:
        orientationToString = "Landscape Flipped";
        break;

    case PAL_ORIENTATION_PORTRAIT_FLIPPED:
        orientationToString = "Portrait Flipped";
        break;
    }
    palLog(nullptr, " Orientation: %s", orientationToString);
}

static PalBool isModeSortedDescending(
    const PalMonitorMode* prev,
    const PalMonitorMode* curr)
{
    if (prev->width != curr->width) {
        return prev->width > curr->width;
    }

    if (prev->height != curr->height) {
        return prev->height > curr->height;
    }

    if (prev->refreshRate != curr->refreshRate) {
        return prev->refreshRate > curr->refreshRate;
    }

    return prev->bpp >= curr->bpp;
}

static PalBool testInvalidInputsBeforeInit(void)
{
    uint32_t count = 0;
    PalMonitor* monitor = nullptr;
    PalMonitorMode mode = {0};
    PalResult result = PAL_RESULT_SUCCESS;

    result = palEnumerateMonitors(&count, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palEnumerateMonitors before palInitVideo");
        return PAL_FALSE;
    }

    result = palSetMonitorMode(nullptr, &mode);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palSetMonitorMode before palInitVideo");
        return PAL_FALSE;
    }

    result = palValidateMonitorMode(nullptr, &mode);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palValidateMonitorMode before palInitVideo");
        return PAL_FALSE;
    }

    result = palSetMonitorOrientation(nullptr, PAL_ORIENTATION_LANDSCAPE);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palSetMonitorOrientation before palInitVideo");
        return PAL_FALSE;
    }

    palGetPrimaryMonitor(&monitor);
    palGetMonitorInfo(nullptr, nullptr);
    palEnumerateMonitorModes(nullptr, &count, nullptr);
    palGetCurrentMonitorMode(nullptr, nullptr);

    return PAL_TRUE;
}

static PalBool testInvalidArgsAfterInit(PalMonitor* monitor)
{
    uint32_t zeroCount = 0;
    PalMonitor* dummyMonitor = nullptr;
    PalMonitorMode mode = {0};
    PalResult result = PAL_RESULT_SUCCESS;

    result = palEnumerateMonitors(nullptr, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when count is nullptr in palEnumerateMonitors");
        return PAL_FALSE;
    }

    result = palEnumerateMonitors(&zeroCount, &dummyMonitor);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when count is 0 with non-null monitors");
        return PAL_FALSE;
    }

    result = palSetMonitorMode(nullptr, &mode);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when monitor is nullptr in palSetMonitorMode");
        return PAL_FALSE;
    }

    result = palSetMonitorMode(monitor, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when mode is nullptr in palSetMonitorMode");
        return PAL_FALSE;
    }

    result = palValidateMonitorMode(nullptr, &mode);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when monitor is nullptr in palValidateMonitorMode");
        return PAL_FALSE;
    }

    result = palValidateMonitorMode(monitor, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when mode is nullptr in palValidateMonitorMode");
        return PAL_FALSE;
    }

    result = palSetMonitorOrientation(nullptr, PAL_ORIENTATION_LANDSCAPE);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when monitor is nullptr in palSetMonitorOrientation");
        return PAL_FALSE;
    }

    result = palSetMonitorOrientation(monitor, PAL_ORIENTATION_COUNT);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT for invalid orientation in palSetMonitorOrientation");
        return PAL_FALSE;
    }

    palGetPrimaryMonitor(nullptr);
    palGetMonitorInfo(nullptr, nullptr);
    palEnumerateMonitorModes(nullptr, &zeroCount, nullptr);
    palGetCurrentMonitorMode(nullptr, nullptr);

    return PAL_TRUE;
}

static PalBool testInspectMonitors(void)
{
    PalMonitor** monitors = nullptr;
    uint32_t count = 0;
    PalResult result = PAL_RESULT_SUCCESS;
    PalBool ok = PAL_TRUE;

    result = palInitVideo(nullptr, nullptr, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to initialize video system");
        return PAL_FALSE;
    }

    PalVideoFeatures features = palGetVideoFeatures();

    result = palEnumerateMonitors(&count, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to query monitors");
        ok = PAL_FALSE;
        goto cleanup;
    }

    if (count == 0) {
        palLog(nullptr, "No monitor connected");
        ok = PAL_FALSE;
        goto cleanup;
    }

    palLog(nullptr, "Monitor Count: %u", count);

    monitors = palAllocate(nullptr, sizeof(PalMonitor*) * count, 0);
    if (!monitors) {
        palLog(nullptr, "Failed to allocate memory");
        ok = PAL_FALSE;
        goto cleanup;
    }

    result = palEnumerateMonitors(&count, monitors);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to query monitors");
        ok = PAL_FALSE;
        goto cleanup;
    }

    if (!testInvalidArgsAfterInit(monitors[0])) {
        ok = PAL_FALSE;
        goto cleanup;
    }

    if (features & PAL_VIDEO_FEATURE_MONITOR_GET_PRIMARY) {
        PalMonitor* primary = nullptr;
        palGetPrimaryMonitor(&primary);
        if (!primary) {
            palLog(nullptr, "palGetPrimaryMonitor returned nullptr");
            ok = PAL_FALSE;
            goto cleanup;
        }

        PalMonitorInfo primaryInfo = {0};
        palGetMonitorInfo(primary, &primaryInfo);
        if (!primaryInfo.primary) {
            palLog(nullptr, "Primary monitor info does not have primary == PAL_TRUE");
            ok = PAL_FALSE;
            goto cleanup;
        }
    }

    for (uint32_t i = 0; i < count; i++) {
        PalMonitor* monitor = monitors[i];
        PalMonitorInfo info = {0};
        palGetMonitorInfo(monitor, &info);
        logMonitorInfo(&info);

        if (info.width == 0 || info.height == 0 || info.orientation >= PAL_ORIENTATION_COUNT ||
            memchr(info.name, '\0', sizeof(info.name)) == nullptr) {
            palLog(nullptr, "Invalid monitor info fields");
            ok = PAL_FALSE;
            goto cleanup;
        }

        uint32_t modeCount = 0;
        palEnumerateMonitorModes(monitor, &modeCount, nullptr);
        palLog(nullptr, " Mode Count: %u", modeCount);

        if (modeCount > 0) {
            PalMonitorMode* modes = palAllocate(nullptr, sizeof(PalMonitorMode) * modeCount, 0);
            if (!modes) {
                palLog(nullptr, "Failed to allocate memory");
                ok = PAL_FALSE;
                goto cleanup;
            }

            palEnumerateMonitorModes(monitor, &modeCount, modes);

            for (uint32_t j = 0; j < modeCount; j++) {
                logMonitorMode(&modes[j], j);

                if (j > 0 && !isModeSortedDescending(&modes[j - 1], &modes[j])) {
                    palLog(nullptr, "Monitor modes are not sorted in descending order");
                    palFree(nullptr, modes);
                    ok = PAL_FALSE;
                    goto cleanup;
                }
            }

            if (features & PAL_VIDEO_FEATURE_MONITOR_VALIDATE_MODE) {
                if (palValidateMonitorMode(monitor, &modes[0]) != PAL_RESULT_SUCCESS) {
                    palLog(nullptr, "palValidateMonitorMode rejected a reported mode");
                    palFree(nullptr, modes);
                    ok = PAL_FALSE;
                    goto cleanup;
                }
            }

            palFree(nullptr, modes);
        }

        if (features & PAL_VIDEO_FEATURE_MONITOR_GET_MODE) {
            PalMonitorMode current = {0};
            palGetCurrentMonitorMode(monitor, &current);
            logMonitorMode(&current, UINT32_MAX);

            if (current.width == 0 || current.height == 0) {
                palLog(nullptr, "Current monitor mode has 0 width or height");
                ok = PAL_FALSE;
                goto cleanup;
            }
        }
    }

cleanup:
    if (monitors) {
        palFree(nullptr, monitors);
    }

    palShutdownVideo();
    return ok;
}

int main(void)
{
    palLog(nullptr, "Running monitor itest...");

    if (!testInvalidInputsBeforeInit()) {
        return -1;
    }

    if (!testInspectMonitors()) {
        return -1;
    }

    return 0;
}