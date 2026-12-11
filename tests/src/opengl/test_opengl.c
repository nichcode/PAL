#include <string.h>

#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include "pal2/event/driver.h"
#include "pal2/opengl/context.h"
#include "pal2/opengl/fbconfig.h"
#include "pal2/opengl/init.h"
#include "pal2/video/init.h"
#include "pal2/video/window.h"

#define TEST_WINDOW_WIDTH 320
#define TEST_WINDOW_HEIGHT 240

static PalBool testPreInitContract(void)
{
    PalGLContext* context = nullptr;
    PalGLContextCreateInfo createInfo = {0};
    PalGLWindow glWindow = {0};
    uint32_t count = 0;

    if (palGetResultCode(palCreateGLContext(&createInfo, &context)) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palCreateGLContext before palInitGL");
        return PAL_FALSE;
    }

    if (palGetResultCode(palMakeContextCurrent(&glWindow, nullptr)) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palMakeContextCurrent before palInitGL");
        return PAL_FALSE;
    }

    if (palGetResultCode(palSwapBuffers(&glWindow, nullptr)) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palSwapBuffers before palInitGL");
        return PAL_FALSE;
    }

    if (palGetResultCode(palEnumerateGLFBConfigs(&count, nullptr)) != PAL_RESULT_CODE_INVALID_OPERATION) {
        palLog(nullptr, "Expected INVALID_OPERATION from palEnumerateGLFBConfigs before palInitGL");
        return PAL_FALSE;
    }

    if (palGetGLInfo() != nullptr) {
        palLog(nullptr, "Expected nullptr from palGetGLInfo before palInitGL");
        return PAL_FALSE;
    }

    if (palGetGLProcAddress("glClear") != nullptr) {
        palLog(nullptr, "Expected nullptr from palGetGLProcAddress before palInitGL");
        return PAL_FALSE;
    }

    palSetSwapInterval(0);
    palDestroyGLContext(nullptr);
    palShutdownGL();

    return PAL_TRUE;
}

static PalBool testClosestFBConfigScoring(void)
{
    PalGLFBConfig configs[3] = {
        {
            .doubleBuffer = PAL_FALSE,
            .stereo = PAL_FALSE,
            .sRGB = PAL_FALSE,
            .index = 10,
            .redBits = 8,
            .greenBits = 8,
            .blueBits = 8,
            .alphaBits = 8,
            .depthBits = 16,
            .stencilBits = 0,
            .samples = 0,
        },
        {
            .doubleBuffer = PAL_TRUE,
            .stereo = PAL_FALSE,
            .sRGB = PAL_TRUE,
            .index = 20,
            .redBits = 8,
            .greenBits = 8,
            .blueBits = 8,
            .alphaBits = 8,
            .depthBits = 24,
            .stencilBits = 8,
            .samples = 4,
        },
        {
            .doubleBuffer = PAL_TRUE,
            .stereo = PAL_FALSE,
            .sRGB = PAL_TRUE,
            .index = 30,
            .redBits = 8,
            .greenBits = 8,
            .blueBits = 8,
            .alphaBits = 8,
            .depthBits = 24,
            .stencilBits = 8,
            .samples = 0,
        },
    };

    if (palGetClosestGLFBConfig(nullptr, 3, &configs[0]) != nullptr ||
        palGetClosestGLFBConfig(configs, 0, &configs[0]) != nullptr ||
        palGetClosestGLFBConfig(configs, 3, nullptr) != nullptr) {
        palLog(nullptr, "palGetClosestGLFBConfig did not reject invalid arguments");
        return PAL_FALSE;
    }

    PalGLFBConfig desiredStereo = configs[2];
    desiredStereo.stereo = PAL_TRUE;
    if (palGetClosestGLFBConfig(configs, 3, &desiredStereo) != nullptr) {
        palLog(nullptr, "palGetClosestGLFBConfig matched despite unsatisfied stereo constraint");
        return PAL_FALSE;
    }

    PalGLFBConfig desiredMSAA = {
        .doubleBuffer = PAL_TRUE,
        .stereo = PAL_FALSE,
        .sRGB = PAL_TRUE,
        .redBits = 8,
        .greenBits = 8,
        .blueBits = 8,
        .alphaBits = 8,
        .depthBits = 24,
        .stencilBits = 8,
        .samples = 4,
    };

    const PalGLFBConfig* match = palGetClosestGLFBConfig(configs, 3, &desiredMSAA);
    if (!match || match->index != 20) {
        palLog(nullptr, "palGetClosestGLFBConfig did not pick expected MSAA config (index 20)");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testFrontendValidationContract(const void* validInstance)
{
    if (palGetSupportedGLAPIs(nullptr) != nullptr) {
        palLog(nullptr, "palGetSupportedGLAPIs accepted nullptr instance");
        return PAL_FALSE;
    }

    if (palGetResultCode(palInitGL(PAL_GL_API_OPENGL, nullptr, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "palInitGL accepted nullptr instance");
        return PAL_FALSE;
    }

    if (palGetResultCode(palInitGL(PAL_GL_API_COUNT, validInstance, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "palInitGL accepted out-of-bounds API enum");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testPostInitValidationContract(void)
{
    PalGLContext* context = nullptr;
    PalGLFBConfig dummyConfig = {0};
    PalGLWindow dummyWindow = {
        .instance = (void*)1,
        .window = (void*)1,
    };

    if (palGetGLProcAddress(nullptr) != nullptr) {
        palLog(nullptr, "palGetGLProcAddress accepted nullptr name");
        return PAL_FALSE;
    }

    uint32_t zeroCount = 0;
    if (palGetResultCode(palEnumerateGLFBConfigs(nullptr, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palEnumerateGLFBConfigs(&zeroCount, &dummyConfig)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "palEnumerateGLFBConfigs failed argument validation");
        return PAL_FALSE;
    }

    PalGLContextCreateInfo validShape = {
        .window = &dummyWindow,
        .fbConfig = &dummyConfig,
        .profile = PAL_GL_PROFILE_NONE,
        .reset = PAL_GL_CONTEXT_RESET_NONE,
        .release = PAL_GL_RELEASE_BEHAVIOR_NONE,
        .major = 3,
        .minor = 3,
    };

    if (palGetResultCode(palCreateGLContext(nullptr, &context)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palCreateGLContext(&validShape, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "palCreateGLContext failed nullptr validation");
        return PAL_FALSE;
    }

    PalGLContextCreateInfo badEnum = validShape;
    badEnum.profile = PAL_GL_PROFILE_COUNT;
    if (palGetResultCode(palCreateGLContext(&badEnum, &context)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "palCreateGLContext failed profile enum bounds check");
        return PAL_FALSE;
    }

    badEnum = validShape;
    badEnum.reset = PAL_GL_CONTEXT_RESET_COUNT;
    if (palGetResultCode(palCreateGLContext(&badEnum, &context)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "palCreateGLContext failed reset enum bounds check");
        return PAL_FALSE;
    }

    badEnum = validShape;
    badEnum.release = PAL_GL_RELEASE_BEHAVIOR_COUNT;
    if (palGetResultCode(palCreateGLContext(&badEnum, &context)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "palCreateGLContext failed release enum bounds check");
        return PAL_FALSE;
    }

    PalGLContext* dummyContext = (PalGLContext*)1;
    if (palGetResultCode(palMakeContextCurrent(nullptr, dummyContext)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "palMakeContextCurrent accepted nullptr window with non-null context");
        return PAL_FALSE;
    }

    if (palGetResultCode(palSwapBuffers(nullptr, dummyContext)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palSwapBuffers(&dummyWindow, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "palSwapBuffers failed nullptr validation");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testBackendLifecycleAndContext(void)
{
    PalEventDriver* eventDriver = nullptr;
    PalWindow* window = nullptr;
    PalGLContext* context = nullptr;
    PalGLContext* sharedContext = nullptr;
    PalGLFBConfig* fbConfigs = nullptr;
    PalBool videoInitialized = PAL_FALSE;
    PalBool glInitialized = PAL_FALSE;
    PalBool contextCurrent = PAL_FALSE;
    PalBool ok = PAL_TRUE;
    PalResult result = PAL_RESULT_SUCCESS;

    PalEventDriverCreateInfo driverInfo = {0};
    result = palCreateEventDriver(&driverInfo, &eventDriver);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Could not create event driver");
        return PAL_FALSE;
    }

    result = palInitVideo(nullptr, eventDriver, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Could not initialize video");
        ok = PAL_FALSE;
        goto cleanup;
    }
    videoInitialized = PAL_TRUE;

    const void* instance = palGetInstance();
    if (!testFrontendValidationContract(instance)) {
        ok = PAL_FALSE;
        goto cleanup;
    }

    const PalBool* supportedAPIs = palGetSupportedGLAPIs(instance);
    if (!supportedAPIs) {
        palLog(nullptr, "palGetSupportedGLAPIs returned nullptr");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalGLAPI selectedAPI = PAL_GL_API_COUNT;
    for (uint32_t i = 0; i < PAL_GL_API_COUNT; i++) {
        if (supportedAPIs[i]) {
            selectedAPI = i;
            break;
        }
    }

    if (selectedAPI == PAL_GL_API_COUNT) {
        palLog(nullptr, "No OpenGL APIs reported as supported");
        ok = PAL_FALSE;
        goto cleanup;
    }

    result = palInitGL(selectedAPI, instance, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "palInitGL failed");
        ok = PAL_FALSE;
        goto cleanup;
    }
    glInitialized = PAL_TRUE;

    if (palInitGL(selectedAPI, instance, nullptr) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Second palInitGL call did not return PAL_RESULT_SUCCESS");
        ok = PAL_FALSE;
        goto cleanup;
    }

    if (!testPostInitValidationContract()) {
        ok = PAL_FALSE;
        goto cleanup;
    }

    const PalGLInfo* info = palGetGLInfo();
    if (!info || info->backend >= PAL_GL_BACKEND_COUNT || info->api != selectedAPI || info->vendor[0] == '\0' ||
        info->graphicsCard[0] == '\0' || info->version[0] == '\0') {
        palLog(nullptr, "PalGLInfo contains invalid or unpopulated fields");
        ok = PAL_FALSE;
        goto cleanup;
    }

    uint32_t totalConfigs = 0;
    result = palEnumerateGLFBConfigs(&totalConfigs, nullptr);
    if (result != PAL_RESULT_SUCCESS || totalConfigs == 0) {
        palLog(nullptr, "palEnumerateGLFBConfigs count query failed");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalGLFBConfig singleConfig = {0};
    uint32_t partialCount = 1;
    result = palEnumerateGLFBConfigs(&partialCount, &singleConfig);
    if (result != PAL_RESULT_SUCCESS || partialCount != 1) {
        palLog(nullptr, "palEnumerateGLFBConfigs failed partial capacity test");
        ok = PAL_FALSE;
        goto cleanup;
    }

    fbConfigs = palAllocate(nullptr, sizeof(PalGLFBConfig) * totalConfigs, 0);
    if (!fbConfigs) {
        palLog(nullptr, "Memory allocation failed");
        ok = PAL_FALSE;
        goto cleanup;
    }

    uint32_t fetchedCount = totalConfigs;
    result = palEnumerateGLFBConfigs(&fetchedCount, fbConfigs);
    if (result != PAL_RESULT_SUCCESS || fetchedCount != totalConfigs) {
        palLog(nullptr, "Full palEnumerateGLFBConfigs failed");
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
        .doubleBuffer = PAL_TRUE,
    };

    const PalGLFBConfig* chosen = palGetClosestGLFBConfig(fbConfigs, fetchedCount, &desired);
    if (!chosen) {
        palLog(nullptr, "palGetClosestGLFBConfig returned nullptr");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalWindowCreateInfo winInfo = {
        .width = TEST_WINDOW_WIDTH,
        .height = TEST_WINDOW_HEIGHT,
        .show = PAL_FALSE,
        .title = "CI Test Window",
        .fbConfigBackend = PAL_FBCONFIG_BACKEND_PAL_OPENGL,
        .fbConfigIndex = chosen->index,
    };

    PalVideoFeatures features = palGetVideoFeatures();
    if (!(features & PAL_VIDEO_FEATURE_DECORATED_WINDOW)) {
        winInfo.style = PAL_WINDOW_STYLE_BORDERLESS;
    }

    result = palCreateWindow(&winInfo, &window);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "palCreateWindow failed");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalWindowHandleInfo handleInfo = {0};
    palGetWindowHandleInfo(window, &handleInfo);

    PalGLWindow glWindow = {
        .instance = handleInfo.nativeInstance,
        .window = handleInfo.nativeHandle3 ? handleInfo.nativeHandle3 : handleInfo.nativeWindow,
    };

    PalGLContextCreateInfo ctxInfo = {
        .window = &glWindow,
        .fbConfig = chosen,
        .shareContext = nullptr,
        .profile = PAL_GL_PROFILE_NONE,
        .reset = PAL_GL_CONTEXT_RESET_NONE,
        .release = PAL_GL_RELEASE_BEHAVIOR_NONE,
        .major = info->major,
        .minor = info->minor,
    };

    result = palCreateGLContext(&ctxInfo, &context);
    if (result != PAL_RESULT_SUCCESS || !context) {
        palLog(nullptr, "palCreateGLContext failed");
        ok = PAL_FALSE;
        goto cleanup;
    }

    PalGLContextCreateInfo sharedCtxInfo = ctxInfo;
    sharedCtxInfo.shareContext = context;
    result = palCreateGLContext(&sharedCtxInfo, &sharedContext);
    if (result != PAL_RESULT_SUCCESS || !sharedContext) {
        palLog(nullptr, "Shared palCreateGLContext failed");
        ok = PAL_FALSE;
        goto cleanup;
    }

    result = palMakeContextCurrent(&glWindow, context);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "palMakeContextCurrent failed");
        ok = PAL_FALSE;
        goto cleanup;
    }
    contextCurrent = PAL_TRUE;

    if (!palGetGLProcAddress("glClear") || !palGetGLProcAddress("glGetString")) {
        palLog(nullptr, "palGetGLProcAddress failed to resolve core OpenGL functions");
        ok = PAL_FALSE;
        goto cleanup;
    }

    if (chosen->doubleBuffer) {
        result = palSwapBuffers(&glWindow, context);
        if (result != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "palSwapBuffers failed");
            ok = PAL_FALSE;
            goto cleanup;
        }
    }

    result = palMakeContextCurrent(nullptr, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Releasing current context failed");
        ok = PAL_FALSE;
        goto cleanup;
    }
    contextCurrent = PAL_FALSE;

cleanup:
    if (contextCurrent) {
        palMakeContextCurrent(nullptr, nullptr);
    }

    if (sharedContext) {
        palDestroyGLContext(sharedContext);
    }

    if (context) {
        palDestroyGLContext(context);
    }

    if (window) {
        palDestroyWindow(window);
    }

    if (glInitialized) {
        palShutdownGL();
        if (palGetGLInfo() != nullptr) {
            palLog(nullptr, "palGetGLInfo did not return nullptr after palShutdownGL");
            ok = PAL_FALSE;
        }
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
    palLog(nullptr, "Running opengl test...");

    if (!testPreInitContract()) {
        return -1;
    }

    if (!testClosestFBConfigScoring()) {
        return -1;
    }

    if (!testBackendLifecycleAndContext()) {
        return -1;
    }

    return 0;
}