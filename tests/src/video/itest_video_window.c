#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include "pal2/core/pack.h"
#include "pal2/event/driver.h"

#include "pal2/video/init.h"
#include "pal2/video/keyboard.h"
#include "pal2/video/mouse.h"
#include "pal2/video/window.h"

#include "pal2/core/time.h"
#include <stdio.h>

typedef struct WindowNameBuildInfo {
    PalVideoFeatures feature;
    const char* label;
} WindowNameBuildInfo;

static inline uint64_t getCurrentTime(void)
{
    uint64_t now = palGetPerformanceCounter();
    uint64_t freq = palGetPerformanceFrequency();
    return (now / freq) * 1000 + ((now % freq) * 1000) / freq;
}

static void buildWindowTitle(
    char* buffer,
    size_t size,
    PalVideoFeatures features)
{
    int pos = snprintf(buffer, size, "Window (");
    PalBool hasFeature = PAL_FALSE;

    WindowNameBuildInfo infos[] = {
        {PAL_VIDEO_FEATURE_WINDOW_FLASH_CAPTION | PAL_VIDEO_FEATURE_WINDOW_FLASH_TRAY, "F1: Flash"},
        {PAL_VIDEO_FEATURE_WINDOW_SET_POS | PAL_VIDEO_FEATURE_WINDOW_SET_SIZE, "F2: Move/Resize"},
        {PAL_VIDEO_FEATURE_WINDOW_SET_STATE, "F3: Max/Restore"},
        {PAL_VIDEO_FEATURE_WINDOW_SET_STATE, "F4: Min"},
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
    PalWindow* window = nullptr;
    PalWindowCreateInfo createInfo = {0};
    createInfo.width = 640;
    createInfo.height = 480;

    PalResult result = palCreateWindow(&createInfo, &window);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palCreateWindow before palInitVideo");
        return PAL_FALSE;
    }

    int dummyHandle = 0;
    result = palAttachWindow(&dummyHandle, &window);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palAttachWindow before palInitVideo");
        return PAL_FALSE;
    }

    result = palDetachWindow(window, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palDetachWindow before palInitVideo");
        return PAL_FALSE;
    }

    if (palIsWindowVisible(nullptr) != PAL_FALSE) {
        palLog(nullptr, "Expected PAL_FALSE from palIsWindowVisible(nullptr)");
        return PAL_FALSE;
    }

    if (palGetFocusWindow() != nullptr) {
        palLog(nullptr, "Expected nullptr from palGetFocusWindow before palInitVideo");
        return PAL_FALSE;
    }

    palDestroyWindow(nullptr);
    palMinimizeWindow(nullptr);
    palMaximizeWindow(nullptr);
    palRestoreWindow(nullptr);
    palShowWindow(nullptr);
    palHideWindow(nullptr);
    palFlashWindow(nullptr, nullptr);
    palSetFocusWindow(nullptr);

    return PAL_TRUE;
}

static PalBool testWindowPropertiesAndQueries(
    PalWindow* window,
    PalVideoFeatures features)
{
    PalWindowHandleInfo handleInfo = {0};
    palGetWindowHandleInfo(window, &handleInfo);
    if (!handleInfo.nativeWindow) {
        palLog(nullptr, "palGetWindowHandleInfo returned nullptr nativeWindow");
        return PAL_FALSE;
    }

    if (features & PAL_VIDEO_FEATURE_WINDOW_GET_VISIBILITY) {
        if (!palIsWindowVisible(window)) {
            palLog(nullptr, "Expected newly shown window to be visible");
            return PAL_FALSE;
        }
    }

    if (features & PAL_VIDEO_FEATURE_WINDOW_GET_SIZE) {
        uint32_t width = 0;
        uint32_t height = 0;
        palGetWindowSize(window, &width, &height);
        if (width == 0 || height == 0) {
            palLog(nullptr, "palGetWindowSize returned 0 width or height");
            return PAL_FALSE;
        }
    }

    if (features & PAL_VIDEO_FEATURE_WINDOW_GET_STATE) {
        PalWindowState state = PAL_WINDOW_STATE_COUNT;
        palGetWindowState(window, &state);
        if (state >= PAL_WINDOW_STATE_COUNT) {
            palLog(nullptr, "palGetWindowState returned invalid state");
            return PAL_FALSE;
        }
    }

    if (features & PAL_VIDEO_FEATURE_WINDOW_GET_STYLE) {
        PalWindowStyle style = 0;
        palGetWindowStyle(window, &style);
    }

    if (features & PAL_VIDEO_FEATURE_WINDOW_GET_MONITOR) {
        PalMonitor* monitor = nullptr;
        palGetWindowMonitor(window, &monitor);
        if (!monitor) {
            palLog(nullptr, "palGetWindowMonitor returned nullptr");
            return PAL_FALSE;
        }
    }

    if ((features & PAL_VIDEO_FEATURE_WINDOW_SET_TITLE) && (features & PAL_VIDEO_FEATURE_WINDOW_GET_TITLE)) {
        const char* expectedTitle = "PAL Window Test";
        palSetWindowTitle(window, expectedTitle);

        size_t titleSize = 0;
        palGetWindowTitle(window, 0, &titleSize, nullptr);
        if (titleSize != strlen(expectedTitle) + 1) {
            palLog(nullptr, "Window title size query mismatch");
            return PAL_FALSE;
        }

        char titleBuffer[64] = {0};
        palGetWindowTitle(window, sizeof(titleBuffer), nullptr, titleBuffer);
        if (strcmp(titleBuffer, expectedTitle) != 0) {
            palLog(nullptr, "Retrieved window title mismatch");
            return PAL_FALSE;
        }

        char smallTitle[4];
        memset(smallTitle, 'X', sizeof(smallTitle));
        palGetWindowTitle(window, sizeof(smallTitle), nullptr, smallTitle);
        if (smallTitle[sizeof(smallTitle) - 1] != '\0') {
            palLog(nullptr, "Truncated window title is not null-terminated");
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static PalBool testInteractiveWindow(void)
{
    PalEventDriver* eventDriver = nullptr;
    PalWindow* window = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    PalBool ok = PAL_TRUE;
    PalBool maximized = PAL_FALSE;
    PalBool pendingFlash = PAL_FALSE;
    uint64_t flashStartTimeMs = 0;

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

    PalVideoFeatures features = palGetVideoFeatures();

    PalWindowCreateInfo windowCreateInfo = {0};
    windowCreateInfo.monitor = nullptr;
    windowCreateInfo.height = 480;
    windowCreateInfo.width = 640;
    windowCreateInfo.show = PAL_TRUE;

    char buffer[80];
    uint32_t bufferSize = sizeof(buffer) / sizeof(char);
    buildWindowTitle(buffer, bufferSize, features);
    windowCreateInfo.title = buffer;

    windowCreateInfo.style = PAL_WINDOW_STYLE_RESIZABLE;
    if (!(features & PAL_VIDEO_FEATURE_DECORATED_WINDOW)) {
        windowCreateInfo.style = PAL_WINDOW_STYLE_BORDERLESS;
    }

    result = palCreateWindow(&windowCreateInfo, &window);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create window");
        ok = PAL_FALSE;
        goto cleanup;
    }

    if (!testWindowPropertiesAndQueries(window, features)) {
        ok = PAL_FALSE;
        goto cleanup;
    }

    if ((features & PAL_VIDEO_FEATURE_WINDOW_SET_TITLE)) {
        palSetWindowTitle(window, buffer);
        palLog(nullptr, buffer);
    }

    for (uint32_t e = 0; e < PAL_EVENT_TYPE_COUNT; e++) {
        palSetEventDispatchMode(eventDriver, e, PAL_DISPATCH_MODE_POLL);
    }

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

            case PAL_EVENT_TYPE_WINDOW_SIZE: {
                uint32_t width, height;
                palUnpackUint32(event.data, &width, &height);
                palLog(nullptr, "Window Resized: (%u, %u)", width, height);
                break;
            }

            case PAL_EVENT_TYPE_WINDOW_MOVE: {
                int32_t x, y;
                palUnpackInt32(event.data, &x, &y);
                palLog(nullptr, "Window Moved: (%d, %d)", x, y);
                break;
            }

            case PAL_EVENT_TYPE_WINDOW_VISIBILITY: {
                if (event.data) {
                    palLog(nullptr, "Window is shown");
                } else {
                    palLog(nullptr, "Window is hidden");
                }
                break;
            }

            case PAL_EVENT_TYPE_WINDOW_STATE: {
                if (event.data == PAL_WINDOW_STATE_MAXIMIZED) {
                    palLog(nullptr, "Window maximized");
                } else if (event.data == PAL_WINDOW_STATE_MINIMIZED) {
                    palLog(nullptr, "Window minimized");
                } else {
                    palLog(nullptr, "Window restored");
                }
                break;
            }

            case PAL_EVENT_TYPE_WINDOW_FOCUS: {
                if (event.data) {
                    palLog(nullptr, "Window has gained focus");
                } else {
                    palLog(nullptr, "Window has lost focus");
                }
                break;
            }

            case PAL_EVENT_TYPE_MONITOR_DPI_CHANGED: {
                palLog(nullptr, "Monitor DPI: %u", (uint32_t)event.data);
                break;
            }

            case PAL_EVENT_TYPE_MONITOR_LIST_CHANGED: {
                palLog(nullptr, "Monitor List has been changed");
                break;
            }

            case PAL_EVENT_TYPE_WINDOW_DECORATION_MODE: {
                if (event.data == PAL_DECORATION_MODE_CLIENT_SIDE) {
                    palLog(nullptr, "Window Decoration Mode: Client Side");
                } else {
                    palLog(nullptr, "Window Decoration Mode: Server Side");
                }
                break;
            }

            case PAL_EVENT_TYPE_WINDOW_MODAL_BEGIN: {
                palLog(nullptr, "Window has entered modal mode");
                break;
            }

            case PAL_EVENT_TYPE_WINDOW_MODAL_END: {
                palLog(nullptr, "Window has exited modal mode");
                break;
            }

            case PAL_EVENT_TYPE_KEYCHAR: {
                uint32_t codepoint = (uint32_t)event.data;
                palLog(nullptr, "U+%04X", codepoint);
                break;
            }

            case PAL_EVENT_TYPE_KEYDOWN: {
                uint32_t keycode, scancode;
                palUnpackUint32(event.data, &keycode, &scancode);

                const char* keyName = palGetKeycodeName(keycode);
                const char* scancodeName = palGetScancodeName(scancode);
                palLog(nullptr, "Key pressed: (%s, %s)", keyName, scancodeName);

                if (keycode == PAL_KEYCODE_ESCAPE) {
                    running = PAL_FALSE;

                } else if (keycode == PAL_KEYCODE_F1) {
                    if (features & (PAL_VIDEO_FEATURE_WINDOW_FLASH_CAPTION | PAL_VIDEO_FEATURE_WINDOW_FLASH_TRAY)) {
                        palLog(nullptr, "Unfocus window now - flashing in 3 seconds...");
                        pendingFlash = PAL_TRUE;
                        flashStartTimeMs = getCurrentTime();
                    }

                } else if (keycode == PAL_KEYCODE_F2) {
                    if (features & PAL_VIDEO_FEATURE_WINDOW_SET_POS) {
                        palSetWindowPos(window, 120, 120);
                    }
                    if (features & PAL_VIDEO_FEATURE_WINDOW_SET_SIZE) {
                        palSetWindowSize(window, 800, 600);
                    }

                } else if (keycode == PAL_KEYCODE_F3 && (features & PAL_VIDEO_FEATURE_WINDOW_SET_STATE)) {
                    maximized = !maximized;
                    if (maximized) {
                        palMaximizeWindow(window);
                    } else {
                        palRestoreWindow(window);
                    }

                } else if (keycode == PAL_KEYCODE_F4 && (features & PAL_VIDEO_FEATURE_WINDOW_SET_STATE)) {
                    palMinimizeWindow(window);
                }
                break;
            }

            case PAL_EVENT_TYPE_KEYREPEAT: {
                uint32_t keycode, scancode;
                palUnpackUint32(event.data, &keycode, &scancode);

                const char* keyName = palGetKeycodeName(keycode);
                const char* scancodeName = palGetScancodeName(scancode);
                palLog(nullptr, "Key repeat: (%s, %s)", keyName, scancodeName);
                break;
            }

            case PAL_EVENT_TYPE_KEYUP: {
                uint32_t keycode, scancode;
                palUnpackUint32(event.data, &keycode, &scancode);

                const char* keyName = palGetKeycodeName(keycode);
                const char* scancodeName = palGetScancodeName(scancode);
                palLog(nullptr, "Key released: (%s, %s)", keyName, scancodeName);
                break;
            }

            case PAL_EVENT_TYPE_MOUSE_BUTTONDOWN: {
                uint32_t button, serial;
                palUnpackUint32(event.data, &button, &serial);

                const char* name = palGetMouseButtonName(button);
                palLog(nullptr, "Mouse Button pressed: %s", name);
                break;
            }

            case PAL_EVENT_TYPE_MOUSE_BUTTONUP: {
                uint32_t button, serial;
                palUnpackUint32(event.data, &button, &serial);

                const char* name = palGetMouseButtonName(button);
                palLog(nullptr, "Mouse Button released: %s", name);
                break;
            }

            case PAL_EVENT_TYPE_MOUSE_MOVE: {
                int32_t x, y;
                palUnpackInt32(event.data, &x, &y);
                palLog(nullptr, "Mouse Moved: (%d, %d)", x, y);
                break;
            }

            case PAL_EVENT_TYPE_MOUSE_DELTA: {
                float dx, dy;
                palUnpackFloat(event.data, &dx, &dy);
                palLog(nullptr, "Mouse Delta: (%.2f, %.2f)", dx, dy);
                break;
            }

            case PAL_EVENT_TYPE_MOUSE_WHEEL: {
                float dx, dy;
                palUnpackFloat(event.data, &dx, &dy);
                palLog(nullptr, "Mouse Wheel: (%.2f, %.2f)", dx, dy);
                break;
            }
            }
        }

        if (pendingFlash && (getCurrentTime() - flashStartTimeMs) >= 3000) {
            pendingFlash = PAL_FALSE;
            PalFlashInfo flashInfo = {0};
            if (features & PAL_VIDEO_FEATURE_WINDOW_FLASH_CAPTION) {
                flashInfo.flags |= PAL_FLASH_FLAG_CAPTION;
            }
            if (features & PAL_VIDEO_FEATURE_WINDOW_FLASH_TRAY) {
                flashInfo.flags |= PAL_FLASH_FLAG_TRAY;
            }
            flashInfo.count = 3;
            palFlashWindow(window, &flashInfo);
            palLog(nullptr, "Window flashed");
        }
    }

cleanup:
    if (window) {
        palDestroyWindow(window);
    }

    palShutdownVideo();

    if (eventDriver) {
        palDestroyEventDriver(eventDriver);
    }

    return ok;
}

int main(void)
{
    palLog(nullptr, "Running video window itest...");

    if (!testInvalidInputsBeforeInit()) {
        return -1;
    }

    if (!testInteractiveWindow()) {
        return -1;
    }

    return 0;
}