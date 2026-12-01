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

#include "pal2/graphics/init.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

#ifdef _WIN32
#define VK_LIB_NAME "vulkan-1.dll"
#elif defined(__linux__)
#define VK_LIB_NAME "libvulkan.so"
#endif // _WIN32

typedef struct AllocHeaderVk {
    size_t size;
    size_t offset;
} AllocHeaderVk;

Vulkan g_Vk = {0};

/* =========================================================================
 * Helper
 * ========================================================================= */

static void loadProcs()
{
    // clang-format off

    g_Vk.enumerateInstanceVersion = (PFN_vkEnumerateInstanceVersion)loadProc(
        g_Vk.libvulkan,
        "vkEnumerateInstanceVersion");

    g_Vk.enumerateInstanceExtensionProperties = (PFN_vkEnumerateInstanceExtensionProperties)loadProc(
        g_Vk.libvulkan,
        "vkEnumerateInstanceExtensionProperties");

    g_Vk.createInstance = (PFN_vkCreateInstance)loadProc(
        g_Vk.libvulkan,
        "vkCreateInstance");

    g_Vk.destroyInstance = (PFN_vkDestroyInstance)loadProc(
        g_Vk.libvulkan,
        "vkDestroyInstance");

    g_Vk.enumeratePhysicalDevices = (PFN_vkEnumeratePhysicalDevices)loadProc(
        g_Vk.libvulkan,
        "vkEnumeratePhysicalDevices");

    g_Vk.getPhysicalDeviceProperties = (PFN_vkGetPhysicalDeviceProperties)loadProc(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceProperties");

    g_Vk.getPhysicalDeviceMemoryProperties = (PFN_vkGetPhysicalDeviceMemoryProperties)loadProc(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceMemoryProperties");

    g_Vk.enumerateInstanceLayerProperties = (PFN_vkEnumerateInstanceLayerProperties)loadProc(
        g_Vk.libvulkan,
        "vkEnumerateInstanceLayerProperties");

    g_Vk.getPhysicalDeviceQueueFamilyProperties = (PFN_vkGetPhysicalDeviceQueueFamilyProperties)loadProc(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceQueueFamilyProperties");

    g_Vk.enumerateDeviceExtensionProperties = (PFN_vkEnumerateDeviceExtensionProperties)loadProc(
        g_Vk.libvulkan,
        "vkEnumerateDeviceExtensionProperties");

    g_Vk.getPhysicalDeviceFeatures = (PFN_vkGetPhysicalDeviceFeatures)loadProc(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceFeatures");

    g_Vk.getPhysicalDeviceFeatures2 = (PFN_vkGetPhysicalDeviceFeatures2)loadProc(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceFeatures2");

    g_Vk.getInstanceProcAddr = (PFN_vkGetInstanceProcAddr)loadProc(
        g_Vk.libvulkan,
        "vkGetInstanceProcAddr");

    g_Vk.createImage = (PFN_vkCreateImage)loadProc(
        g_Vk.libvulkan,
        "vkCreateImage");

    g_Vk.destroyImage = (PFN_vkDestroyImage)loadProc(
        g_Vk.libvulkan,
        "vkDestroyImage");

    g_Vk.createImageView = (PFN_vkCreateImageView)loadProc(
        g_Vk.libvulkan,
        "vkCreateImageView");

    g_Vk.destroyImageView = (PFN_vkDestroyImageView)loadProc(
        g_Vk.libvulkan,
        "vkDestroyImageView");

    g_Vk.createShader = (PFN_vkCreateShaderModule)loadProc(
        g_Vk.libvulkan,
        "vkCreateShaderModule");

    g_Vk.destroyShader = (PFN_vkDestroyShaderModule)loadProc(
        g_Vk.libvulkan,
        "vkDestroyShaderModule");

    g_Vk.createSampler = (PFN_vkCreateSampler)loadProc(
        g_Vk.libvulkan,
        "vkCreateSampler");

    g_Vk.destroySampler = (PFN_vkDestroySampler)loadProc(
        g_Vk.libvulkan,
        "vkDestroySampler");

    g_Vk.getPhysicalDeviceProperties2 = (PFN_vkGetPhysicalDeviceProperties2)loadProc(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceProperties2");

    g_Vk.getPhysicalDeviceFormatProperties = (PFN_vkGetPhysicalDeviceFormatProperties)loadProc(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceFormatProperties");

    g_Vk.getPhysicalDeviceImageFormatProperties = (PFN_vkGetPhysicalDeviceImageFormatProperties)loadProc(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceImageFormatProperties");

    g_Vk.createDevice = (PFN_vkCreateDevice)loadProc(
        g_Vk.libvulkan,
        "vkCreateDevice");

    g_Vk.destroyDevice = (PFN_vkDestroyDevice)loadProc(
        g_Vk.libvulkan,
        "vkDestroyDevice");

    g_Vk.getDeviceQueue = (PFN_vkGetDeviceQueue)loadProc(
        g_Vk.libvulkan,
        "vkGetDeviceQueue");

    g_Vk.queueSubmit = (PFN_vkQueueSubmit)loadProc(
        g_Vk.libvulkan,
        "vkQueueSubmit");

    g_Vk.getDeviceProcAddr = (PFN_vkGetDeviceProcAddr)loadProc(
        g_Vk.libvulkan,
        "vkGetDeviceProcAddr");

    g_Vk.getImageMemoryRequirements = (PFN_vkGetImageMemoryRequirements)loadProc(
        g_Vk.libvulkan,
        "vkGetImageMemoryRequirements");

    g_Vk.allocateMemory = (PFN_vkAllocateMemory)loadProc(
        g_Vk.libvulkan,
        "vkAllocateMemory");

    g_Vk.freeMemory = (PFN_vkFreeMemory)loadProc(
        g_Vk.libvulkan,
        "vkFreeMemory");

    g_Vk.bindImageMemory = (PFN_vkBindImageMemory)loadProc(
        g_Vk.libvulkan,
        "vkBindImageMemory");

    g_Vk.createCommandPool = (PFN_vkCreateCommandPool)loadProc(
        g_Vk.libvulkan,
        "vkCreateCommandPool");

    g_Vk.destroyCommandPool = (PFN_vkDestroyCommandPool)loadProc(
        g_Vk.libvulkan,
        "vkDestroyCommandPool");

    g_Vk.allocateCommandBuffer = (PFN_vkAllocateCommandBuffers)loadProc(
        g_Vk.libvulkan,
        "vkAllocateCommandBuffers");

    g_Vk.freeCommandBuffer = (PFN_vkFreeCommandBuffers)loadProc(
        g_Vk.libvulkan,
        "vkFreeCommandBuffers");

    g_Vk.createFence = (PFN_vkCreateFence)loadProc(
        g_Vk.libvulkan,
        "vkCreateFence");

    g_Vk.destroyFence = (PFN_vkDestroyFence)loadProc(
        g_Vk.libvulkan,
        "vkDestroyFence");

    g_Vk.resetFence = (PFN_vkResetFences)loadProc(
        g_Vk.libvulkan,
        "vkResetFences");

    g_Vk.waitFence = (PFN_vkWaitForFences)loadProc(
        g_Vk.libvulkan,
        "vkWaitForFences");

    g_Vk.isFenceSignaled = (PFN_vkGetFenceStatus)loadProc(
        g_Vk.libvulkan,
        "vkGetFenceStatus");

    g_Vk.createSemaphore = (PFN_vkCreateSemaphore)loadProc(
        g_Vk.libvulkan,
        "vkCreateSemaphore");

    g_Vk.destroySemaphore = (PFN_vkDestroySemaphore)loadProc(
        g_Vk.libvulkan,
        "vkDestroySemaphore");

    g_Vk.cmdBegin = (PFN_vkBeginCommandBuffer)loadProc(
        g_Vk.libvulkan,
        "vkBeginCommandBuffer");

    g_Vk.cmdEnd = (PFN_vkEndCommandBuffer)loadProc(
        g_Vk.libvulkan,
        "vkEndCommandBuffer");

    g_Vk.resetCommandBuffer = (PFN_vkResetCommandBuffer)loadProc(
        g_Vk.libvulkan,
        "vkResetCommandBuffer");

    g_Vk.cmdExecuteCommandBuffer = (PFN_vkCmdExecuteCommands)loadProc(
        g_Vk.libvulkan,
        "vkCmdExecuteCommands");

    g_Vk.cmdCopyBuffer = (PFN_vkCmdCopyBuffer)loadProc(
        g_Vk.libvulkan,
        "vkCmdCopyBuffer");

    g_Vk.cmdCopyBufferToImage = (PFN_vkCmdCopyBufferToImage)loadProc(
        g_Vk.libvulkan,
        "vkCmdCopyBufferToImage");

    g_Vk.cmdCopyImage = (PFN_vkCmdCopyImage)loadProc(
        g_Vk.libvulkan,
        "vkCmdCopyImage");

    g_Vk.cmdCopyImageToBuffer = (PFN_vkCmdCopyImageToBuffer)loadProc(
        g_Vk.libvulkan,
        "vkCmdCopyImageToBuffer");

    g_Vk.cmdBindPipeline = (PFN_vkCmdBindPipeline)loadProc(
        g_Vk.libvulkan,
        "vkCmdBindPipeline");

    g_Vk.cmdSetViewports = (PFN_vkCmdSetViewport)loadProc(
        g_Vk.libvulkan,
        "vkCmdSetViewport");

    g_Vk.cmdSetScissors = (PFN_vkCmdSetScissor)loadProc(
        g_Vk.libvulkan,
        "vkCmdSetScissor");

    g_Vk.cmdBindVertexBuffers = (PFN_vkCmdBindVertexBuffers)loadProc(
        g_Vk.libvulkan,
        "vkCmdBindVertexBuffers");

    g_Vk.cmdBindIndexBuffer = (PFN_vkCmdBindIndexBuffer)loadProc(
        g_Vk.libvulkan,
        "vkCmdBindIndexBuffer");

    g_Vk.cmdDraw = (PFN_vkCmdDraw)loadProc(
        g_Vk.libvulkan,
        "vkCmdDraw");

    g_Vk.cmdDrawIndirect = (PFN_vkCmdDrawIndirect)loadProc(
        g_Vk.libvulkan,
        "vkCmdDrawIndirect");

    g_Vk.cmdDrawIndexed = (PFN_vkCmdDrawIndexed)loadProc(
        g_Vk.libvulkan,
        "vkCmdDrawIndexed");

    g_Vk.cmdDrawIndexedIndirect = (PFN_vkCmdDrawIndexedIndirect)loadProc(
        g_Vk.libvulkan,
        "vkCmdDrawIndexedIndirect");

    g_Vk.cmdDispatch = (PFN_vkCmdDispatch)loadProc(
        g_Vk.libvulkan,
        "vkCmdDispatch");

    g_Vk.cmdDispatchIndirect = (PFN_vkCmdDispatchIndirect)loadProc(
        g_Vk.libvulkan,
        "vkCmdDispatchIndirect");

    g_Vk.cmdBindDescriptorSets = (PFN_vkCmdBindDescriptorSets)loadProc(
        g_Vk.libvulkan,
        "vkCmdBindDescriptorSets");

    g_Vk.cmdPushConstants = (PFN_vkCmdPushConstants)loadProc(
        g_Vk.libvulkan,
        "vkCmdPushConstants");

    g_Vk.createBuffer = (PFN_vkCreateBuffer)loadProc(
        g_Vk.libvulkan,
        "vkCreateBuffer");

    g_Vk.destroyBuffer = (PFN_vkDestroyBuffer)loadProc(
        g_Vk.libvulkan,
        "vkDestroyBuffer");

    g_Vk.mapMemory = (PFN_vkMapMemory)loadProc(
        g_Vk.libvulkan,
        "vkMapMemory");

    g_Vk.unmapMemory = (PFN_vkUnmapMemory)loadProc(
        g_Vk.libvulkan,
        "vkUnmapMemory");

    g_Vk.getBufferDeviceAddress = (PFN_vkGetBufferDeviceAddress)loadProc(
        g_Vk.libvulkan,
        "vkGetBufferDeviceAddress");

    g_Vk.getBufferMemoryRequirements = (PFN_vkGetBufferMemoryRequirements)loadProc(
        g_Vk.libvulkan,
        "vkGetBufferMemoryRequirements");

    g_Vk.bindBufferMemory = (PFN_vkBindBufferMemory)loadProc(
        g_Vk.libvulkan,
        "vkBindBufferMemory");

    g_Vk.createDescriptorSetLayout = (PFN_vkCreateDescriptorSetLayout)loadProc(
        g_Vk.libvulkan,
        "vkCreateDescriptorSetLayout");

    g_Vk.destroyDescriptorSetLayout = (PFN_vkDestroyDescriptorSetLayout)loadProc(
        g_Vk.libvulkan,
        "vkDestroyDescriptorSetLayout");

    g_Vk.createDescriptorPool = (PFN_vkCreateDescriptorPool)loadProc(
        g_Vk.libvulkan,
        "vkCreateDescriptorPool");

    g_Vk.destroyDescriptorPool = (PFN_vkDestroyDescriptorPool)loadProc(
        g_Vk.libvulkan,
        "vkDestroyDescriptorPool");

    g_Vk.resetDescriptorPool = (PFN_vkResetDescriptorPool)loadProc(
        g_Vk.libvulkan,
        "vkResetDescriptorPool");

    g_Vk.allocateDescriptorSet = (PFN_vkAllocateDescriptorSets)loadProc(
        g_Vk.libvulkan,
        "vkAllocateDescriptorSets");

    g_Vk.updateDescriptorSet = (PFN_vkUpdateDescriptorSets)loadProc(
        g_Vk.libvulkan,
        "vkUpdateDescriptorSets");

    g_Vk.createPipelineLayout = (PFN_vkCreatePipelineLayout)loadProc(
        g_Vk.libvulkan,
        "vkCreatePipelineLayout");

    g_Vk.destroyPipelineLayout = (PFN_vkDestroyPipelineLayout)loadProc(
        g_Vk.libvulkan,
        "vkDestroyPipelineLayout");

    g_Vk.createGraphicsPipeline = (PFN_vkCreateGraphicsPipelines)loadProc(
        g_Vk.libvulkan,
        "vkCreateGraphicsPipelines");

    g_Vk.createComputePipeline = (PFN_vkCreateComputePipelines)loadProc(
        g_Vk.libvulkan,
        "vkCreateComputePipelines");

    g_Vk.destroyPipeline = (PFN_vkDestroyPipeline)loadProc(
        g_Vk.libvulkan,
        "vkDestroyPipeline");

    g_Vk.waitQueue = (PFN_vkQueueWaitIdle)loadProc(
        g_Vk.libvulkan,
        "vkQueueWaitIdle");

    // clang-format on
}

VkBool32 VKAPI_CALL debugCallbackVk(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagBitsEXT type,
    const VkDebugUtilsMessengerCallbackDataEXT* data,
    void* userData)
{
    if (!g_Vk.callback || !data || !data->pMessage) {
        return VK_FALSE;
    }

    PalDebugMessageType debugType = PAL_DEBUG_MESSAGE_TYPE_GENERAL;
    if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT) {
        debugType = PAL_DEBUG_MESSAGE_TYPE_VALIDATION;
    } else if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT) {
        debugType = PAL_DEBUG_MESSAGE_TYPE_PERFORMANCE;
    } else if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT) {
        debugType = PAL_DEBUG_MESSAGE_TYPE_GENERAL;
    }

    PalDebugMessageSeverity debugSeverity = PAL_DEBUG_MESSAGE_SEVERITY_INFO;
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        debugSeverity = PAL_DEBUG_MESSAGE_SEVERITY_ERROR;
    } else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        debugSeverity = PAL_DEBUG_MESSAGE_SEVERITY_WARNING;
    } else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) {
        debugSeverity = PAL_DEBUG_MESSAGE_SEVERITY_INFO;
    } else {
        return VK_FALSE;
    }

    g_Vk.callback(userData, debugSeverity, debugType, data->pMessage);
    return VK_FALSE;
}

static void* VKAPI_CALL allocateVk(
    void* pUserData,
    size_t size,
    size_t alignment,
    VkSystemAllocationScope allocationScope)
{
    (void)pUserData;
    (void)allocationScope;

    if (size == 0) {
        return nullptr;
    }

    size_t align = alignment < sizeof(void*) ? sizeof(void*) : alignment;
    size_t totalSize = size + sizeof(AllocHeaderVk) + align;
    uint8_t* raw = palAllocate(g_Vk.allocator, totalSize, align);
    if (!raw) {
        return nullptr;
    }

    uintptr_t rawAddr = (uintptr_t)raw + sizeof(AllocHeaderVk);
    uintptr_t alignedAddr = (rawAddr + (align - 1)) & ~(uintptr_t)(align - 1);
    AllocHeaderVk* header = (AllocHeaderVk*)(alignedAddr - sizeof(AllocHeaderVk));
    header->size = size;
    header->offset = (size_t)(alignedAddr - (uintptr_t)raw);

    return (void*)alignedAddr;
}

static void VKAPI_CALL freeVk(
    void* pUserData,
    void* ptr)
{
    (void)pUserData;

    if (!ptr) {
        return;
    }

    AllocHeaderVk* header = (AllocHeaderVk*)((uint8_t*)ptr - sizeof(AllocHeaderVk));
    void* raw = (uint8_t*)ptr - header->offset;
    palFree(g_Vk.allocator, raw);
}

static void* VKAPI_CALL reallocVk(
    void* pUserData,
    void* pOriginal,
    size_t size,
    size_t alignment,
    VkSystemAllocationScope allocationScope)
{
    if (!pOriginal) {
        return allocateVk(pUserData, size, alignment, allocationScope);
    }

    if (size == 0) {
        freeVk(pUserData, pOriginal);
        return nullptr;
    }

    AllocHeaderVk* oldHeader = (AllocHeaderVk*)((uint8_t*)pOriginal - sizeof(AllocHeaderVk));
    void* newPtr = allocateVk(pUserData, size, alignment, allocationScope);
    if (!newPtr) {
        return nullptr;
    }

    size_t copySize = oldHeader->size < size ? oldHeader->size : size;
    memcpy(newPtr, pOriginal, copySize);
    freeVk(pUserData, pOriginal);

    return newPtr;
}

static void reportInitError(
    const PalGraphicsDebugger* debugger,
    const char* message)
{
    if (debugger && debugger->callback) {
        debugger->callback(
            debugger->userData,
            PAL_DEBUG_MESSAGE_SEVERITY_ERROR,
            PAL_DEBUG_MESSAGE_TYPE_GENERAL,
            message);
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL initGraphicsVk(
    const PalGraphicsDebugger* debugger,
    const PalAllocator* allocator)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    uint32_t version = VK_API_VERSION_1_0;
    PalBool versionFallback = PAL_FALSE;

    memset(&g_Vk, 0, sizeof(Vulkan));
    g_Vk.allocator = allocator;

    g_Vk.libvulkan = palLoadLibrary(VK_LIB_NAME);
    if (!g_Vk.libvulkan) {
        reportInitError(debugger, "Failed to load Vulkan");
        return PAL_RESULT_CODE_PLATFORM_FAILURE;
    }

    loadProcs();
    if (!g_Vk.createInstance || !g_Vk.enumerateInstanceExtensionProperties) {
        reportInitError(debugger, "Failed to load core Vulkan entry points");
        palResult = PAL_RESULT_CODE_PLATFORM_FAILURE;
        goto cleanup;
    }

    if (g_Vk.enumerateInstanceVersion) {
        g_Vk.enumerateInstanceVersion(&version);
        if (version <= VK_API_VERSION_1_0) {
            versionFallback = PAL_TRUE;
        }
    } else {
        versionFallback = PAL_TRUE;
    }

    uint32_t layerCount = 0;
    PalBool hasValidationLayer = PAL_FALSE;
    PalBool wantDebug = (debugger && debugger->callback) ? PAL_TRUE : PAL_FALSE;
    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = {0};
    debugCreateInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;

    if (wantDebug && g_Vk.enumerateInstanceLayerProperties) {
        VkResult result = g_Vk.enumerateInstanceLayerProperties(&layerCount, nullptr);
        if (result == VK_SUCCESS && layerCount > 0) {
            VkLayerProperties* props = palAllocate(g_Vk.allocator, sizeof(VkLayerProperties) * (size_t)layerCount, 0);
            if (!props) {
                reportInitError(debugger, "Out of memory");
                palResult = PAL_RESULT_CODE_OUT_OF_MEMORY;
                goto cleanup;
            }

            g_Vk.enumerateInstanceLayerProperties(&layerCount, props);
            for (uint32_t i = 0; i < layerCount; i++) {
                if (strcmp(props[i].layerName, "VK_LAYER_KHRONOS_validation") == 0) {
                    hasValidationLayer = PAL_TRUE;
                    break;
                }
            }
            palFree(g_Vk.allocator, props);
        }

        if (!debugger->denyGeneral) {
            debugCreateInfo.messageType |= VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
        }

        if (!debugger->denyPerformance) {
            debugCreateInfo.messageType |= VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        }

        if (!debugger->denyValidation) {
            debugCreateInfo.messageType |= VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        }

        if (!debugger->denyInfoSeverity) {
            debugCreateInfo.messageSeverity |= VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
        }

        if (!debugger->denyWarningSeverity) {
            debugCreateInfo.messageSeverity |= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
        }

        if (!debugger->denyErrorSeverity) {
            debugCreateInfo.messageSeverity |= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        }

        debugCreateInfo.pUserData = debugger->userData;
        debugCreateInfo.pfnUserCallback = debugCallbackVk;
        g_Vk.callback = debugger->callback;
    }

    uint32_t extCount = 0;
    VkResult result = g_Vk.enumerateInstanceExtensionProperties(nullptr, &extCount, nullptr);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    VkExtensionProperties* extensionProps = palAllocate(
        g_Vk.allocator,
        sizeof(VkExtensionProperties) * (size_t)extCount,
        0);

    if (!extensionProps) {
        reportInitError(debugger, "Out of memory");
        palResult = PAL_RESULT_CODE_OUT_OF_MEMORY;
        goto cleanup;
    }

    PalBool hasXlib = PAL_FALSE;
    PalBool hasXcb = PAL_FALSE;
    PalBool hasWayland = PAL_FALSE;
    PalBool hasWin32 = PAL_FALSE;
    PalBool hasSurface = PAL_FALSE;
    PalBool hasExtDebug = PAL_FALSE;
    g_Vk.enumerateInstanceExtensionProperties(nullptr, &extCount, extensionProps);

    for (uint32_t i = 0; i < extCount; i++) {
        const char* extName = extensionProps[i].extensionName;
        if (strcmp(extName, "VK_KHR_xlib_surface") == 0) {
            hasXlib = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_xcb_surface") == 0) {
            hasXcb = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_wayland_surface") == 0) {
            hasWayland = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_win32_surface") == 0) {
            hasWin32 = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_surface") == 0) {
            hasSurface = PAL_TRUE;

        } else if (strcmp(extName, "VK_EXT_debug_utils") == 0) {
            hasExtDebug = PAL_TRUE;
        }
    }
    palFree(g_Vk.allocator, extensionProps);

    const char* extensions[8] = {0};
    uint32_t extensionCount = 0;
    if (hasSurface) {
        extensions[extensionCount++] = "VK_KHR_surface";
        if (hasWayland) {
            extensions[extensionCount++] = "VK_KHR_wayland_surface";
        }

        if (hasXlib) {
            extensions[extensionCount++] = "VK_KHR_xlib_surface";
        }

        if (hasXcb) {
            extensions[extensionCount++] = "VK_KHR_xcb_surface";
        }

        if (hasWin32) {
            extensions[extensionCount++] = "VK_KHR_win32_surface";
        }
    }

    const char* layers[2] = {0};
    layerCount = 0;
    PalBool enableDebugUtils = (wantDebug && hasExtDebug) ? PAL_TRUE : PAL_FALSE;
    if (enableDebugUtils) {
        extensions[extensionCount++] = "VK_EXT_debug_utils";
        if (hasValidationLayer) {
            layers[layerCount++] = "VK_LAYER_KHRONOS_validation";
        }
    }

    if (versionFallback) {
        extensions[extensionCount++] = "VK_KHR_get_physical_device_properties2";
    }

    VkApplicationInfo appInfo = {0};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.apiVersion = version;
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "Engine";
    appInfo.pApplicationName = "App";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);

    VkInstanceCreateInfo instanceCreateInfo = {0};
    instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceCreateInfo.pApplicationInfo = &appInfo;
    instanceCreateInfo.enabledExtensionCount = extensionCount;
    instanceCreateInfo.ppEnabledExtensionNames = extensions;
    instanceCreateInfo.enabledLayerCount = layerCount;
    instanceCreateInfo.ppEnabledLayerNames = layers;

    if (enableDebugUtils && debugCreateInfo.messageType != 0 && debugCreateInfo.messageSeverity != 0) {
        instanceCreateInfo.pNext = &debugCreateInfo;
    }

    g_Vk.allocatorVk.pfnAllocation = allocateVk;
    g_Vk.allocatorVk.pfnFree = freeVk;
    g_Vk.allocatorVk.pfnReallocation = reallocVk;

    VkInstance instance = nullptr;
    result = g_Vk.createInstance(&instanceCreateInfo, &g_Vk.allocatorVk, &instance);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    g_Vk.instance = instance;

    if (versionFallback) {
        g_Vk.getPhysicalDeviceFeatures2 = (PFN_vkGetPhysicalDeviceFeatures2KHR)g_Vk.getInstanceProcAddr(
            instance,
            "vkGetPhysicalDeviceFeatures2KHR");

        g_Vk.getPhysicalDeviceProperties2 = (PFN_vkGetPhysicalDeviceProperties2KHR)g_Vk.getInstanceProcAddr(
            instance,
            "vkGetPhysicalDeviceProperties2KHR");
    }

    if (hasWayland) {
        g_Vk.createWaylandSurface = (PFN_vkCreateWaylandSurfaceKHR)g_Vk.getInstanceProcAddr(
            instance,
            "vkCreateWaylandSurfaceKHR");
    }

    if (hasXlib) {
        g_Vk.createXlibSurface = (PFN_vkCreateXlibSurfaceKHR)g_Vk.getInstanceProcAddr(
            instance,
            "vkCreateXlibSurfaceKHR");
    }

    if (hasXcb) {
        // clang-format off
        g_Vk.createXcbSurface = (PFN_vkCreateXcbSurfaceKHR)g_Vk.getInstanceProcAddr(
            instance, 
            "vkCreateXcbSurfaceKHR");
        // clang-format on
    }

    if (hasWin32) {
        g_Vk.createWin32Surface = (PFN_vkCreateWin32SurfaceKHR)g_Vk.getInstanceProcAddr(
            instance,
            "vkCreateWin32SurfaceKHR");
    }

    // clang-format off
    g_Vk.destroySurface = (PFN_vkDestroySurfaceKHR)g_Vk.getInstanceProcAddr(
        instance, 
        "vkDestroySurfaceKHR");
    // clang-format on

    g_Vk.getSurfaceCapabilities = (PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR)g_Vk.getInstanceProcAddr(
        instance,
        "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");

    g_Vk.getSurfacePresentModes = (PFN_vkGetPhysicalDeviceSurfacePresentModesKHR)g_Vk.getInstanceProcAddr(
        instance,
        "vkGetPhysicalDeviceSurfacePresentModesKHR");

    g_Vk.getSurfaceFormats = (PFN_vkGetPhysicalDeviceSurfaceFormatsKHR)g_Vk.getInstanceProcAddr(
        instance,
        "vkGetPhysicalDeviceSurfaceFormatsKHR");

    g_Vk.checkSurfaceSupport = (PFN_vkGetPhysicalDeviceSurfaceSupportKHR)g_Vk.getInstanceProcAddr(
        instance,
        "vkGetPhysicalDeviceSurfaceSupportKHR");

    if (enableDebugUtils && debugCreateInfo.messageType != 0 && debugCreateInfo.messageSeverity != 0) {
        g_Vk.createMessenger = (PFN_vkCreateDebugUtilsMessengerEXT)g_Vk.getInstanceProcAddr(
            instance,
            "vkCreateDebugUtilsMessengerEXT");

        g_Vk.destroyMessenger = (PFN_vkDestroyDebugUtilsMessengerEXT)g_Vk.getInstanceProcAddr(
            instance,
            "vkDestroyDebugUtilsMessengerEXT");

        if (g_Vk.createMessenger) {
            g_Vk.createMessenger(instance, &debugCreateInfo, &g_Vk.allocatorVk, &g_Vk.messenger);
        }
    }

    g_Vk.adapters = nullptr;
    return PAL_RESULT_SUCCESS;

cleanup:
    if (g_Vk.libvulkan) {
        palFreeLibrary(g_Vk.libvulkan);
    }

    memset(&g_Vk, 0, sizeof(Vulkan));
    return palResult;
}

void PAL_CALL shutdownGraphicsVk(void)
{
    if (g_Vk.messenger && g_Vk.destroyMessenger) {
        g_Vk.destroyMessenger(g_Vk.instance, g_Vk.messenger, &g_Vk.allocatorVk);
    }

    if (g_Vk.instance && g_Vk.destroyInstance) {
        g_Vk.destroyInstance(g_Vk.instance, &g_Vk.allocatorVk);
    }

    if (g_Vk.libvulkan) {
        palFreeLibrary(g_Vk.libvulkan);
    }

    if (g_Vk.adapters) {
        palFree(g_Vk.allocator, g_Vk.adapters);
    }

    memset(&g_Vk, 0, sizeof(Vulkan));
}

#endif // PAL_HAS_VULKAN_BACKEND