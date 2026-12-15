#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include "pal2/core/pack.h"
#include "pal2/core/time.h"
#include "pal2/event/driver.h"

#include "pal2/video/cursor.h"
#include "pal2/video/init.h"
#include "pal2/video/keyboard.h"
#include "pal2/video/window.h"

#include <stdio.h>

#define CURSOR_SIZE 24
#define INTERVAL 1.0
#define CURSOR_COUNT (PAL_CURSOR_TYPE_COUNT + 1)

typedef struct Timer {
    uint64_t frequency;
    uint64_t startTime;
} Timer;

typedef struct WindowNameBuildInfo {
    PalVideoFeatures feature;
    const char* label;
} WindowNameBuildInfo;

static inline double getTime(Timer* timer)
{
    uint64_t now = palGetPerformanceCounter();
    return (double)(now - timer->startTime) / (double)timer->frequency;
}

static void buildWindowTitle(
    char* buffer,
    size_t size,
    PalVideoFeatures features)
{
    int pos = snprintf(buffer, size, "Cursor Window (");
    PalBool hasFeature = PAL_FALSE;

    WindowNameBuildInfo infos[] = {
        {PAL_VIDEO_FEATURE_CURSOR_SET_VISIBILITY, "H: Hide"},
        {PAL_VIDEO_FEATURE_CLIP_CURSOR, "C: Clip"},
        {PAL_VIDEO_FEATURE_CURSOR_SET_POS, "M: Move"},
    };

    for (size_t i = 0; i < sizeof(infos) / sizeof(infos[0]); ++i) {
        if ((features & infos[i].feature) && pos > 0 && (size_t)pos < size) {
            pos += snprintf(buffer + pos, size - (size_t)pos, "%s%s", hasFeature ? ", " : "", infos[i].label);
            hasFeature = PAL_TRUE;
        }
    }

    if (pos > 0 && (size_t)pos < size) {
        snprintf(buffer + pos, size - (size_t)pos, "%sESC: Exit)", hasFeature ? ", " : "");
    }
}

static PalBool testInvalidInputsBeforeInit(void)
{
    PalCursor* cursor = nullptr;
    uint8_t dummyPixels[16] = {255};
    PalCursorCreateInfo info = {
        .pixels = dummyPixels,
        .width = 2,
        .height = 2,
        .xHotspot = 0,
        .yHotspot = 0,
    };

    if (palGetResultCode(palCreateCursor(&info, &cursor)) != PAL_RESULT_CODE_INVALID_OPERATION ||
        palGetResultCode(palCreateCursorFrom(PAL_CURSOR_TYPE_ARROW, &cursor)) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION before palInitVideo");
        return PAL_FALSE;
    }

    palShowCursor(PAL_TRUE);
    palClipCursor(nullptr, PAL_FALSE);
    palGetCursorPos(nullptr, nullptr, nullptr);
    palSetCursorPos(nullptr, 0, 0);
    palSetWindowCursor(nullptr, nullptr);
    palDestroyCursor(nullptr);

    return PAL_TRUE;
}

static PalBool testInvalidArgsAfterInit(void)
{
    PalCursor* cursor = nullptr;
    uint8_t dummyPixels[16] = {255};

    if (palGetResultCode(palCreateCursorFrom(PAL_CURSOR_TYPE_COUNT, &cursor)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palCreateCursorFrom(PAL_CURSOR_TYPE_ARROW, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT from palCreateCursorFrom");
        return PAL_FALSE;
    }

    PalCursorCreateInfo badInfo = {
        .pixels = dummyPixels,
        .width = 2,
        .height = 2,
        .xHotspot = 2,
        .yHotspot = 0,
    };

    if (palGetResultCode(palCreateCursor(nullptr, &cursor)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palCreateCursor(&badInfo, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palCreateCursor(&badInfo, &cursor)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT from palCreateCursor");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testInteractiveCursor(void)
{
    Timer timer;
    timer.frequency = palGetPerformanceFrequency();
    timer.startTime = palGetPerformanceCounter();
    double lastTime = getTime(&timer);

    PalEventDriver* eventDriver = nullptr;
    PalWindow* window = nullptr;
    PalCursor* cursors[CURSOR_COUNT] = {0};
    PalResult result = PAL_RESULT_SUCCESS;
    PalBool ok = PAL_TRUE;
    PalBool cursorVisible = PAL_TRUE;
    PalBool cursorClipped = PAL_FALSE;
    PalVideoFeatures features = 0;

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

    features = palGetVideoFeatures();
    if (!(features & PAL_VIDEO_FEATURE_WINDOW_SET_CURSOR)) {
        palLog(nullptr, "Window set cursor feature is not supported");
        goto cleanup;
    }

    uint8_t pixels[CURSOR_SIZE * CURSOR_SIZE * 4];
    for (int32_t y = 0; y < CURSOR_SIZE; ++y) {
        for (int32_t x = 0; x < CURSOR_SIZE; ++x) {
            int32_t i = (y * CURSOR_SIZE + x) * 4;
            int checker = ((x / 4) ^ (y / 4)) & 1;
            if (checker) {
                pixels[i + 0] = 255;
                pixels[i + 1] = 0;
                pixels[i + 2] = 0;
                pixels[i + 3] = 255;
            } else {
                pixels[i + 0] = 0;
                pixels[i + 1] = 0;
                pixels[i + 2] = 255;
                pixels[i + 3] = 255;
            }
        }
    }

    PalCursorCreateInfo cursorCreateInfo = {0};
    cursorCreateInfo.width = CURSOR_SIZE;
    cursorCreateInfo.height = CURSOR_SIZE;
    cursorCreateInfo.xHotspot = CURSOR_SIZE / 2;
    cursorCreateInfo.yHotspot = CURSOR_SIZE / 2;
    cursorCreateInfo.pixels = pixels;

    result = palCreateCursor(&cursorCreateInfo, &cursors[0]);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create cursor");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalCursorType cursorTypes[] = {
        PAL_CURSOR_TYPE_ARROW,
        PAL_CURSOR_TYPE_HAND,
        PAL_CURSOR_TYPE_CROSS,
        PAL_CURSOR_TYPE_IBEAM,
        PAL_CURSOR_TYPE_WAIT,
    };

    for (uint32_t i = 0; i < PAL_CURSOR_TYPE_COUNT; i++) {
        result = palCreateCursorFrom(cursorTypes[i], &cursors[i + 1]);
        if (result != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to create system cursor");
            ok = PAL_FALSE;
            goto cleanup;
        }
    }

    PalWindowCreateInfo windowCreateInfo = {0};
    windowCreateInfo.monitor = nullptr;
    windowCreateInfo.height = 480;
    windowCreateInfo.width = 640;
    windowCreateInfo.show = PAL_TRUE;

    char buffer[64];
    uint32_t bufferSize = sizeof(buffer) / sizeof(char);
    buildWindowTitle(buffer, bufferSize, features);
    windowCreateInfo.title = buffer;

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

    uint32_t cursorIndex = 0;
    palSetWindowCursor(window, cursors[cursorIndex]);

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

                } else if (keycode == PAL_KEYCODE_H && (features & PAL_VIDEO_FEATURE_CURSOR_SET_VISIBILITY)) {
                    cursorVisible = !cursorVisible;
                    palShowCursor(cursorVisible);

                } else if (keycode == PAL_KEYCODE_C && (features & PAL_VIDEO_FEATURE_CLIP_CURSOR)) {
                    cursorClipped = !cursorClipped;
                    palClipCursor(window, cursorClipped);

                } else if (keycode == PAL_KEYCODE_M && (features & PAL_VIDEO_FEATURE_CURSOR_SET_POS)) {
                    palSetCursorPos(window, 320, 240);
                    if (features & PAL_VIDEO_FEATURE_CURSOR_GET_POS) {
                        int32_t cx = 0;
                        int32_t cy = 0;
                        palGetCursorPos(window, &cx, &cy);
                        palLog(nullptr, "Cursor moved to: (%d, %d)", cx, cy);
                    }
                }
                break;
            }
            }
        }

        double now = getTime(&timer);
        if (now - lastTime >= INTERVAL) {
            cursorIndex = (cursorIndex + 1) % CURSOR_COUNT;
            palSetWindowCursor(window, cursors[cursorIndex]);
            lastTime = now;
        }
    }

cleanup:
    if (window) {
        if (cursorClipped && (features & PAL_VIDEO_FEATURE_CLIP_CURSOR)) {
            palClipCursor(window, PAL_FALSE);
        }

        if (!cursorVisible && (features & PAL_VIDEO_FEATURE_CURSOR_SET_VISIBILITY)) {
            palShowCursor(PAL_TRUE);
        }

        palSetWindowCursor(window, nullptr);
        palDestroyWindow(window);
    }

    for (uint32_t i = 0; i < CURSOR_COUNT; i++) {
        if (cursors[i]) {
            palDestroyCursor(cursors[i]);
        }
    }

    palShutdownVideo();

    if (eventDriver) {
        palDestroyEventDriver(eventDriver);
    }

    return ok;
}

int main(void)
{
    palLog(nullptr, "Running video cursor itest...");

    if (!testInvalidInputsBeforeInit()) {
        return -1;
    }

    if (!testInteractiveCursor()) {
        return -1;
    }

    return 0;
}