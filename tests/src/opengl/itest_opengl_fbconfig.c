#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include "pal2/opengl/fbconfig.h"
#include "pal2/opengl/init.h"
#include "pal2/video/init.h"

static void logConfig(const PalGLFBConfig* config)
{
    palLog(nullptr, "FB Config Index: %u", config->index);
    palLog(nullptr, " Red Bits: %u", config->redBits);
    palLog(nullptr, " Green Bits: %u", config->greenBits);
    palLog(nullptr, " Blue Bits: %u", config->blueBits);
    palLog(nullptr, " Alpha Bits: %u", config->alphaBits);
    palLog(nullptr, " Depth Bits: %u", config->depthBits);
    palLog(nullptr, " Stencil Bits: %u", config->stencilBits);
    palLog(nullptr, " Samples: %u", config->samples);

    palLog(nullptr, " DoubleBuffer: %s", config->doubleBuffer ? "True" : "False");
    palLog(nullptr, " Stereo: %s", config->stereo ? "True" : "False");
    palLog(nullptr, " sRGB: %s", config->sRGB ? "True" : "False");
    palLog(nullptr, "");
}

static PalBool testInteractiveFBConfig(void)
{
    PalGLFBConfig* fbConfigs = nullptr;
    PalBool videoInitialized = PAL_FALSE;
    PalBool glInitialized = PAL_FALSE;
    PalBool ok = PAL_TRUE;
    PalResult result = PAL_RESULT_SUCCESS;

    result = palInitVideo(nullptr, nullptr, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to initialize video");
        return PAL_FALSE;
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
        palLog(nullptr, "No supported FBConfig found");
        ok = PAL_FALSE;
        goto cleanup;
    }

    fbConfigs = palAllocate(nullptr, sizeof(PalGLFBConfig) * fbCount, 0);
    if (!fbConfigs) {
        palLog(nullptr, "Failed to allocate memory");
        ok = PAL_FALSE;
        goto cleanup;
    }

    result = palEnumerateGLFBConfigs(&fbCount, fbConfigs);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to enumerate GL FBConfigs");
        ok = PAL_FALSE;
        goto cleanup;
    }

    palLog(nullptr, "");
    for (uint32_t i = 0; i < fbCount; i++) {
        logConfig(&fbConfigs[i]);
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

    palLog(nullptr, "Desired GL FBConfig:");
    logConfig(&desired);

    palLog(nullptr, "Closest GL FBConfig:");
    logConfig(closest);

cleanup:
    if (fbConfigs) {
        palFree(nullptr, fbConfigs);
    }

    if (glInitialized) {
        palShutdownGL();
    }

    if (videoInitialized) {
        palShutdownVideo();
    }

    return ok;
}

int main(void)
{
    palLog(nullptr, "Running opengl fbconfig itest...");

    if (!testInteractiveFBConfig()) {
        return -1;
    }

    return 0;
}