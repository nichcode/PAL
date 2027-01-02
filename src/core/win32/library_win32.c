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
#include "pal2/core/library.h"
#include "pal2/core/memory.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h>

/** We use a union to avoid GCC and Clang warnings. This is needed since
 * we treat warnings as errors.
 */
typedef union Symbol {
    void* raw;
    FARPROC farProc;
    PalLibrarySymbol symbol;
} Symbol;

PalLibrary* backendLoadLibrary(const char* path)
{
    if (!path) {
        return nullptr;
    }

    int len = MultiByteToWideChar(CP_UTF8, 0, path, -1, nullptr, 0);
    if (len <= 0) {
        return nullptr;
    }

    wchar_t stackPath[MAX_PATH];
    wchar_t* widePath = stackPath;
    PalBool heapAllocated = PAL_FALSE;

    if (len > MAX_PATH) {
        widePath = palAllocate(nullptr, (size_t)len * sizeof(wchar_t), 0);
        if (!widePath) {
            return nullptr;
        }
        heapAllocated = PAL_TRUE;
    }

    MultiByteToWideChar(CP_UTF8, 0, path, -1, widePath, len);
    HMODULE module = LoadLibraryW(widePath);

    if (heapAllocated) {
        palFree(nullptr, widePath);
    }

    return (PalLibrary*)module;
}

PalLibrarySymbol backendGetSymbol(
    PalLibrary* library,
    const char* name)
{
    Symbol sym;
    sym.farProc = GetProcAddress((HMODULE)library, name);
    return sym.symbol;
}

void* backendGetGlobal(
    PalLibrary* library,
    const char* name)
{
    Symbol sym;
    sym.farProc = GetProcAddress((HMODULE)library, name);
    return sym.raw;
}

void backendFreeLibrary(PalLibrary* library)
{
    FreeLibrary((HMODULE)library);
}

#endif // _WIN32