#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include "pal2/core/pack.h"
#include "pal2/event/driver.h"
#include "pal2/opengl/context.h"
#include "pal2/opengl/init.h"
#include "pal2/video/init.h"
#include "pal2/video/keyboard.h"
#include "pal2/video/window.h"

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480
#define GL_COLOR_BUFFER_BIT 0x00004000

typedef void(PAL_GL_APIENTRY* PFNGLCLEARCOLORPROC)(
    float red,
    float green,
    float blue,
    float alpha);

typedef void(PAL_GL_APIENTRY* PFNGLCLEARPROC)(uint32_t mask);

static PalBool testInteractiveContext(void)
{
    PalEventDriver* eventDriver = nullptr;
    PalWindow* window = nullptr;
    PalGLContext* context = nullptr;
    PalGLFBConfig* fbConfigs = nullptr;
    PalBool videoInitialized = PAL_FALSE;
    PalBool glInitialized = PAL_FALSE;
    PalBool contextCurrent = PAL_FALSE;
    PalBool ok = PAL_TRUE;
    PalResult result = PAL_RESULT_SUCCESS;

    PalEventDriverCreateInfo eventDriverCreateInfo = {0};
    result = palCreateEventDriver(&eventDriverCreateInfo, &eventDriver);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create event driver");
        return PAL_FALSE;
    }

    result = palInitVideo(nullptr, eventDriver, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to initialize video system");
        ok = PAL_FALSE;
        goto cleanup;
    }
    videoInitialized = PAL_TRUE;

    const void* videoInstance = palGetInstance();
    const PalBool* supportedAPIs = palGetSupportedGLAPIs(videoInstance);
    if (!supportedAPIs) {
        palLog(nullptr, "Failed to get supported OpenGL APIs");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalGLAPI openglAPI = PAL_GL_API_OPENGL;
    if (supportedAPIs[PAL_GL_API_OPENGL]) {
        openglAPI = PAL_GL_API_OPENGL;
    } else if (supportedAPIs[PAL_GL_API_OPENGL_ES]) {
        openglAPI = PAL_GL_API_OPENGL_ES;
    } else {
        palLog(nullptr, "No supported OpenGL APIs found");
        ok = PAL_FALSE;
        goto cleanup;
    }

    result = palInitGL(openglAPI, videoInstance, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to initialize OpenGL");
        ok = PAL_FALSE;
        goto cleanup;
    }
    glInitialized = PAL_TRUE;

    uint32_t fbCount = 0;
    result = palEnumerateGLFBConfigs(&fbCount, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to query GL FBConfig count");
        ok = PAL_FALSE;
        goto cleanup;
    }

    palLog(nullptr, "GL FBConfig count: %u", fbCount);
    if (fbCount == 0) {
        palLog(nullptr, "No supported GL FBConfigs found");
        ok = PAL_FALSE;
        goto cleanup;
    }

    fbConfigs = palAllocate(nullptr, sizeof(PalGLFBConfig) * fbCount, 0);
    if (!fbConfigs) {
        palLog(nullptr, "Failed to allocate memory for GL FBConfigs");
        ok = PAL_FALSE;
        goto cleanup;
    }

    result = palEnumerateGLFBConfigs(&fbCount, fbConfigs);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to enumerate GL FBConfigs");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalGLFBConfig desired = {
        .redBits = 8,
        .greenBits = 8,
        .blueBits = 8,
        .alphaBits = 8,
        .depthBits = 24,
        .stencilBits = 8,
        .samples = 2,
        .stereo = PAL_FALSE,
        .sRGB = PAL_TRUE,
        .doubleBuffer = PAL_TRUE,
    };

    const PalGLFBConfig* closest = palGetClosestGLFBConfig(fbConfigs, fbCount, &desired);
    if (!closest) {
        palLog(nullptr, "Failed to find closest GL FBConfig");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalWindowCreateInfo windowCreateInfo = {
        .monitor = nullptr,
        .height = WINDOW_HEIGHT,
        .width = WINDOW_WIDTH,
        .show = PAL_TRUE,
        .title = "Context Window (ESC: Exit)",
        .fbConfigBackend = PAL_FBCONFIG_BACKEND_PAL_OPENGL,
        .fbConfigIndex = closest->index,
    };

    PalVideoFeatures features = palGetVideoFeatures();
    if (!(features & PAL_VIDEO_FEATURE_DECORATED_WINDOW)) {
        windowCreateInfo.style = PAL_WINDOW_STYLE_BORDERLESS;
    }

    result = palCreateWindow(&windowCreateInfo, &window);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create window");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalWindowHandleInfo winHandle = {0};
    palGetWindowHandleInfo(window, &winHandle);

    PalGLWindow glWindow = {
        .instance = winHandle.nativeInstance,
        .window = winHandle.nativeHandle3 ? winHandle.nativeHandle3 : winHandle.nativeWindow,
    };

    const PalGLInfo* info = palGetGLInfo();
    if (!info) {
        palLog(nullptr, "Failed to get OpenGL info");
        ok = PAL_FALSE;
        goto cleanup;
    }

    palLog(nullptr, "GL Vendor: %s", info->vendor);
    palLog(nullptr, "GL Renderer: %s", info->graphicsCard);
    palLog(nullptr, "GL Version: %s (%u.%u)", info->version, info->major, info->minor);

    PalGLContextCreateInfo contextCreateInfo = {
        .window = &glWindow,
        .fbConfig = closest,
        .shareContext = nullptr,
        .profile = PAL_GL_PROFILE_NONE,
        .reset = PAL_GL_CONTEXT_RESET_NONE,
        .release = PAL_GL_RELEASE_BEHAVIOR_NONE,
        .forward = PAL_FALSE,
        .noError = PAL_FALSE,
        .debug = PAL_FALSE,
        .major = info->major,
        .minor = info->minor,
    };

    result = palCreateGLContext(&contextCreateInfo, &context);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create OpenGL context");
        ok = PAL_FALSE;
        goto cleanup;
    }

    result = palMakeContextCurrent(&glWindow, context);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to make OpenGL context current");
        ok = PAL_FALSE;
        goto cleanup;
    }
    contextCurrent = PAL_TRUE;

    if (info->extensions & PAL_GL_EXTENSION_SWAP_CONTROL) {
        palSetSwapInterval(1);
    }

    PFNGLCLEARCOLORPROC glClearColor = (PFNGLCLEARCOLORPROC)palGetGLProcAddress("glClearColor");
    PFNGLCLEARPROC glClear = (PFNGLCLEARPROC)palGetGLProcAddress("glClear");
    if (!glClearColor || !glClear) {
        palLog(nullptr, "Failed to load OpenGL clear functions");
        ok = PAL_FALSE;
        goto cleanup;
    }

    palSetEventDispatchMode(eventDriver, PAL_EVENT_TYPE_WINDOW_CLOSE, PAL_DISPATCH_MODE_POLL);
    palSetEventDispatchMode(eventDriver, PAL_EVENT_TYPE_KEYDOWN, PAL_DISPATCH_MODE_POLL);

    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);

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
                }
                break;
            }

            default: {
                break;
            }
            }
        }

        glClear(GL_COLOR_BUFFER_BIT);

        result = palSwapBuffers(&glWindow, context);
        if (result != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to swap buffers");
            ok = PAL_FALSE;
            goto cleanup;
        }
    }

cleanup:
    if (contextCurrent) {
        palMakeContextCurrent(nullptr, nullptr);
    }

    if (context) {
        palDestroyGLContext(context);
    }

    if (window) {
        palDestroyWindow(window);
    }

    if (glInitialized) {
        palShutdownGL();
    }

    if (videoInitialized) {
        palShutdownVideo();
    }

    if (eventDriver) {
        palDestroyEventDriver(eventDriver);
    }

    if (fbConfigs) {
        palFree(nullptr, fbConfigs);
    }

    return ok;
}

int main(void)
{
    palLog(nullptr, "Running opengl context itest...");

    if (!testInteractiveContext()) {
        return -1;
    }

    return 0;
}