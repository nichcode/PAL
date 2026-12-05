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
#include "pal2/graphics/surface.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL createSurfaceD3D12(
    PalDevice* device,
    void* window,
    void* windowInstance,
    PalWindowInstanceType instanceType,
    PalSurface** surface)
{
    (void)device;
    (void)windowInstance;

    if (instanceType != PAL_WINDOW_INSTANCE_TYPE_WIN32 || !IsWindow((HWND)window)) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    SurfaceD3D12* surfaceDx = nullptr;
    surfaceDx = palAllocate(g_D3D12.allocator, sizeof(SurfaceD3D12), 0);
    if (!surfaceDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(surfaceDx, 0, sizeof(SurfaceD3D12));
    surfaceDx->handle = window;
    *surface = (PalSurface*)surfaceDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySurfaceD3D12(PalSurface* surface)
{
    SurfaceD3D12* surfaceDx = (SurfaceD3D12*)surface;
    palFree(g_D3D12.allocator, surfaceDx);
}

void PAL_CALL getSurfaceCapabilitiesD3D12(
    PalDevice* device,
    PalSurface* surface,
    PalSurfaceCapabilities* caps)
{
    SurfaceD3D12* surfaceDx = (SurfaceD3D12*)surface;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    PalBool supportHDR10 = PAL_FALSE;
    IDXGISwapChain1* swapchain1 = nullptr;
    IDXGISwapChain3* swapchain3 = nullptr;

    memset(caps, 0, sizeof(PalSurfaceCapabilities));

    DXGI_SWAP_CHAIN_DESC1 desc = {0};
    desc.Width = 8;
    desc.Height = 8;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    HRESULT result = g_D3D12.factory->lpVtbl->CreateSwapChainForHwnd(
        g_D3D12.factory,
        (IUnknown*)deviceDx->queue,
        surfaceDx->handle,
        &desc,
        nullptr,
        nullptr,
        &swapchain1);

    if (SUCCEEDED(result) && swapchain1) {
        if (SUCCEEDED(swapchain1->lpVtbl->QueryInterface(swapchain1, &g_IID_Swapchain, (void**)&swapchain3)) &&
            swapchain3) {
            UINT flags = 0;
            swapchain3->lpVtbl->CheckColorSpaceSupport(swapchain3, DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020, &flags);
            if (flags & DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT) {
                supportHDR10 = PAL_TRUE;
            }
            swapchain3->lpVtbl->Release(swapchain3);
        }
        swapchain1->lpVtbl->Release(swapchain1);
    }

    BOOL allowTearing = FALSE;
    g_D3D12.factory->lpVtbl->CheckFeatureSupport(
        g_D3D12.factory,
        DXGI_FEATURE_PRESENT_ALLOW_TEARING,
        &allowTearing,
        sizeof(allowTearing));

    caps->minImageCount = 2;
    caps->supportedPresentModes = (1u << PAL_PRESENT_MODE_FIFO);
    if (allowTearing) {
        caps->minImageCount = 3;
        caps->supportedPresentModes |= (1u << PAL_PRESENT_MODE_IMMEDIATE);
        caps->supportedPresentModes |= (1u << PAL_PRESENT_MODE_MAILBOX);
    }

    caps->supportedCompositeAlphas = (1u << PAL_COMPOSITE_ALPHA_OPAQUE);

    caps->maxImageCount = 8;
    caps->minImageWidth = 1;
    caps->minImageHeight = 1;
    caps->maxImageWidth = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    caps->maxImageHeight = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    caps->maxImageArrayLayers = 1;

    D3D12_FEATURE_DATA_FORMAT_SUPPORT formatSupport = {0};
    DXGI_FORMAT baseFormats[PAL_SURFACE_FORMAT_COUNT];
    baseFormats[0] = DXGI_FORMAT_B8G8R8A8_UNORM;
    baseFormats[1] = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    baseFormats[2] = DXGI_FORMAT_R8G8B8A8_UNORM;
    baseFormats[3] = DXGI_FORMAT_R16G16B16A16_FLOAT;

    for (int i = 0; i < PAL_SURFACE_FORMAT_COUNT; i++) {
        formatSupport.Format = baseFormats[i];
        deviceDx->handle->lpVtbl->CheckFeatureSupport(
            deviceDx->handle,
            D3D12_FEATURE_FORMAT_SUPPORT,
            &formatSupport,
            sizeof(formatSupport));

        if (formatSupport.Support1 != 0 || formatSupport.Support2 != 0) {
            if (baseFormats[i] == DXGI_FORMAT_B8G8R8A8_UNORM) {
                caps->supportedFormats |= (1u << PAL_SURFACE_FORMAT_BGRA8_UNORM_SRGB_NONLINEAR);
            }

            if (baseFormats[i] == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB) {
                caps->supportedFormats |= (1u << PAL_SURFACE_FORMAT_BGRA8_SRGB_NONLINEAR);
            }

            if (baseFormats[i] == DXGI_FORMAT_R8G8B8A8_UNORM) {
                caps->supportedFormats |= (1u << PAL_SURFACE_FORMAT_RGBA8_UNORM_SRGB_NONLINEAR);
            }

            if (baseFormats[i] == DXGI_FORMAT_R16G16B16A16_FLOAT) {
                if (supportHDR10) {
                    caps->supportedFormats |= (1u << PAL_SURFACE_FORMAT_RGBA16_FLOAT_HDR10);
                }
            }
        }
    }
}

#endif // PAL_HAS_D3D12_BACKEND
