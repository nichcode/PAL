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

#include "debug_helper.h"

PalResult PAL_CALL enumerateAdaptersDebug(
    uint32_t* count,
    PalAdapter** adapters)
{
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL getAdapterInfoDebug(
    PalAdapter* adapter,
    PalAdapterInfo* info)
{

}

void PAL_CALL getAdapterCapabilitiesDebug(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps)
{

}

PalAdapterFeatures PAL_CALL getAdapterFeaturesDebug(PalAdapter* adapter)
{
    return 0;
}

uint32_t PAL_CALL getHighestSupportedShaderTargetDebug(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat)
{
    return 0;
}

uint64_t PAL_CALL getNativeHandleCapabilitiesDebug(PalAdapter* adapter)
{
    return 0;
}

PalResult PAL_CALL getNativeHandleDebug(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle)
{
    return PAL_RESULT_SUCCESS;
}