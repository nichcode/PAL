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
    PalSwapchain** outSwapchain)
{
    (void)device;
    (void)queue;
    (void)surface;
    (void)info;
    (void)outSwapchain;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

void PAL_CALL destroySwapchainD3D12(PalSwapchain* swapchain)
{
    (void)swapchain;
}

PalImage* PAL_CALL getSwapchainImageD3D12(
    PalSwapchain* swapchain,
    uint32_t index)
{
    (void)swapchain;
    (void)index;
    return nullptr;
}

PalResult PAL_CALL getNextSwapchainImageD3D12(
    PalSwapchain* swapchain,
    const PalSwapchainNextImageInfo* info,
    uint32_t* outIndex)
{
    (void)swapchain;
    (void)info;
    (void)outIndex;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

PalResult PAL_CALL presentSwapchainD3D12(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore)
{
    (void)swapchain;
    (void)imageIndex;
    (void)waitSemaphore;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

PalResult PAL_CALL resizeSwapchainD3D12(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight)
{
    (void)swapchain;
    (void)newWidth;
    (void)newHeight;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

#endif // PAL_HAS_D3D12_BACKEND