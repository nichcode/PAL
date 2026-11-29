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

#include "d3d12_helper.h"
#include "pal2/graphics/format.h"

#if PAL_HAS_D3D12_BACKEND

void PAL_CALL enumerateFormatsD3D12(
    PalAdapter* adapter,
    uint32_t* count,
    PalFormatInfo* outFormats)
{
    (void)adapter;
    (void)count;
    (void)outFormats;
}

PalBool PAL_CALL isFormatSupportedD3D12(
    PalAdapter* adapter,
    PalFormat format)
{
    (void)adapter;
    (void)format;
    return PAL_FALSE;
}

PalImageUsages PAL_CALL queryFormatImageUsagesD3D12(
    PalAdapter* adapter,
    PalFormat format)
{
    (void)adapter;
    (void)format;
    return 0;
}

PalSampleCount PAL_CALL queryFormatSampleCountD3D12(
    PalAdapter* adapter,
    PalFormat format)
{
    (void)adapter;
    (void)format;
    return 0;
}

#endif // PAL_HAS_D3D12_BACKEND