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

#ifndef EGL_BACKEND_H
#define EGL_BACKEND_H

#include "shared.h"
#if PLATFORM_EGL

#include "pal2/core/library.h"
#include "pal2/core/memory.h"
#include "pal2/opengl/context.h"

#ifndef GL_VENDOR
#define GL_VENDOR 0x1F00
#define GL_RENDERER 0x1F01
#define GL_VERSION 0x1F02
#define GL_EXTENSIONS 0x1F03
#endif // GL_VENDOR

typedef unsigned int GLenum;
typedef unsigned char GLubyte;
typedef int32_t EGLint;
typedef unsigned int EGLBoolean;
typedef unsigned int EGLenum;

typedef unsigned long int khronos_uintptr_t;
typedef khronos_uintptr_t EGLNativeWindowType;

typedef void* EGLConfig;
typedef void* EGLSurface;
typedef void* EGLContext;
typedef void* EGLDisplay;
typedef void* EGLNativeDisplayType;

#ifndef EGL_OPENGL_API
#define EGL_OPENGL_API 0x30A2
#define EGL_OPENGL_BIT 0x0008
#define EGL_OPENGL_ES_BIT 0x0001
#define EGL_OPENGL_ES_API 0x30A0
#define EGL_CLIENT_APIS 0x308D
#define EGL_NO_CONTEXT ((EGLContext) nullptr)
#define EGL_NO_DISPLAY ((EGLDisplay) nullptr)
#define EGL_NO_SURFACE ((EGLSurface) nullptr)
#define EGL_DEFAULT_DISPLAY ((EGLNativeDisplayType) nullptr)
#define EGL_GL_COLORSPACE 0x309D
#define EGL_COLORSPACE_sRGB 0x3089
#define EGL_COLORSPACE_LINEAR 0x308A
#define EGL_COLOR_BUFFER_TYPE 0x303F
#define EGL_OPENGL_ES_BIT 0x0001
#define EGL_OPENGL_ES_API 0x30A0
#define EGL_RENDERABLE_TYPE 0x3040
#define EGL_RGB_BUFFER 0x308E
#define EGL_ALPHA_SIZE 0x3021
#define EGL_BAD_ATTRIBUTE 0x3004
#define EGL_BAD_CONFIG 0x3005
#define EGL_BAD_CONTEXT 0x3006
#define EGL_BAD_SURFACE 0x300D
#define EGL_EXTENSIONS 0x3055
#define EGL_GREEN_SIZE 0x3023
#define EGL_MAX_PBUFFER_WIDTH 0x302C
#define EGL_NATIVE_VISUAL_ID 0x302E
#define EGL_NONE 0x3038
#define EGL_HEIGHT 0x3056
#define EGL_WIDTH 0x3057
#define EGL_OPENGL_ES_BIT 0x0001
#define EGL_OPENGL_ES2_BIT 0x0004
#define EGL_OPENGL_ES3_BIT 0x00000040

#define EGL_PBUFFER_BIT 0x0001
#define EGL_RED_SIZE 0x3024
#define EGL_BLUE_SIZE 0x3022
#define EGL_DEPTH_SIZE 0x3025
#define EGL_SAMPLES 0x3031
#define EGL_STENCIL_SIZE 0x3026
#define EGL_SURFACE_TYPE 0x3033
#define EGL_WINDOW_BIT 0x0004
#define EGL_CONTEXT_MAJOR_VERSION 0x3098
#define EGL_CONTEXT_MINOR_VERSION 0x30FB
#define EGL_CONTEXT_CLIENT_VERSION 0x3098

#define EGL_CONTEXT_MAJOR_VERSION_KHR 0x3098
#define EGL_CONTEXT_MINOR_VERSION_KHR 0x30FB
#define EGL_CONTEXT_FLAGS_KHR 0x30FC
#define EGL_CONTEXT_OPENGL_PROFILE_MASK_KHR 0x30FD
#define EGL_CONTEXT_OPENGL_RESET_NOTIFICATION_STRATEGY_KHR 0x31BD
#define EGL_NO_RESET_NOTIFICATION_KHR 0x31BE
#define EGL_LOSE_CONTEXT_ON_RESET_KHR 0x31BF
#define EGL_CONTEXT_OPENGL_DEBUG_BIT_KHR 0x00000001
#define EGL_CONTEXT_OPENGL_FORWARD_COMPATIBLE_BIT_KHR 0x00000002
#define EGL_CONTEXT_OPENGL_ROBUST_ACCESS_BIT_KHR 0x00000004
#define EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_KHR 0x00000001
#define EGL_CONTEXT_OPENGL_COMPATIBILITY_PROFILE_BIT_KHR 0x00000002
#define EGL_CONTEXT_OPENGL_ES2_PROFILE_BIT_EXT 0x00000004
#define EGL_FALSE 0
#define EGL_TRUE 1
#define EGL_DONT_CARE -1
#define EGL_NO_CONFIG_KHR (EGLConfig)0
#define EGL_OPENGL_ES3_BIT_KHR 0x00000040
#define EGL_CONTEXT_OPENGL_NO_ERROR_KHR 0x31B3
#define EGL_CONTEXT_RELEASE_BEHAVIOR_KHR 0x2097
#define EGL_CONTEXT_RELEASE_BEHAVIOR_FLUSH_KHR 0x2098
#define EGL_GL_COLORSPACE_KHR 0x309D
#define EGL_GL_COLORSPACE_SRGB_KHR 0x3089
#define EGL_GL_COLORSPACE_LINEAR_KHR 0x308A
#endif

typedef void* (*eglGetProcAddressFn)(const char*);

typedef EGLContext (*eglCreateContextFn)(
    EGLDisplay,
    EGLConfig,
    EGLContext,
    const EGLint*);

typedef EGLBoolean (*eglDestroyContextFn)(
    EGLDisplay,
    EGLContext);

typedef EGLBoolean (*eglMakeCurrentFn)(
    EGLDisplay,
    EGLSurface,
    EGLSurface,
    EGLContext);

typedef EGLBoolean (*eglSwapBuffersFn)(
    EGLDisplay,
    EGLSurface);

typedef EGLBoolean (*eglSwapIntervalFn)(
    EGLDisplay,
    EGLint);

typedef EGLBoolean (*eglInitializeFn)(
    EGLDisplay,
    EGLint*,
    EGLint*);

typedef EGLBoolean (*eglTerminateFn)(EGLDisplay);

typedef EGLDisplay (*eglGetDisplayFn)(EGLNativeDisplayType);

typedef EGLBoolean (*eglDestroySurfaceFn)(
    EGLDisplay,
    EGLSurface);

typedef EGLSurface (*eglCreatePbufferSurfaceFn)(
    EGLDisplay,
    EGLConfig,
    const EGLint*);

typedef EGLBoolean (*eglChooseConfigFn)(
    EGLDisplay,
    const EGLint*,
    EGLConfig*,
    EGLint,
    EGLint*);

typedef EGLBoolean (*eglGetConfigAttribFn)(
    EGLDisplay,
    EGLConfig,
    EGLint,
    EGLint*);

typedef EGLint (*eglGetErrorFn)(void);

typedef EGLBoolean (*eglBindAPIFn)(EGLenum);

typedef const char* (*eglQueryStringFn)(
    EGLDisplay,
    EGLint);

typedef EGLBoolean (*eglGetConfigsFn)(
    EGLDisplay,
    EGLConfig*,
    EGLint,
    EGLint*);

typedef EGLSurface (*eglCreateWindowSurfaceFn)(
    EGLDisplay,
    EGLConfig,
    EGLNativeWindowType,
    const EGLint*);

typedef const GLubyte* (*glGetStringFn)(GLenum);
typedef void (*glClearFn)(uint32_t);

typedef void (*glClearColorFn)(
    float,
    float,
    float,
    float);

typedef struct ContextData {
    PalBool used;
    EGLSurface surface;
    const void* window;
    PalGLContext* context;
} ContextData;

typedef struct EGL {
    PalLibrary* libegl;
    const void* instance;
    ContextData* contextData;
    EGLDisplay display;

    uint32_t maxContextData;
    EGLenum apiType;
    int apiTypeBit;
    const PalAllocator* allocator;

    eglGetProcAddressFn getProcAddress;
    eglCreateContextFn createContext;
    eglDestroyContextFn destroyContext;
    eglMakeCurrentFn makeCurrent;
    eglSwapBuffersFn swapBuffers;
    eglSwapIntervalFn swapInterval;
    eglInitializeFn initialize;
    eglTerminateFn terminate;
    eglGetDisplayFn getDisplay;
    eglDestroySurfaceFn destroySurface;
    eglCreatePbufferSurfaceFn createPbufferSurface;
    eglChooseConfigFn chooseConfig;
    eglGetConfigAttribFn getConfigAttrib;
    eglGetErrorFn getError;
    eglBindAPIFn bindAPI;
    eglQueryStringFn queryString;
    eglGetConfigsFn getConfigs;
    eglCreateWindowSurfaceFn createWindowSurface;

    glGetStringFn glGetString;
    glClearColorFn glClearColor;
    glClearFn glClear;
} EGL;

extern EGL g_Egl;

#endif // PAL_HAS_WAYLAND_BACKEND
#endif // EGL_BACKEND_H