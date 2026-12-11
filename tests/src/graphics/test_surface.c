#include "helper.h"
#include "pal2/event/driver.h"
#include "pal2/system/platform.h"
#include "pal2/video/init.h"
#include "pal2/video/window.h"

#include <string.h>

typedef struct VideoWindowContext {
    PalEventDriver* eventDriver;
    PalWindow* window;
    void* nativeWindow;
    void* nativeInstance;
    PalWindowInstanceType instanceType;
} VideoWindowContext;

static PalWindowInstanceType getWindowInstanceType(void)
{
    PalPlatformInfo platformInfo = {0};
    palGetPlatformInfo(&platformInfo);

    PalWindowInstanceType windowInstanceType = PAL_WINDOW_INSTANCE_TYPE_XCB;
    if (platformInfo.apiType == PAL_PLATFORM_API_TYPE_WAYLAND) {
        windowInstanceType = PAL_WINDOW_INSTANCE_TYPE_WAYLAND;
    } else if (platformInfo.apiType == PAL_PLATFORM_API_TYPE_X11) {
        windowInstanceType = PAL_WINDOW_INSTANCE_TYPE_X11;
    } else if (platformInfo.apiType == PAL_PLATFORM_API_TYPE_WIN32) {
        windowInstanceType = PAL_WINDOW_INSTANCE_TYPE_WIN32;
    }

    return windowInstanceType;
}

static void destroyVideoWindowContext(VideoWindowContext* videoCtx)
{
    if (!videoCtx) {
        return;
    }

    if (videoCtx->window) {
        palDestroyWindow(videoCtx->window);
    }

    palShutdownVideo();

    if (videoCtx->eventDriver) {
        palDestroyEventDriver(videoCtx->eventDriver);
    }

    memset(videoCtx, 0, sizeof(*videoCtx));
}

static PalBool createVideoWindowContext(VideoWindowContext* videoCtx)
{
    memset(videoCtx, 0, sizeof(*videoCtx));

    PalEventDriverCreateInfo eventDriverInfo = {0};
    PalResult result = palCreateEventDriver(&eventDriverInfo, &videoCtx->eventDriver);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create event driver", result);
        return PAL_FALSE;
    }

    result = palInitVideo(nullptr, videoCtx->eventDriver, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to initialize video system", result);
        palDestroyEventDriver(videoCtx->eventDriver);
        videoCtx->eventDriver = nullptr;
        return PAL_FALSE;
    }

    PalWindowCreateInfo windowInfo = {0};
    windowInfo.monitor = nullptr;
    windowInfo.width = 320;
    windowInfo.height = 240;
    windowInfo.show = PAL_FALSE;
    windowInfo.title = "Surface Test Window";

    PalVideoFeatures videoFeatures = palGetVideoFeatures();
    if (!(videoFeatures & PAL_VIDEO_FEATURE_DECORATED_WINDOW)) {
        windowInfo.style = PAL_WINDOW_STYLE_BORDERLESS;
    }

    result = palCreateWindow(&windowInfo, &videoCtx->window);
    if (result != PAL_RESULT_SUCCESS || !videoCtx->window) {
        logResultError("Failed to create window for surface test", result);
        destroyVideoWindowContext(videoCtx);
        return PAL_FALSE;
    }

    PalWindowHandleInfo handleInfo = {0};
    palGetWindowHandleInfo(videoCtx->window, &handleInfo);

    videoCtx->nativeWindow = handleInfo.nativeWindow;
    videoCtx->nativeInstance = handleInfo.nativeInstance;
    videoCtx->instanceType = getWindowInstanceType();

    return PAL_TRUE;
}

static PalBool testCreateQueryAndDestroySurface(
    GraphicsTestEnv* env,
    const VideoWindowContext* videoCtx)
{
    PalSurface* surface = nullptr;
    PalResult result = palCreateSurface(
        env->device,
        videoCtx->nativeWindow,
        videoCtx->nativeInstance,
        videoCtx->instanceType,
        &surface);

    if (result != PAL_RESULT_SUCCESS || !surface) {
        logResultError("Failed to create presentation surface", result);
        return PAL_FALSE;
    }

    PalSurfaceCapabilities caps = {0};
    palGetSurfaceCapabilities(env->device, surface, &caps);

    if (caps.supportedFormats == 0 || caps.supportedPresentModes == 0 || caps.minImageCount == 0 ||
        !palIsSupported(caps.supportedPresentModes, PAL_PRESENT_MODE_FIFO)) {
        palLog(nullptr, "palGetSurfaceCapabilities returned invalid capabilities");
        palDestroySurface(surface);
        return PAL_FALSE;
    }

    if (env->queue && !palCanQueuePresent(env->queue, surface)) {
        palLog(nullptr, "Expected graphics queue to support presentation on surface");
        palDestroySurface(surface);
        return PAL_FALSE;
    }

    palDestroySurface(surface);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(
    GraphicsTestEnv* env,
    const VideoWindowContext* videoCtx)
{
    PalSurface* surface = nullptr;

    PalResult result = palCreateSurface(
        nullptr,
        videoCtx->nativeWindow,
        videoCtx->nativeInstance,
        videoCtx->instanceType,
        &surface);

    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateSurface");
        return PAL_FALSE;
    }

    result = palCreateSurface(env->device, nullptr, videoCtx->nativeInstance, videoCtx->instanceType, &surface);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr window in palCreateSurface");
        return PAL_FALSE;
    }

    result = palCreateSurface(
        env->device,
        videoCtx->nativeWindow,
        videoCtx->nativeInstance,
        PAL_WINDOW_INSTANCE_TYPE_COUNT,
        &surface);

    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for invalid instanceType in palCreateSurface");
        return PAL_FALSE;
    }

    result = palCreateSurface(
        env->device,
        videoCtx->nativeWindow,
        videoCtx->nativeInstance,
        videoCtx->instanceType,
        nullptr);

    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr surface output");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running surface test...");

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = PAL_ADAPTER_FEATURE_SWAPCHAIN,
        .preferredQueueType = PAL_QUEUE_TYPE_GRAPHICS,
        .createCommandResources = PAL_TRUE,
        .enableDebugging = PAL_FALSE,
    };

    GraphicsTestEnv env = {0};
    if (!createGraphicsTestEnv(&createInfo, &env)) {
        return -1;
    }

    if (!env.supported) {
        return 0;
    }

    VideoWindowContext videoCtx;
    if (!createVideoWindowContext(&videoCtx)) {
        destroyGraphicsTestEnv(&env);
        return -1;
    }

    int ret = 0;

    if (!testCreateQueryAndDestroySurface(&env, &videoCtx)) {
        ret = -1;
        goto cleanup;
    }

    if (!testInvalidArguments(&env, &videoCtx)) {
        ret = -1;
        goto cleanup;
    }

cleanup:
    destroyVideoWindowContext(&videoCtx);
    destroyGraphicsTestEnv(&env);
    return ret;
}