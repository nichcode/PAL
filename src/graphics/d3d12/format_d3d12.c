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

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalImageUsages getFormatUsages(
    ID3D12Device* device,
    const D3D12_FEATURE_DATA_FORMAT_SUPPORT* support)
{
    PalImageUsages usages = 0;
    if (support->Support1 & D3D12_FORMAT_SUPPORT1_RENDER_TARGET) {
        usages |= PAL_IMAGE_USAGE_COLOR_ATTACHEMENT;
    }

    if (support->Support1 & D3D12_FORMAT_SUPPORT1_DEPTH_STENCIL) {
        usages |= PAL_IMAGE_USAGE_DEPTH_ATTACHEMENT;
    }

    if (support->Support1 & D3D12_FORMAT_SUPPORT1_SHADER_SAMPLE) {
        usages |= PAL_IMAGE_USAGE_SAMPLED;
    }

    usages |= PAL_IMAGE_USAGE_TRANSFER_DST;
    usages |= PAL_IMAGE_USAGE_TRANSFER_SRC;

    if ((support->Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_STORE) ||
        (support->Support2 & D3D12_FORMAT_SUPPORT2_UAV_TYPED_LOAD)) {
        usages |= PAL_IMAGE_USAGE_STORAGE;
    }

    if (support->Format == DXGI_FORMAT_R8_UINT) {
        D3D12_FEATURE_DATA_D3D12_OPTIONS6 options6 = {0};
        if (SUCCEEDED(device->lpVtbl->CheckFeatureSupport(
                device,
                D3D12_FEATURE_D3D12_OPTIONS6,
                &options6,
                sizeof(options6))) &&
            options6.VariableShadingRateTier >= D3D12_VARIABLE_SHADING_RATE_TIER_2) {
            usages |= PAL_IMAGE_USAGE_FRAGMENT_SHADING_RATE;
        }
    }

    return usages;
}

static PalSampleCount getMaxFormatSampleCount(
    ID3D12Device* device,
    DXGI_FORMAT fmt)
{
    static const UINT sampleCounts[] = {64, 32, 16, 8, 4, 2};
    D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS samples = {0};
    samples.Format = fmt;

    uint32_t maxSamples = 1;
    for (int i = 0; i < 6; i++) {
        samples.SampleCount = sampleCounts[i];
        HRESULT result = device->lpVtbl->CheckFeatureSupport(
            device,
            D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS,
            &samples,
            sizeof(samples));

        if (SUCCEEDED(result) && samples.NumQualityLevels > 0) {
            maxSamples = samples.SampleCount;
            break;
        }
    }

    switch (maxSamples) {
    case 64:
        return PAL_SAMPLE_COUNT_64;
    case 32:
        return PAL_SAMPLE_COUNT_32;
    case 16:
        return PAL_SAMPLE_COUNT_16;
    case 8:
        return PAL_SAMPLE_COUNT_8;
    case 4:
        return PAL_SAMPLE_COUNT_4;
    case 2:
        return PAL_SAMPLE_COUNT_2;
    default:
        return PAL_SAMPLE_COUNT_1;
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

void PAL_CALL enumerateFormatsD3D12(
    PalAdapter* adapter,
    uint32_t* count,
    PalFormatInfo* formats)
{
    if (!adapter || !count) {
        return;
    }

    uint32_t fmtCount = 0;
    AdapterD3D12* adapterDx = (AdapterD3D12*)adapter;
    ID3D12Device* device = adapterDx->tmpDevice;
    D3D12_FEATURE_DATA_FORMAT_SUPPORT support = {0};

    for (uint32_t i = 0; i < PAL_FORMAT_COUNT; i++) {
        DXGI_FORMAT fmt = formatToD3D12((PalFormat)i);
        if (fmt == DXGI_FORMAT_UNKNOWN) {
            continue;
        }

        support.Format = fmt;
        HRESULT result = device->lpVtbl->CheckFeatureSupport(
            device,
            D3D12_FEATURE_FORMAT_SUPPORT,
            &support,
            sizeof(support));

        if (FAILED(result) || (support.Support1 == 0 && support.Support2 == 0)) {
            continue;
        }

        if (formats) {
            if (fmtCount >= *count) {
                break;
            }
            PalFormatInfo* fmtInfo = &formats[fmtCount++];
            fmtInfo->format = (PalFormat)i;
            fmtInfo->usages = getFormatUsages(device, &support);
            fmtInfo->sampleCount = getMaxFormatSampleCount(device, fmt);

        } else {
            fmtCount++;
        }
    }

    *count = fmtCount;
}

PalBool PAL_CALL isFormatSupportedD3D12(
    PalAdapter* adapter,
    PalFormat format)
{
    AdapterD3D12* adapterDx = (AdapterD3D12*)adapter;
    ID3D12Device* device = adapterDx->tmpDevice;
    D3D12_FEATURE_DATA_FORMAT_SUPPORT support = {0};

    DXGI_FORMAT fmt = formatToD3D12(format);
    if (fmt == DXGI_FORMAT_UNKNOWN) {
        return PAL_FALSE;
    }

    support.Format = fmt;
    HRESULT result = device->lpVtbl->CheckFeatureSupport(
        device,
        D3D12_FEATURE_FORMAT_SUPPORT,
        &support,
        sizeof(support));

    if (FAILED(result) || (support.Support1 == 0 && support.Support2 == 0)) {
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

PalImageUsages PAL_CALL queryFormatImageUsagesD3D12(
    PalAdapter* adapter,
    PalFormat format)
{
    HRESULT result = S_OK;
    AdapterD3D12* adapterDx = (AdapterD3D12*)adapter;
    ID3D12Device* device = adapterDx->tmpDevice;
    D3D12_FEATURE_DATA_FORMAT_SUPPORT support = {0};

    DXGI_FORMAT fmt = formatToD3D12(format);
    if (fmt == DXGI_FORMAT_UNKNOWN) {
        return 0;
    }

    support.Format = fmt;
    result = device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_FORMAT_SUPPORT, &support, sizeof(support));
    if (FAILED(result)) {
        return 0;
    }

    if (support.Support1 == 0 && support.Support2 == 0) {
        return 0;
    }

    return getFormatUsages(device, &support);
}

PalSampleCount PAL_CALL queryFormatSampleCountD3D12(
    PalAdapter* adapter,
    PalFormat format)
{
    if (!adapter) {
        return PAL_SAMPLE_COUNT_1;
    }

    AdapterD3D12* adapterDx = (AdapterD3D12*)adapter;
    ID3D12Device* device = adapterDx->tmpDevice;
    D3D12_FEATURE_DATA_FORMAT_SUPPORT support = {0};

    DXGI_FORMAT fmt = formatToD3D12(format);
    if (fmt == DXGI_FORMAT_UNKNOWN) {
        return PAL_SAMPLE_COUNT_1;
    }

    support.Format = fmt;
    HRESULT result = device->lpVtbl->CheckFeatureSupport(
        device,
        D3D12_FEATURE_FORMAT_SUPPORT,
        &support,
        sizeof(support));

    if (FAILED(result) || (support.Support1 == 0 && support.Support2 == 0)) {
        return PAL_SAMPLE_COUNT_1;
    }

    return getMaxFormatSampleCount(device, fmt);
}

#endif // PAL_HAS_D3D12_BACKEND