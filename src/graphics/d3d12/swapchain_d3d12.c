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
#include "pal2/graphics/swapchain.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL createSwapchainD3D12(
    PalDevice* device,
    PalQueue* queue,
    PalSurface* surface,
    const PalSwapchainCreateInfo* info,
    PalSwapchain** swapchain)
{
    HRESULT result = S_OK;
    SurfaceD3D12* surfaceDx = (SurfaceD3D12*)surface;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    QueueD3D12* queueDx = (QueueD3D12*)queue;
    SwapchainD3D12* swapchainDx = nullptr;
    PalBool isHDRColorspace = PAL_FALSE;

    if (queueDx->type != PAL_QUEUE_TYPE_GRAPHICS) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (info->compositeAlpha != PAL_COMPOSITE_ALPHA_OPAQUE) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    BOOL allowTearing = FALSE;
    g_D3D12.factory->lpVtbl->CheckFeatureSupport(
        g_D3D12.factory,
        DXGI_FEATURE_PRESENT_ALLOW_TEARING,
        &allowTearing,
        sizeof(allowTearing));

    if (info->presentMode != PAL_PRESENT_MODE_FIFO) {
        if (!allowTearing) {
            return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
        }

        if (info->imageCount < 3) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
        }
    }

    swapchainDx = palAllocate(g_D3D12.allocator, sizeof(SwapchainD3D12), 0);
    if (!swapchainDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(swapchainDx, 0, sizeof(SwapchainD3D12));

    IDXGISwapChain1* swapchain1 = nullptr;
    DXGI_SWAP_CHAIN_DESC1 desc = {0};
    desc.Width = info->width;
    desc.Height = info->height;
    desc.SampleDesc.Count = 1;
    desc.BufferCount = info->imageCount;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.Stereo = FALSE;
    desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    desc.Scaling = DXGI_SCALING_NONE;

    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    if (info->presentMode == PAL_PRESENT_MODE_FIFO) {
        swapchainDx->presentFlags = 0;
        swapchainDx->syncInterval = 1;

    } else if (info->presentMode == PAL_PRESENT_MODE_IMMEDIATE) {
        desc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
        swapchainDx->presentFlags = DXGI_PRESENT_ALLOW_TEARING;
        swapchainDx->syncInterval = 0;

    } else {
        desc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
        swapchainDx->presentFlags = DXGI_PRESENT_ALLOW_TEARING;
        swapchainDx->syncInterval = 0;
    }

    PalFormat imageFormat = PAL_FORMAT_B8G8R8A8_UNORM;
    if (info->format == PAL_SURFACE_FORMAT_BGRA8_UNORM_SRGB_NONLINEAR) {
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        imageFormat = PAL_FORMAT_B8G8R8A8_UNORM;

    } else if (info->format == PAL_SURFACE_FORMAT_BGRA8_SRGB_NONLINEAR) {
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        imageFormat = PAL_FORMAT_B8G8R8A8_SRGB;

    } else if (info->format == PAL_SURFACE_FORMAT_RGBA8_UNORM_SRGB_NONLINEAR) {
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        imageFormat = PAL_FORMAT_R8G8B8A8_SRGB;

    } else if (info->format == PAL_SURFACE_FORMAT_RGBA16_FLOAT_HDR10) {
        desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        imageFormat = PAL_FORMAT_R16G16B16A16_SFLOAT;
        isHDRColorspace = PAL_TRUE;
    }

    swapchainDx->format = desc.Format;
    swapchainDx->flags = desc.Flags;
    result = g_D3D12.factory->lpVtbl->CreateSwapChainForHwnd(
        g_D3D12.factory,
        (IUnknown*)queueDx->handle,
        surfaceDx->handle,
        &desc,
        nullptr,
        nullptr,
        &swapchain1);

    if (FAILED(result)) {
        palFree(g_D3D12.allocator, swapchainDx);
        return makeResultD3D12(result);
    }
    pollMessagesD3D12(deviceDx);

    g_D3D12.factory->lpVtbl->MakeWindowAssociation(g_D3D12.factory, surfaceDx->handle, DXGI_MWA_NO_ALT_ENTER);

    result = swapchain1->lpVtbl->QueryInterface(swapchain1, &g_IID_Swapchain, (void**)&swapchainDx->handle);
    swapchain1->lpVtbl->Release(swapchain1);
    if (FAILED(result)) {
        palFree(g_D3D12.allocator, swapchainDx);
        return makeResultD3D12(result);
    }

    if (isHDRColorspace) {
        swapchainDx->handle->lpVtbl->SetColorSpace1(swapchainDx->handle, DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020);
    } else {
        swapchainDx->handle->lpVtbl->SetColorSpace1(swapchainDx->handle, DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709);
    }

    swapchainDx->images = palAllocate(g_D3D12.allocator, sizeof(ImageD3D12) * info->imageCount, 0);
    if (!swapchainDx->images) {
        swapchainDx->handle->lpVtbl->Release(swapchainDx->handle);
        palFree(g_D3D12.allocator, swapchainDx);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(swapchainDx->images, 0, sizeof(ImageD3D12) * info->imageCount);

    for (uint32_t i = 0; i < info->imageCount; i++) {
        ID3D12Resource* tmp = nullptr;
        result = swapchainDx->handle->lpVtbl->GetBuffer(swapchainDx->handle, i, &g_IID_Resource, (void**)&tmp);
        if (FAILED(result)) {
            for (uint32_t j = 0; j < i; j++) {
                swapchainDx->images[j].handle->lpVtbl->Release(swapchainDx->images[j].handle);
            }
            palFree(g_D3D12.allocator, swapchainDx->images);
            swapchainDx->handle->lpVtbl->Release(swapchainDx->handle);
            palFree(g_D3D12.allocator, swapchainDx);
            return makeResultD3D12(result);
        }

        ImageD3D12* image = &swapchainDx->images[i];
        image->device = deviceDx;
        image->handle = tmp;
        tmp->lpVtbl->GetDesc(tmp, &image->desc);

        image->info.belongsToSwapchain = PAL_TRUE;
        image->info.depth = 1;
        image->info.arrayLayerCount = 1;
        image->info.format = imageFormat;
        image->info.usages = PAL_IMAGE_USAGE_COLOR_ATTACHEMENT;
        image->info.height = info->height;
        image->info.width = info->width;
        image->info.mipLevelCount = 1;
        image->info.sampleCount = PAL_SAMPLE_COUNT_1;
        image->info.type = PAL_IMAGE_TYPE_2D;
    }

    RECT windowRect;
    GetClientRect((HWND)surfaceDx->handle, &windowRect);
    swapchainDx->windowWidth = (uint32_t)(windowRect.right - windowRect.left);
    swapchainDx->windowHeight = (uint32_t)(windowRect.bottom - windowRect.top);

    swapchainDx->surface = surfaceDx;
    swapchainDx->device = deviceDx;
    swapchainDx->queue = queueDx->handle;
    swapchainDx->imageCount = info->imageCount;
    *swapchain = (PalSwapchain*)swapchainDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySwapchainD3D12(PalSwapchain* swapchain)
{
    SwapchainD3D12* swapchainDx = (SwapchainD3D12*)swapchain;
    for (uint32_t i = 0; i < swapchainDx->imageCount; i++) {
        if (swapchainDx->images[i].handle) {
            swapchainDx->images[i].handle->lpVtbl->Release(swapchainDx->images[i].handle);
        }
    }
    swapchainDx->handle->lpVtbl->Release(swapchainDx->handle);
    palFree(g_D3D12.allocator, swapchainDx->images);
    palFree(g_D3D12.allocator, swapchainDx);
}

PalImage* PAL_CALL getSwapchainImageD3D12(
    PalSwapchain* swapchain,
    uint32_t index)
{
    SwapchainD3D12* swapchainDx = (SwapchainD3D12*)swapchain;
    if (index >= swapchainDx->imageCount) {
        return nullptr;
    }
    return (PalImage*)&swapchainDx->images[index];
}

PalResult PAL_CALL getNextSwapchainImageD3D12(
    PalSwapchain* swapchain,
    const PalSwapchainNextImageInfo* info,
    uint32_t* index)
{
    HRESULT result = S_OK;
    SwapchainD3D12* swapchainDx = (SwapchainD3D12*)swapchain;
    ID3D12CommandQueue* queue = swapchainDx->queue;

    *index = swapchainDx->handle->lpVtbl->GetCurrentBackBufferIndex(swapchainDx->handle);
    if (info->fence) {
        FenceD3D12* fence = (FenceD3D12*)info->fence;
        fence->value++;
        result = queue->lpVtbl->Signal(queue, fence->handle, fence->value);
        if (FAILED(result)) {
            *index = 0;
            pollMessagesD3D12(swapchainDx->device);
            return makeResultD3D12(result);
        }
    }

    if (info->signalSemaphore) {
        SemaphoreD3D12* semaphore = (SemaphoreD3D12*)info->signalSemaphore;
        semaphore->value++;
        result = queue->lpVtbl->Signal(queue, semaphore->handle, semaphore->value);
        if (FAILED(result)) {
            *index = 0;
            pollMessagesD3D12(swapchainDx->device);
            return makeResultD3D12(result);
        }
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL presentSwapchainD3D12(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore)
{
    (void)imageIndex;

    HRESULT result = S_OK;
    SwapchainD3D12* swapchainDx = (SwapchainD3D12*)swapchain;
    ID3D12CommandQueue* queue = swapchainDx->queue;

    if (waitSemaphore) {
        SemaphoreD3D12* semaphore = (SemaphoreD3D12*)waitSemaphore;
        result = queue->lpVtbl->Wait(queue, semaphore->handle, semaphore->value);
        if (FAILED(result)) {
            pollMessagesD3D12(swapchainDx->device);
            return makeResultD3D12(result);
        }
    }

    pollMessagesD3D12(swapchainDx->device);

    RECT windowRect;
    if (!GetClientRect((HWND)swapchainDx->surface->handle, &windowRect)) {
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_WIN32, GetLastError());
    }

    uint32_t w = (uint32_t)(windowRect.right - windowRect.left);
    uint32_t h = (uint32_t)(windowRect.bottom - windowRect.top);
    if (w != swapchainDx->windowWidth || h != swapchainDx->windowHeight) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_DATE, PAL_RESULT_SOURCE_D3D12, 0);
    }

    result = swapchainDx->handle->lpVtbl->Present(
        swapchainDx->handle,
        swapchainDx->syncInterval,
        swapchainDx->presentFlags);

    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL resizeSwapchainD3D12(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight)
{
    HRESULT result = S_OK;
    SwapchainD3D12* swapchainDx = (SwapchainD3D12*)swapchain;

    for (uint32_t i = 0; i < swapchainDx->imageCount; i++) {
        if (swapchainDx->images[i].handle) {
            swapchainDx->images[i].handle->lpVtbl->Release(swapchainDx->images[i].handle);
            swapchainDx->images[i].handle = nullptr;
        }
    }

    result = swapchainDx->handle->lpVtbl->ResizeBuffers(
        swapchainDx->handle,
        swapchainDx->imageCount,
        newWidth,
        newHeight,
        swapchainDx->format,
        swapchainDx->flags);

    if (FAILED(result)) {
        return makeResultD3D12(result);
    }
    pollMessagesD3D12(swapchainDx->device);

    for (uint32_t i = 0; i < swapchainDx->imageCount; i++) {
        ID3D12Resource* tmp = nullptr;
        result = swapchainDx->handle->lpVtbl->GetBuffer(swapchainDx->handle, i, &g_IID_Resource, (void**)&tmp);
        if (FAILED(result)) {
            return makeResultD3D12(result);
        }

        ImageD3D12* image = &swapchainDx->images[i];
        image->handle = tmp;
        tmp->lpVtbl->GetDesc(tmp, &image->desc);
        image->info.height = newHeight;
        image->info.width = newWidth;
    }

    RECT windowRect;
    SurfaceD3D12* surface = swapchainDx->surface;
    if (!GetClientRect((HWND)surface->handle, &windowRect)) {
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_WIN32, GetLastError());
    }

    swapchainDx->windowWidth = (uint32_t)(windowRect.right - windowRect.left);
    swapchainDx->windowHeight = (uint32_t)(windowRect.bottom - windowRect.top);
    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_D3D12_BACKEND
