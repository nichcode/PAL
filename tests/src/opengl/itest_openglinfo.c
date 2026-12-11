#include "pal2/core/log.h"
#include "pal2/opengl/init.h"
#include "pal2/video/init.h"

typedef struct ExtensionEntry {
    PalGLExtensions flag;
    const char* label;
} ExtensionEntry;

static const ExtensionEntry s_ExtensionEntries[] = {
    {PAL_GL_EXTENSION_CREATE_CONTEXT, "GL modern context creation"},
    {PAL_GL_EXTENSION_CONTEXT_PROFILE, "GL context profile"},
    {PAL_GL_EXTENSION_CONTEXT_PROFILE_ES2, "GL context profile (es2)"},
    {PAL_GL_EXTENSION_ROBUSTNESS, "GL robustness"},
    {PAL_GL_EXTENSION_NO_ERROR, "GL no error"},
    {PAL_GL_EXTENSION_PIXEL_FORMAT, "GL pixel format selection"},
    {PAL_GL_EXTENSION_MULTISAMPLE, "GL multisample"},
    {PAL_GL_EXTENSION_SWAP_CONTROL, "GL swap control"},
    {PAL_GL_EXTENSION_SWAP_CONTROL_TEAR, "GL swap control tear"},
    {PAL_GL_EXTENSION_FLUSH_CONTROL, "GL flush control"},
    {PAL_GL_EXTENSION_COLORSPACE_SRGB, "GL colorspace sRGB"},
};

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

static void logGLInfo(const PalGLInfo* info)
{
    palLog(nullptr, "GL Backend: %s", getBackendName(info->backend));
    palLog(nullptr, "GL API: %s", getAPIName(info->api));
    palLog(nullptr, "GL Version: (%u.%u)", info->major, info->minor);
    palLog(nullptr, "GL Version String: %s", info->version);
    palLog(nullptr, "Graphics Card Vendor: %s", info->vendor);
    palLog(nullptr, "Graphics Card: %s", info->graphicsCard);

    palLog(nullptr, "");
    palLog(nullptr, "Supported OpenGL Extensions:");

    uint32_t entryCount = sizeof(s_ExtensionEntries) / sizeof(s_ExtensionEntries[0]);
    for (uint32_t i = 0; i < entryCount; i++) {
        if (info->extensions & s_ExtensionEntries[i].flag) {
            palLog(nullptr, " %s", s_ExtensionEntries[i].label);
        }
    }
}

static PalBool testInteractiveGLInfo(void)
{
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

    const PalGLInfo* info = palGetGLInfo();
    if (!info) {
        palLog(nullptr, "Failed to get OpenGL info");
        ok = PAL_FALSE;
        goto cleanup;
    }

    logGLInfo(info);

cleanup:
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
    palLog(nullptr, "Running openglinfo itest...");

    if (!testInteractiveGLInfo()) {
        return -1;
    }

    return 0;
}