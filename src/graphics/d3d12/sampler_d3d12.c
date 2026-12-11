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
#include "pal2/graphics/sampler.h"

#if PAL_HAS_D3D12_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static D3D12_FILTER filterToD3D12(
    PalFilterMode minFilter,
    PalFilterMode magFilter,
    PalSamplerMipmapMode mode,
    PalBool enableAnisotropy,
    PalBool enableCompare)
{
    if (enableAnisotropy) {
        if (enableCompare) {
            return D3D12_FILTER_COMPARISON_ANISOTROPIC;
        }
        return D3D12_FILTER_ANISOTROPIC;
    }

    int filter = 0;
    if (minFilter == PAL_FILTER_MODE_LINEAR) {
        filter |= (1 << 4);
    }

    if (magFilter == PAL_FILTER_MODE_LINEAR) {
        filter |= (1 << 2);
    }

    if (mode == PAL_SAMPLER_MIPMAP_MODE_LINEAR) {
        filter |= (1 << 0);
    }

    if (enableCompare) {
        filter |= (1 << 7);
    }

    return (D3D12_FILTER)filter;
}

static D3D12_TEXTURE_ADDRESS_MODE addressModeToD3D12(PalSamplerAddressMode mode)
{
    switch (mode) {
    case PAL_SAMPLER_ADDRESS_MODE_REPEAT: {
        return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    }

    case PAL_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT: {
        return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
    }

    case PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE: {
        return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    }

    case PAL_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER: {
        return D3D12_TEXTURE_ADDRESS_MODE_BORDER;
    }
    }

    return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
}

static void borderColorToD3D12(
    PalBorderColor color,
    float outColor[4])
{
    switch (color) {
    case PAL_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK:
    case PAL_BORDER_COLOR_INT_TRANSPARENT_BLACK: {
        outColor[0] = 0.0f;
        outColor[1] = 0.0f;
        outColor[2] = 0.0f;
        outColor[3] = 0.0f;
        return;
    }

    case PAL_BORDER_COLOR_FLOAT_OPAQUE_BLACK:
    case PAL_BORDER_COLOR_INT_OPAQUE_BLACK: {
        outColor[0] = 0.0f;
        outColor[1] = 0.0f;
        outColor[2] = 0.0f;
        outColor[3] = 1.0f;
        return;
    }

    case PAL_BORDER_COLOR_FLOAT_OPAQUE_WHITE:
    case PAL_BORDER_COLOR_INT_OPAQUE_WHITE: {
        outColor[0] = 1.0f;
        outColor[1] = 1.0f;
        outColor[2] = 1.0f;
        outColor[3] = 1.0f;
        return;
    }
    }

    outColor[0] = 0.0f;
    outColor[1] = 0.0f;
    outColor[2] = 0.0f;
    outColor[3] = 0.0f;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createSamplerD3D12(
    PalDevice* device,
    const PalSamplerCreateInfo* info,
    PalSampler** sampler)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    if (info->enableAnisotropy && !(deviceDx->features & PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (info->enableAnisotropy && info->maxAnisotropy > (float)deviceDx->limits.maxAnisotropy) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    SamplerD3D12* samplerDx = nullptr;
    samplerDx = palAllocate(g_D3D12.allocator, sizeof(SamplerD3D12), 0);
    if (!samplerDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(samplerDx, 0, sizeof(SamplerD3D12));
    samplerDx->desc.MaxLOD = info->maxLod;
    samplerDx->desc.MinLOD = info->minLod;
    samplerDx->desc.MipLODBias = info->mipLodBias;

    samplerDx->desc.MaxAnisotropy = 1;
    if (info->enableAnisotropy) {
        samplerDx->desc.MaxAnisotropy = (UINT)info->maxAnisotropy;
    }

    samplerDx->desc.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    if (info->enableCompare) {
        samplerDx->desc.ComparisonFunc = compareOpToD3D12(info->compareOp);
    }

    borderColorToD3D12(info->borderColor, samplerDx->desc.BorderColor);
    samplerDx->desc.AddressU = addressModeToD3D12(info->addressModeU);
    samplerDx->desc.AddressV = addressModeToD3D12(info->addressModeV);
    samplerDx->desc.AddressW = addressModeToD3D12(info->addressModeW);

    samplerDx->desc.Filter = filterToD3D12(
        info->minFilterMode,
        info->magFilterMode,
        info->mipmapMode,
        info->enableAnisotropy,
        info->enableCompare);

    *sampler = (PalSampler*)samplerDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySamplerD3D12(PalSampler* sampler)
{
    palFree(g_D3D12.allocator, sampler);
}

void PAL_CALL querySamplerAnisotropyCapabilitiesD3D12(
    PalDevice* device,
    PalSamplerAnisotropyCapabilities* caps)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    caps->maxAnisotropy = deviceDx->limits.maxAnisotropy;
}

#endif // PAL_HAS_D3D12_BACKEND
