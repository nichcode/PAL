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
#include "pal2/graphics/adapter.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL enumerateAdaptersD3D12(
    uint32_t* count,
    PalAdapter** outAdapters)
{
    (void)count;
    (void)outAdapters;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

void PAL_CALL getAdapterInfoD3D12(
    PalAdapter* adapter,
    PalAdapterInfo* info)
{
    (void)adapter;
    (void)info;
}

void PAL_CALL getAdapterCapabilitiesD3D12(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps)
{
    (void)adapter;
    (void)caps;
}

PalAdapterFeatures PAL_CALL getAdapterFeaturesD3D12(PalAdapter* adapter)
{
    (void)adapter;
    return 0;
}

uint32_t PAL_CALL getHighestSupportedShaderTargetD3D12(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat)
{
    (void)adapter;
    (void)shaderFormat;
    return 0;
}

#endif // PAL_HAS_D3D12_BACKEND