/**
 * Copyright (C) 2025-2026 Nicholas Agbo <agbonicholas04@gmail.com>
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include "video_egl.h"
#include <string.h>

#ifndef _WIN32

VideoEGL g_VideoEgl = {0};
static eglGetProcAddressFn s_Load = nullptr;

typedef union EGLSymbol {
    void* raw;
    PalLibrarySymbol symbol;
} EGLSymbol;

static PalLibrarySymbol loadEGLProc(const char* name)
{
    if (g_VideoEgl.libegl) {
        PalLibrarySymbol sym = palGetSymbol(g_VideoEgl.libegl, name);
        if (sym) {
            return sym;
        }
    }

    if (s_Load) {
        EGLSymbol sym;
        sym.raw = s_Load(name);
        if (sym.raw) {
            return sym.symbol;
        }
    }

    return nullptr;
}

void loadVideoEGL(void)
{
    if (g_VideoEgl.libegl) {
        return;
    }

    g_VideoEgl.libegl = palLoadLibrary("libEGL.so.1");
    if (!g_VideoEgl.libegl) {
        g_VideoEgl.libegl = palLoadLibrary("libEGL.so");
    }

    if (g_VideoEgl.libegl) {
        s_Load = (eglGetProcAddressFn)palGetSymbol(g_VideoEgl.libegl, "eglGetProcAddress");

        g_VideoEgl.initialize = (eglInitializeFn)loadEGLProc("eglInitialize");
        g_VideoEgl.terminate = (eglTerminateFn)loadEGLProc("eglTerminate");
        g_VideoEgl.getDisplay = (eglGetDisplayFn)loadEGLProc("eglGetDisplay");
        g_VideoEgl.chooseConfig = (eglChooseConfigFn)loadEGLProc("eglChooseConfig");
        g_VideoEgl.getError = (eglGetErrorFn)loadEGLProc("eglGetError");
        g_VideoEgl.bindAPI = (eglBindAPIFn)loadEGLProc("eglBindAPI");
        g_VideoEgl.getConfigs = (eglGetConfigsFn)loadEGLProc("eglGetConfigs");
        g_VideoEgl.getConfigAttrib = (eglGetConfigAttribFn)loadEGLProc("eglGetConfigAttrib");
    }
}

void unloadVideoEGL(void)
{
    if (g_VideoEgl.libegl) {
        palFreeLibrary(g_VideoEgl.libegl);
    }

    memset(&g_VideoEgl, 0, sizeof(VideoEGL));
    s_Load = nullptr;
}

#endif // _WIN32