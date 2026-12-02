#include "pal2/core/log.h"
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

int main(void)
{
    palLog(nullptr, "Running fbconfig itest...");

    PalResult result = palInitVideo(nullptr, nullptr, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to initialize video");
        return -1;
    }

    PalGLAPI openglAPI;
    const void* videoInstance = palGetInstance();
    const PalBool* supportedAPIs = palGetSupportedGLAPIs(videoInstance);
    if (supportedAPIs) {
        if (supportedAPIs[PAL_GL_API_OPENGL]) {
            openglAPI = PAL_GL_API_OPENGL;
        } else if (supportedAPIs[PAL_GL_API_OPENGL_ES]) {
            openglAPI = PAL_GL_API_OPENGL_ES;
        } else {
            palLog(nullptr, "No supported OpenGL APIs found");
            palShutdownVideo();
            return -1;
        }
        
    } else {
        palLog(nullptr, "Failed to get supported opengl apis");
        palShutdownVideo();
        return -1;
    }

    result = palInitGL(openglAPI, videoInstance, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to initialize opengl");
        palShutdownVideo();
        return -1;
    }

    uint32_t fbCount = 0;
    result = palEnumerateGLFBConfigs(&fbCount, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to query GL FBConfigs");
        palShutdownGL();
        palShutdownVideo();
        return -1;
    }

    palLog(nullptr, "GL FBConfig count: %u", fbCount);
    if (fbCount == 0) {
        palLog(nullptr, "No supported FBConfig found");
        palShutdownGL();
        palShutdownVideo();
        return -1;
    }

    PalGLFBConfig* fbConfigs = palAllocate(nullptr, sizeof(PalGLFBConfig) * fbCount, 0);
    if (!fbConfigs) {
        palLog(nullptr, "Failed to allocate memory");
        palShutdownGL();
        palShutdownVideo();
        return -1;
    }

    result = palEnumerateGLFBConfigs(&fbCount, fbConfigs);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(nullptr, fbConfigs);
        palLog(nullptr, "Failed to query GL FBConfigs");
        palShutdownGL();
        palShutdownVideo();
        return -1;
    }

    palLog(nullptr, "");
    for (uint32_t i = 0; i < fbCount; i++) {
        logConfig(&fbConfigs[i]);
    }

    PalGLFBConfig desired = {0};
    desired.redBits = 8;
    desired.greenBits = 8;
    desired.blueBits = 8;
    desired.alphaBits = 8;
    desired.depthBits = 24;
    desired.stencilBits = 8;
    desired.samples = 2;
    desired.stereo = PAL_FALSE;
    desired.sRGB = PAL_TRUE;
    desired.doubleBuffer = PAL_TRUE;

    const PalGLFBConfig* closest = palGetClosestGLFBConfig(fbConfigs, fbCount, &desired);
    if (!closest) {
        palFree(nullptr, fbConfigs);
        palLog(nullptr, "Failed to find closest GL FBConfig");
        palShutdownGL();
        palShutdownVideo();
        return -1;
    }

    palLog(nullptr, "Desired GL FBConfig:");
    logConfig(&desired);

    palLog(nullptr, "Closest GL FBConfig:");
    logConfig(closest);

    palFree(nullptr, fbConfigs);
    palShutdownGL();
    palShutdownVideo();

    return 0;
}