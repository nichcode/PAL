#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include "pal2/core/pack.h"
#include "pal2/event/driver.h"
#include "pal2/video/init.h"

#include "pal2/video/icon.h"
#include "pal2/video/keyboard.h"
#include "pal2/video/window.h"

#define ICON_SIZE 32

static PalBool testInvalidInputsBeforeInit(void)
{
    PalIcon* icon = nullptr;
    uint8_t dummyPixels[16] = {255};
    PalIconCreateInfo info = {
        .pixels = dummyPixels,
        .width = 2,
        .height = 2,
    };

    if (palGetResultCode(palCreateIcon(&info, &icon)) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION when creating icon before palInitVideo");
        return PAL_FALSE;
    }

    palSetWindowIcon(nullptr, nullptr);
    palDestroyIcon(nullptr);

    return PAL_TRUE;
}

static PalBool testInvalidArgsAfterInit(void)
{
    PalIcon* icon = nullptr;
    uint8_t dummyPixels[16] = {255};
    PalIconCreateInfo badInfo = {
        .pixels = dummyPixels,
        .width = 0,
        .height = 2,
    };

    if (palGetResultCode(palCreateIcon(nullptr, &icon)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palCreateIcon(&badInfo, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palCreateIcon(&badInfo, &icon)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT from palCreateIcon");
        return PAL_FALSE;
    }

    badInfo.width = 2;
    badInfo.height = 0;
    if (palGetResultCode(palCreateIcon(&badInfo, &icon)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when height is 0");
        return PAL_FALSE;
    }

    badInfo.height = 2;
    badInfo.pixels = nullptr;
    if (palGetResultCode(palCreateIcon(&badInfo, &icon)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when pixels is nullptr");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testInteractiveIcon(void)
{
    PalEventDriver* eventDriver = nullptr;
    PalWindow* window = nullptr;
    PalIcon* icon = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    PalBool ok = PAL_TRUE;
    PalBool usingCustomIcon = PAL_TRUE;

    PalEventDriverCreateInfo eventDriverCreateInfo = {0};
    result = palCreateEventDriver(&eventDriverCreateInfo, &eventDriver);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create event driver");
        return PAL_FALSE;
    }

    result = palInitVideo(nullptr, eventDriver, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to initialize video system");
        palDestroyEventDriver(eventDriver);
        return PAL_FALSE;
    }

    if (!testInvalidArgsAfterInit()) {
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalVideoFeatures features = palGetVideoFeatures();
    if (!(features & PAL_VIDEO_FEATURE_WINDOW_SET_ICON)) {
        palLog(nullptr, "Window set icon feature is not supported");
        goto cleanup;
    }

    uint8_t pixels[ICON_SIZE * ICON_SIZE * 4];
    for (int32_t y = 0; y < ICON_SIZE; ++y) {
        for (int32_t x = 0; x < ICON_SIZE; ++x) {
            int32_t i = (y * ICON_SIZE + x) * 4;
            int checker = ((x / 8) ^ (y / 8)) & 1;
            if (checker) {
                pixels[i + 0] = 255;
                pixels[i + 1] = 0;
                pixels[i + 2] = 0;
                pixels[i + 3] = 255;
            } else {
                pixels[i + 0] = 0;
                pixels[i + 1] = 255;
                pixels[i + 2] = 0;
                pixels[i + 3] = 255;
            }
        }
    }

    PalIconCreateInfo iconCreateInfo = {0};
    iconCreateInfo.width = ICON_SIZE;
    iconCreateInfo.height = ICON_SIZE;
    iconCreateInfo.pixels = pixels;

    result = palCreateIcon(&iconCreateInfo, &icon);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create icon");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalWindowCreateInfo windowCreateInfo = {0};
    windowCreateInfo.monitor = nullptr;
    windowCreateInfo.height = 480;
    windowCreateInfo.width = 640;
    windowCreateInfo.show = PAL_TRUE;
    windowCreateInfo.title = "Icon Window (T: Toggle Icon, ESC: Exit)";

    if (!(features & PAL_VIDEO_FEATURE_DECORATED_WINDOW)) {
        windowCreateInfo.style = PAL_WINDOW_STYLE_BORDERLESS;
    }

    result = palCreateWindow(&windowCreateInfo, &window);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create window");
        ok = PAL_FALSE;
        goto cleanup;
    }

    palSetEventDispatchMode(eventDriver, PAL_EVENT_TYPE_WINDOW_CLOSE, PAL_DISPATCH_MODE_POLL);
    palSetEventDispatchMode(eventDriver, PAL_EVENT_TYPE_KEYDOWN, PAL_DISPATCH_MODE_POLL);
    palSetWindowIcon(window, icon);

    PalBool running = PAL_TRUE;
    while (running) {
        palUpdateVideo();

        PalEvent event;
        while (palPollEvent(eventDriver, &event)) {
            switch (event.type) {
            case PAL_EVENT_TYPE_WINDOW_CLOSE: {
                running = PAL_FALSE;
                break;
            }

            case PAL_EVENT_TYPE_KEYDOWN: {
                PalKeycode keycode = 0;
                palUnpackUint32(event.data, &keycode, nullptr);
                if (keycode == PAL_KEYCODE_ESCAPE) {
                    running = PAL_FALSE;
                } else if (keycode == PAL_KEYCODE_T) {
                    usingCustomIcon = !usingCustomIcon;
                    palSetWindowIcon(window, usingCustomIcon ? icon : nullptr);
                }
                break;
            }
            }
        }
    }

cleanup:
    if (window) {
        palSetWindowIcon(window, nullptr);
        palDestroyWindow(window);
    }

    if (icon) {
        palDestroyIcon(icon);
    }

    palShutdownVideo();

    if (eventDriver) {
        palDestroyEventDriver(eventDriver);
    }

    return ok;
}

int main(void)
{
    palLog(nullptr, "Running video icon itest...");

    if (!testInvalidInputsBeforeInit()) {
        return -1;
    }

    if (!testInteractiveIcon()) {
        return -1;
    }

    return 0;
}