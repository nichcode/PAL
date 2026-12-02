#include "pal2/core/log.h"
#include "pal2/opengl/init.h"
#include "pal2/video/init.h"

static const char* getBackendName(PalGLBackend backend)
{
    switch (backend) {
    case PAL_GL_BACKEND_EGL:
        return "EGL";
    case PAL_GL_BACKEND_GLX:
        return "GLX";
    case PAL_GL_BACKEND_WGL:
        return "WGL";
    default:
        return "Unknown";
    }
}

static const char* getAPIName(PalGLAPI api)
{
    switch (api) {
    case PAL_GL_API_OPENGL:
        return "OpenGL";
    case PAL_GL_API_OPENGL_ES:
        return "OpenGL ES";
    default:
        return "Unknown";
    }
}

int main(void)
{
    palLog(nullptr, "Running openglinfo itest...");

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

    const PalGLInfo* info = palGetGLInfo();
    if (!info) {
        palLog(nullptr, "Failed to get opengl info");
        palShutdownGL();
        palShutdownVideo();
        return -1;
    }

    palLog(nullptr, "GL Backend: %s", getBackendName(info->backend));
    palLog(nullptr, "GL API: %s", getAPIName(info->api));
    palLog(nullptr, "GL Version: (%u.%u)", info->major, info->minor);
    palLog(nullptr, "GL Version String: %s", info->version);
    palLog(nullptr, "Graphics Card Vendor: %s", info->vendor);
    palLog(nullptr, "Graphics Card: %s", info->graphicsCard);

    palLog(nullptr, "");
    palLog(nullptr, "Supported OpenGL Extensions:");

    if (info->extensions & PAL_GL_EXTENSION_CREATE_CONTEXT) {
        palLog(nullptr, " GL modern context creation");
    }

    if (info->extensions & PAL_GL_EXTENSION_CONTEXT_PROFILE) {
        palLog(nullptr, " GL context profile");
    }

    if (info->extensions & PAL_GL_EXTENSION_CONTEXT_PROFILE_ES2) {
        palLog(nullptr, " GL context profile (es2)");
    }

    if (info->extensions & PAL_GL_EXTENSION_ROBUSTNESS) {
        palLog(nullptr, " GL robustness");
    }

    if (info->extensions & PAL_GL_EXTENSION_NO_ERROR) {
        palLog(nullptr, " GL no error");
    }

    if (info->extensions & PAL_GL_EXTENSION_PIXEL_FORMAT) {
        palLog(nullptr, " GL pixel format selection");
    }

    if (info->extensions & PAL_GL_EXTENSION_MULTISAMPLE) {
        palLog(nullptr, " GL multisample");
    }

    if (info->extensions & PAL_GL_EXTENSION_SWAP_CONTROL) {
        palLog(nullptr, " GL swap control");
    }

    if (info->extensions & PAL_GL_EXTENSION_SWAP_CONTROL_TEAR) {
        palLog(nullptr, " GL swap control tear");
    }

    if (info->extensions & PAL_GL_EXTENSION_FLUSH_CONTROL) {
        palLog(nullptr, " GL flush control");
    }

    if (info->extensions & PAL_GL_EXTENSION_COLORSPACE_SRGB) {
        palLog(nullptr, " GL colorspace sRGB");
    }

    palShutdownGL();
    palShutdownVideo();

    return 0;
}