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

#include "pal2/graphics/surface.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

PalResult PAL_CALL createSurfaceVk(
    PalDevice* device,
    void* window,
    void* windowInstance,
    PalWindowInstanceType instanceType,
    PalSurface** surface)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    VkResult result = VK_SUCCESS;
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkSurfaceKHR tmp = nullptr;

    SurfaceVk* surfaceVk = palAllocate(g_Vk.allocator, sizeof(SurfaceVk), 0);
    if (!surfaceVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

#ifdef _WIN32
    if (instanceType != PAL_WINDOW_INSTANCE_TYPE_WIN32) {
        palResult = palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    if (!g_Vk.createWin32Surface) {
        palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    VkWin32SurfaceCreateInfoKHR cInfo = {0};
    cInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    cInfo.hinstance = windowInstance;
    cInfo.hwnd = window;
    result = g_Vk.createWin32Surface(g_Vk.instance, &cInfo, &g_Vk.allocatorVk, &tmp);

#else
    if (instanceType == PAL_WINDOW_INSTANCE_TYPE_WAYLAND) {
        if (!g_Vk.createWaylandSurface) {
            palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
            goto cleanup;
        }

        VkWaylandSurfaceCreateInfoKHR cInfo = {0};
        cInfo.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR;
        cInfo.display = windowInstance;
        cInfo.surface = window;
        result = g_Vk.createWaylandSurface(g_Vk.instance, &cInfo, &g_Vk.allocatorVk, &tmp);

    } else if (instanceType == PAL_WINDOW_INSTANCE_TYPE_X11) {
        if (!g_Vk.createXlibSurface) {
            palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
            goto cleanup;
        }

        VkXlibSurfaceCreateInfoKHR cInfo = {0};
        cInfo.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
        cInfo.dpy = windowInstance;
        cInfo.window = (Window)(uintptr_t)window;
        result = g_Vk.createXlibSurface(g_Vk.instance, &cInfo, &g_Vk.allocatorVk, &tmp);

    } else if (instanceType == PAL_WINDOW_INSTANCE_TYPE_XCB) {
        if (!g_Vk.createXcbSurface) {
            palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
            goto cleanup;
        }

        VkXcbSurfaceCreateInfoKHR cInfo = {0};
        cInfo.sType = VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR;
        cInfo.connection = windowInstance;
        cInfo.window = (xcb_window_t)(uintptr_t)window;
        result = g_Vk.createXcbSurface(g_Vk.instance, &cInfo, &g_Vk.allocatorVk, &tmp);

    } else {
        palResult = palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }
#endif // _WIN32

    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    surfaceVk->device = deviceVk;
    surfaceVk->handle = tmp;
    *surface = (PalSurface*)surfaceVk;
    return PAL_RESULT_SUCCESS;

cleanup:
    palFree(g_Vk.allocator, surfaceVk);
    return palResult;
}

void PAL_CALL destroySurfaceVk(PalSurface* surface)
{
    SurfaceVk* surfaceVk = (SurfaceVk*)surface;
    g_Vk.destroySurface(g_Vk.instance, surfaceVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, surfaceVk);
}

void PAL_CALL getSurfaceCapabilitiesVk(
    PalDevice* device,
    PalSurface* surface,
    PalSurfaceCapabilities* caps)
{
    uint32_t formatCount = 0;
    uint32_t modeCount = 0;
    SurfaceVk* surfaceVk = (SurfaceVk*)surface;
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPhysicalDevice phyDevice = deviceVk->phyDevice;

    memset(caps, 0, sizeof(PalSurfaceCapabilities));
    g_Vk.getSurfacePresentModes(phyDevice, surfaceVk->handle, &modeCount, nullptr);
    g_Vk.getSurfaceFormats(phyDevice, surfaceVk->handle, &formatCount, nullptr);

    VkPresentModeKHR* modes = nullptr;
    if (modeCount > 0) {
        modes = palAllocate(g_Vk.allocator, sizeof(VkPresentModeKHR) * (size_t)modeCount, 0);
        if (!modes) {
            return;
        }
    }

    VkSurfaceFormatKHR* formats = nullptr;
    if (formatCount > 0) {
        formats = palAllocate(g_Vk.allocator, sizeof(VkSurfaceFormatKHR) * (size_t)formatCount, 0);
        if (!formats) {
            if (modes) {
                palFree(g_Vk.allocator, modes);
            }
            return;
        }
    }

    if ((modeCount > 0 && !modes) || (formatCount > 0 && !formats)) {
        if (modes) {
            palFree(g_Vk.allocator, modes);
        }
        if (formats) {
            palFree(g_Vk.allocator, formats);
        }
        return;
    }

    if (modeCount > 0) {
        g_Vk.getSurfacePresentModes(phyDevice, surfaceVk->handle, &modeCount, modes);
    }

    if (formatCount > 0) {
        g_Vk.getSurfaceFormats(phyDevice, surfaceVk->handle, &formatCount, formats);
    }

    VkSurfaceCapabilitiesKHR surfaceCaps = {0};
    g_Vk.getSurfaceCapabilities(phyDevice, surfaceVk->handle, &surfaceCaps);
    caps->minImageWidth = surfaceCaps.minImageExtent.width;
    caps->minImageHeight = surfaceCaps.minImageExtent.height;
    caps->maxImageWidth = surfaceCaps.maxImageExtent.width;
    caps->maxImageHeight = surfaceCaps.maxImageExtent.height;

    caps->maxImageCount = surfaceCaps.maxImageCount;
    caps->minImageCount = surfaceCaps.minImageCount;
    caps->maxImageArrayLayers = surfaceCaps.maxImageArrayLayers;

    if (caps->maxImageCount == 0) {
        caps->maxImageCount = 8; // safe
    }

    VkCompositeAlphaFlagsKHR alpha = surfaceCaps.supportedCompositeAlpha;
    if (alpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) {
        caps->supportedCompositeAlphas |= (1u << PAL_COMPOSITE_ALPHA_OPAQUE);
    }

    if (alpha & VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR) {
        caps->supportedCompositeAlphas |= (1u << PAL_COMPOSITE_ALPHA_POST_MULTIPLIED);
    }

    if (alpha & VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR) {
        caps->supportedCompositeAlphas |= (1u << PAL_COMPOSITE_ALPHA_PRE_MULTIPLIED);
    }

    if (caps->supportedCompositeAlphas == 0 && (alpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR)) {
        caps->supportedCompositeAlphas |= (1u << PAL_COMPOSITE_ALPHA_OPAQUE);
    }

    caps->supportedPresentModes |= (1u << PAL_PRESENT_MODE_FIFO);
    for (uint32_t i = 0; i < modeCount; i++) {
        if (modes[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) {
            caps->supportedPresentModes |= (1u << PAL_PRESENT_MODE_IMMEDIATE);
        }

        if (modes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            caps->supportedPresentModes |= (1u << PAL_PRESENT_MODE_MAILBOX);
        }
    }

    for (uint32_t i = 0; i < formatCount; i++) {
        VkSurfaceFormatKHR* fmt = &formats[i];
        if (fmt->format == VK_FORMAT_B8G8R8A8_UNORM) {
            if (fmt->colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                caps->supportedFormats |= (1u << PAL_SURFACE_FORMAT_BGRA8_UNORM_SRGB_NONLINEAR);
            }

        } else if (fmt->format == VK_FORMAT_B8G8R8A8_SRGB) {
            if (fmt->colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                caps->supportedFormats |= (1u << PAL_SURFACE_FORMAT_BGRA8_SRGB_NONLINEAR);
            }

        } else if (fmt->format == VK_FORMAT_R8G8B8A8_UNORM) {
            if (fmt->colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                caps->supportedFormats |= (1u << PAL_SURFACE_FORMAT_RGBA8_UNORM_SRGB_NONLINEAR);
            }

        } else if (fmt->format == VK_FORMAT_R16G16B16A16_SFLOAT) {
            if (fmt->colorSpace == VK_COLOR_SPACE_HDR10_ST2084_EXT) {
                caps->supportedFormats |= (1u << PAL_SURFACE_FORMAT_RGBA16_FLOAT_HDR10);
            }
        }
    }

    if (formats) {
        palFree(g_Vk.allocator, formats);
    }

    if (modes) {
        palFree(g_Vk.allocator, modes);
    }
}

#endif // PAL_HAS_VULKAN_BACKEND