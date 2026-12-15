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

#include "core/backend_core.h"
#include "pal2/core/result.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h>

#define WIDE_FORMAT_BUFFER_SIZE 1024

void backendFormatResult(
    PalResult result,
    size_t bufferSize,
    char* buffer)
{
    buffer[0] = '\0';

    PalResultSource source = palGetResultSource(result);
    if (source != PAL_RESULT_SOURCE_WIN32 && source != PAL_RESULT_SOURCE_D3D12) {
        return;
    }

    uint32_t code = palGetResultNativeCode(result);
    if (code == 0) {
        return;
    }

    wchar_t wideBuf[WIDE_FORMAT_BUFFER_SIZE];
    DWORD len = FormatMessageW(
        FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK,
        nullptr,
        code,
        0,
        wideBuf,
        WIDE_FORMAT_BUFFER_SIZE,
        nullptr);

    while (len > 0 && (wideBuf[len - 1] == L'\r' || wideBuf[len - 1] == L'\n' || wideBuf[len - 1] == L' ')) {
        wideBuf[--len] = L'\0';
    }

    if (len == 0) {
        return;
    }

    while (len > 0) {
        int written = WideCharToMultiByte(CP_UTF8, 0, wideBuf, (int)len, buffer, (int)bufferSize - 1, nullptr, nullptr);
        if (written > 0) {
            buffer[written] = '\0';
            return;
        }

        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER) {
            buffer[0] = '\0';
            return;
        }

        if (len >= 2 && wideBuf[len - 1] >= 0xDC00 && wideBuf[len - 1] <= 0xDFFF && wideBuf[len - 2] >= 0xD800 &&
            wideBuf[len - 2] <= 0xDBFF) {
            len -= 2;
        } else {
            len -= 1;
        }
    }

    buffer[0] = '\0';
}

#endif // _WIN32