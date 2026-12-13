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

#if PAL_HAS_X11_BACKEND

#include "pal2/video/cursor.h"
#include "x11_helper.h"

#include <X11/Xcursor/Xcursor.h>
#include <X11/cursorfont.h>

PalResult x11CreateCursor(
    const PalCursorCreateInfo* info,
    PalCursor** cursor)
{
    XcursorImage* image = g_X11.cursorImageCreate((int)info->width, (int)info->height);
    if (!image) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    image->xhot = (XcursorDim)info->xHotspot;
    image->yhot = (XcursorDim)info->yHotspot;

    // convert from RGBA8 to ARGB32
    uint32_t pixelCount = info->width * info->height;
    for (uint32_t i = 0; i < pixelCount; i++) {
        uint8_t r = info->pixels[i * 4 + 0];
        uint8_t g = info->pixels[i * 4 + 1];
        uint8_t b = info->pixels[i * 4 + 2];
        uint8_t a = info->pixels[i * 4 + 3];

        // clang-format off
        image->pixels[i] = ((XcursorPixel)a << 24) |
                           ((XcursorPixel)r << 16) |
                           ((XcursorPixel)g << 8) |
                           ((XcursorPixel)b);
        // clang-format on
    }

    Cursor _cursor = g_X11.cursorImageLoadCursor(g_X11.display, image);
    g_X11.cursorImageDestroy(image);

    if (!_cursor) {
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_NONE, 0);
    }

    *cursor = TO_PAL_HANDLE(PalCursor, _cursor);
    return PAL_RESULT_SUCCESS;
}

PalResult x11CreateCursorFrom(
    PalCursorType type,
    PalCursor** cursor)
{
    uint32_t shape = XC_left_ptr;

    switch (type) {
    case PAL_CURSOR_TYPE_ARROW: {
        shape = XC_left_ptr;
        break;
    }

    case PAL_CURSOR_TYPE_HAND: {
        shape = XC_hand2;
        break;
    }

    case PAL_CURSOR_TYPE_CROSS: {
        shape = XC_cross;
        break;
    }

    case PAL_CURSOR_TYPE_IBEAM: {
        shape = XC_xterm;
        break;
    }

    case PAL_CURSOR_TYPE_WAIT: {
        shape = XC_watch;
        break;
    }
    }

    Cursor _cursor = g_X11.createFontCursor(g_X11.display, shape);
    if (!_cursor) {
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_NONE, 0);
    }

    *cursor = TO_PAL_HANDLE(PalCursor, _cursor);
    return PAL_RESULT_SUCCESS;
}

void x11DestroyCursor(PalCursor* cursor)
{
    g_X11.freeCursor(g_X11.display, FROM_PAL_HANDLE(Cursor, cursor));
}

void x11ShowCursor(PalBool show)
{
    if (g_X11.cursorVisible == show) {
        return;
    }
    g_X11.cursorVisible = show;

    for (uint32_t i = 0; i < g_X11.maxWindowData; i++) {
        WindowData* data = &g_X11.windowData[i];
        if (!data->used) {
            continue;
        }

        Window xWin = FROM_PAL_HANDLE(Window, data->window);
        if (show && data->cursor != None) {
            g_X11.defineCursor(g_X11.display, xWin, data->cursor);
        } else if (show && data->cursor == None) {
            g_X11.undefineCursor(g_X11.display, xWin);
        } else if (!show) {
            g_X11.defineCursor(g_X11.display, xWin, g_X11.hiddenCursor);
        }
    }

    g_X11.flush(g_X11.display);
}

void x11ClipCursor(
    PalWindow* window,
    PalBool clip)
{
    Window xWin = FROM_PAL_HANDLE(Window, window);

    if (clip) {
        g_X11.grabPointer(g_X11.display, xWin, True, 0, GrabModeAsync, GrabModeAsync, xWin, None, CurrentTime);

    } else {
        g_X11.ungrabPointer(g_X11.display, CurrentTime);
    }

    g_X11.flush(g_X11.display);
}

void x11GetCursorPos(
    PalWindow* window,
    int32_t* x,
    int32_t* y)
{
    Window xWin = FROM_PAL_HANDLE(Window, window);
    Window root, child;
    int rootX, rootY, winX, winY;
    unsigned int mask;

    g_X11.queryPointer(g_X11.display, xWin, &root, &child, &rootX, &rootY, &winX, &winY, &mask);
    if (x) {
        *x = winX;
    }

    if (y) {
        *y = winY;
    }
}

void x11SetCursorPos(
    PalWindow* window,
    int32_t x,
    int32_t y)
{
    Window xWin = FROM_PAL_HANDLE(Window, window);
    g_X11.warpPointer(g_X11.display, None, xWin, 0, 0, 0, 0, x, y);
    g_X11.flush(g_X11.display);
}

void x11SetWindowCursor(
    PalWindow* window,
    PalCursor* cursor)
{
    Window xWin = FROM_PAL_HANDLE(Window, window);
    Cursor xCursor = FROM_PAL_HANDLE(Cursor, cursor);

    WindowData* data = x11FindWindowData(window);
    if (!data) {
        return;
    }

    if (xCursor) {
        data->cursor = xCursor;
        if (g_X11.cursorVisible) {
            g_X11.defineCursor(g_X11.display, xWin, xCursor);
        }
    } else {
        data->cursor = None;
        if (g_X11.cursorVisible) {
            g_X11.undefineCursor(g_X11.display, xWin);
        }
    }

    g_X11.flush(g_X11.display);
}

#endif // PAL_HAS_X11_BACKEND