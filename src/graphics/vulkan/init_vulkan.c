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

/* =========================================================================
 * Helper
 * ========================================================================= */

static void loadProcs(void)
{
    // clang-format off

    g_Vk.enumerateInstanceVersion = (PFN_vkEnumerateInstanceVersion)palGetSymbol(
        g_Vk.libvulkan,
        "vkEnumerateInstanceVersion");

    g_Vk.enumerateInstanceExtensionProperties = (PFN_vkEnumerateInstanceExtensionProperties)palGetSymbol(
        g_Vk.libvulkan,
        "vkEnumerateInstanceExtensionProperties");

    g_Vk.createInstance = (PFN_vkCreateInstance)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateInstance");

    g_Vk.destroyInstance = (PFN_vkDestroyInstance)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyInstance");

    g_Vk.enumeratePhysicalDevices = (PFN_vkEnumeratePhysicalDevices)palGetSymbol(
        g_Vk.libvulkan,
        "vkEnumeratePhysicalDevices");

    g_Vk.getPhysicalDeviceProperties = (PFN_vkGetPhysicalDeviceProperties)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceProperties");

    g_Vk.getPhysicalDeviceMemoryProperties = (PFN_vkGetPhysicalDeviceMemoryProperties)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceMemoryProperties");

    g_Vk.enumerateInstanceLayerProperties = (PFN_vkEnumerateInstanceLayerProperties)palGetSymbol(
        g_Vk.libvulkan,
        "vkEnumerateInstanceLayerProperties");

    g_Vk.getPhysicalDeviceQueueFamilyProperties = (PFN_vkGetPhysicalDeviceQueueFamilyProperties)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceQueueFamilyProperties");

    g_Vk.enumerateDeviceExtensionProperties = (PFN_vkEnumerateDeviceExtensionProperties)palGetSymbol(
        g_Vk.libvulkan,
        "vkEnumerateDeviceExtensionProperties");

    g_Vk.getPhysicalDeviceFeatures = (PFN_vkGetPhysicalDeviceFeatures)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceFeatures");

    g_Vk.getPhysicalDeviceFeatures2 = (PFN_vkGetPhysicalDeviceFeatures2)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceFeatures2");

    g_Vk.getInstanceProcAddr = (PFN_vkGetInstanceProcAddr)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetInstanceProcAddr");

    g_Vk.createImage = (PFN_vkCreateImage)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateImage");

    g_Vk.destroyImage = (PFN_vkDestroyImage)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyImage");

    g_Vk.createImageView = (PFN_vkCreateImageView)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateImageView");

    g_Vk.destroyImageView = (PFN_vkDestroyImageView)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyImageView");

    g_Vk.createShader = (PFN_vkCreateShaderModule)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateShaderModule");

    g_Vk.destroyShader = (PFN_vkDestroyShaderModule)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyShaderModule");

    g_Vk.createSampler = (PFN_vkCreateSampler)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateSampler");

    g_Vk.destroySampler = (PFN_vkDestroySampler)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroySampler");

    g_Vk.getPhysicalDeviceProperties2 = (PFN_vkGetPhysicalDeviceProperties2)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceProperties2");

    g_Vk.getPhysicalDeviceFormatProperties = (PFN_vkGetPhysicalDeviceFormatProperties)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceFormatProperties");

    g_Vk.getPhysicalDeviceImageFormatProperties = (PFN_vkGetPhysicalDeviceImageFormatProperties)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetPhysicalDeviceImageFormatProperties");

    g_Vk.createDevice = (PFN_vkCreateDevice)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateDevice");

    g_Vk.destroyDevice = (PFN_vkDestroyDevice)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyDevice");

    g_Vk.getDeviceQueue = (PFN_vkGetDeviceQueue)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetDeviceQueue");

    g_Vk.queueSubmit = (PFN_vkQueueSubmit)palGetSymbol(
        g_Vk.libvulkan,
        "vkQueueSubmit");

    g_Vk.getDeviceProcAddr = (PFN_vkGetDeviceProcAddr)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetDeviceProcAddr");

    g_Vk.getImageMemoryRequirements = (PFN_vkGetImageMemoryRequirements)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetImageMemoryRequirements");

    g_Vk.allocateMemory = (PFN_vkAllocateMemory)palGetSymbol(
        g_Vk.libvulkan,
        "vkAllocateMemory");

    g_Vk.freeMemory = (PFN_vkFreeMemory)palGetSymbol(
        g_Vk.libvulkan,
        "vkFreeMemory");

    g_Vk.bindImageMemory = (PFN_vkBindImageMemory)palGetSymbol(
        g_Vk.libvulkan,
        "vkBindImageMemory");

    g_Vk.createCommandPool = (PFN_vkCreateCommandPool)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateCommandPool");

    g_Vk.destroyCommandPool = (PFN_vkDestroyCommandPool)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyCommandPool");

    g_Vk.allocateCommandBuffer = (PFN_vkAllocateCommandBuffers)palGetSymbol(
        g_Vk.libvulkan,
        "vkAllocateCommandBuffers");

    g_Vk.freeCommandBuffer = (PFN_vkFreeCommandBuffers)palGetSymbol(
        g_Vk.libvulkan,
        "vkFreeCommandBuffers");

    g_Vk.createFence = (PFN_vkCreateFence)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateFence");

    g_Vk.destroyFence = (PFN_vkDestroyFence)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyFence");

    g_Vk.resetFence = (PFN_vkResetFences)palGetSymbol(
        g_Vk.libvulkan,
        "vkResetFences");

    g_Vk.waitFence = (PFN_vkWaitForFences)palGetSymbol(
        g_Vk.libvulkan,
        "vkWaitForFences");

    g_Vk.isFenceSignaled = (PFN_vkGetFenceStatus)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetFenceStatus");

    g_Vk.createSemaphore = (PFN_vkCreateSemaphore)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateSemaphore");

    g_Vk.destroySemaphore = (PFN_vkDestroySemaphore)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroySemaphore");

    g_Vk.cmdBegin = (PFN_vkBeginCommandBuffer)palGetSymbol(
        g_Vk.libvulkan,
        "vkBeginCommandBuffer");

    g_Vk.cmdEnd = (PFN_vkEndCommandBuffer)palGetSymbol(
        g_Vk.libvulkan,
        "vkEndCommandBuffer");

    g_Vk.resetCommandBuffer = (PFN_vkResetCommandBuffer)palGetSymbol(
        g_Vk.libvulkan,
        "vkResetCommandBuffer");

    g_Vk.cmdExecuteCommandBuffer = (PFN_vkCmdExecuteCommands)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdExecuteCommands");

    g_Vk.cmdCopyBuffer = (PFN_vkCmdCopyBuffer)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdCopyBuffer");

    g_Vk.cmdCopyBufferToImage = (PFN_vkCmdCopyBufferToImage)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdCopyBufferToImage");

    g_Vk.cmdCopyImage = (PFN_vkCmdCopyImage)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdCopyImage");

    g_Vk.cmdCopyImageToBuffer = (PFN_vkCmdCopyImageToBuffer)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdCopyImageToBuffer");

    g_Vk.cmdBindPipeline = (PFN_vkCmdBindPipeline)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdBindPipeline");

    g_Vk.cmdSetViewports = (PFN_vkCmdSetViewport)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdSetViewport");

    g_Vk.cmdSetScissors = (PFN_vkCmdSetScissor)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdSetScissor");

    g_Vk.cmdBindVertexBuffers = (PFN_vkCmdBindVertexBuffers)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdBindVertexBuffers");

    g_Vk.cmdBindIndexBuffer = (PFN_vkCmdBindIndexBuffer)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdBindIndexBuffer");

    g_Vk.cmdDraw = (PFN_vkCmdDraw)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdDraw");

    g_Vk.cmdDrawIndirect = (PFN_vkCmdDrawIndirect)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdDrawIndirect");

    g_Vk.cmdDrawIndexed = (PFN_vkCmdDrawIndexed)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdDrawIndexed");

    g_Vk.cmdDrawIndexedIndirect = (PFN_vkCmdDrawIndexedIndirect)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdDrawIndexedIndirect");

    g_Vk.cmdDispatch = (PFN_vkCmdDispatch)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdDispatch");

    g_Vk.cmdDispatchIndirect = (PFN_vkCmdDispatchIndirect)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdDispatchIndirect");

    g_Vk.cmdBindDescriptorSets = (PFN_vkCmdBindDescriptorSets)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdBindDescriptorSets");

    g_Vk.cmdPushConstants = (PFN_vkCmdPushConstants)palGetSymbol(
        g_Vk.libvulkan,
        "vkCmdPushConstants");

    g_Vk.createBuffer = (PFN_vkCreateBuffer)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateBuffer");

    g_Vk.destroyBuffer = (PFN_vkDestroyBuffer)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyBuffer");

    g_Vk.mapMemory = (PFN_vkMapMemory)palGetSymbol(
        g_Vk.libvulkan,
        "vkMapMemory");

    g_Vk.unmapMemory = (PFN_vkUnmapMemory)palGetSymbol(
        g_Vk.libvulkan,
        "vkUnmapMemory");

    g_Vk.getBufferMemoryRequirements = (PFN_vkGetBufferMemoryRequirements)palGetSymbol(
        g_Vk.libvulkan,
        "vkGetBufferMemoryRequirements");

    g_Vk.bindBufferMemory = (PFN_vkBindBufferMemory)palGetSymbol(
        g_Vk.libvulkan,
        "vkBindBufferMemory");

    g_Vk.createDescriptorSetLayout = (PFN_vkCreateDescriptorSetLayout)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateDescriptorSetLayout");

    g_Vk.destroyDescriptorSetLayout = (PFN_vkDestroyDescriptorSetLayout)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyDescriptorSetLayout");

    g_Vk.createDescriptorPool = (PFN_vkCreateDescriptorPool)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateDescriptorPool");

    g_Vk.destroyDescriptorPool = (PFN_vkDestroyDescriptorPool)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyDescriptorPool");

    g_Vk.resetDescriptorPool = (PFN_vkResetDescriptorPool)palGetSymbol(
        g_Vk.libvulkan,
        "vkResetDescriptorPool");

    g_Vk.allocateDescriptorSet = (PFN_vkAllocateDescriptorSets)palGetSymbol(
        g_Vk.libvulkan,
        "vkAllocateDescriptorSets");

    g_Vk.updateDescriptorSet = (PFN_vkUpdateDescriptorSets)palGetSymbol(
        g_Vk.libvulkan,
        "vkUpdateDescriptorSets");

    g_Vk.createPipelineLayout = (PFN_vkCreatePipelineLayout)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreatePipelineLayout");

    g_Vk.destroyPipelineLayout = (PFN_vkDestroyPipelineLayout)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyPipelineLayout");

    g_Vk.createGraphicsPipeline = (PFN_vkCreateGraphicsPipelines)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateGraphicsPipelines");

    g_Vk.createComputePipeline = (PFN_vkCreateComputePipelines)palGetSymbol(
        g_Vk.libvulkan,
        "vkCreateComputePipelines");

    g_Vk.destroyPipeline = (PFN_vkDestroyPipeline)palGetSymbol(
        g_Vk.libvulkan,
        "vkDestroyPipeline");

    g_Vk.waitQueue = (PFN_vkQueueWaitIdle)palGetSymbol(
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
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    loadProcs();
    if (!g_Vk.createInstance || !g_Vk.enumerateInstanceExtensionProperties) {
        reportInitError(debugger, "Failed to load core Vulkan entry points");
        palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_VULKAN, 0);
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
                palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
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

    PalBool hasValidationFeatures = PAL_FALSE;
    if (hasValidationLayer && wantDebug && debugger->enableGPUValidation) {
        uint32_t layerExtCount = 0;
        VkResult ret = g_Vk.enumerateInstanceExtensionProperties(
            "VK_LAYER_KHRONOS_validation",
            &layerExtCount,
            nullptr);

        if (ret == VK_SUCCESS && layerExtCount > 0) {
            VkExtensionProperties* layerExts = palAllocate(
                g_Vk.allocator,
                sizeof(VkExtensionProperties) * (size_t)layerExtCount,
                0);

            if (layerExts) {
                g_Vk.enumerateInstanceExtensionProperties("VK_LAYER_KHRONOS_validation", &layerExtCount, layerExts);
                for (uint32_t i = 0; i < layerExtCount; i++) {
                    if (strcmp(layerExts[i].extensionName, "VK_EXT_validation_features") == 0) {
                        hasValidationFeatures = PAL_TRUE;
                        break;
                    }
                }
                palFree(g_Vk.allocator, layerExts);
            }
        }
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
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    PalBool hasXlib = PAL_FALSE;
    PalBool hasXcb = PAL_FALSE;
    PalBool hasWayland = PAL_FALSE;
    PalBool hasWin32 = PAL_FALSE;
    PalBool hasSurface = PAL_FALSE;
    PalBool hasExtDebug = PAL_FALSE;
    PalBool hasGetPhysicalDeviceProps2 = PAL_FALSE;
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

        } else if (strcmp(extName, "VK_KHR_get_physical_device_properties2") == 0) {
            hasGetPhysicalDeviceProps2 = PAL_TRUE;
        }
    }
    palFree(g_Vk.allocator, extensionProps);

    const char* extensions[9] = {0};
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

    // clang-format off
    PalBool enableGPUValidation = (hasValidationLayer && 
                                   wantDebug && 
                                   debugger->enableGPUValidation &&
                                   hasValidationFeatures)
                                      ? PAL_TRUE
                                      : PAL_FALSE;
    // clang-format on
    if (enableGPUValidation) {
        extensions[extensionCount++] = "VK_EXT_validation_features";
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

    if (versionFallback && hasGetPhysicalDeviceProps2) {
        extensions[extensionCount++] = "VK_KHR_get_physical_device_properties2";
    }

    VkValidationFeatureEnableEXT validationEnables[] = {
        VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT,
        VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_RESERVE_BINDING_SLOT_EXT,
    };

    VkValidationFeaturesEXT validationFeatures = {0};
    validationFeatures.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    validationFeatures.enabledValidationFeatureCount = 2;
    validationFeatures.pEnabledValidationFeatures = validationEnables;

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
        debugCreateInfo.pNext = instanceCreateInfo.pNext;
        instanceCreateInfo.pNext = &debugCreateInfo;
    }

    if (enableGPUValidation) {
        validationFeatures.pNext = instanceCreateInfo.pNext;
        instanceCreateInfo.pNext = &validationFeatures;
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

    if (versionFallback && hasGetPhysicalDeviceProps2) {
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

    if (g_Vk.adapters) {
        palFree(g_Vk.allocator, g_Vk.adapters);
    }

    if (g_Vk.libvulkan) {
        palFreeLibrary(g_Vk.libvulkan);
    }

    memset(&g_Vk, 0, sizeof(Vulkan));
}

#endif // PAL_HAS_VULKAN_BACKEND