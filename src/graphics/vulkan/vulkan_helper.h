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

#ifndef VULKAN_HELPER_H
#define VULKAN_HELPER_H
#if PAL_HAS_VULKAN_BACKEND

#include "pal2/core/library.h"
#include "pal2/graphics/init.h"
#include "pal2/graphics/shader.h"
#include "pal2/graphics/image.h"
#include "pal2/graphics/queue.h"

#include "graphics/platform.h"
#include "pal2/graphics/pipeline.h"
#include "pal2/graphics/descriptor.h"
#include "graphics/linear_allocator.h"
#include <vulkan/vulkan_core.h>

typedef struct _XDisplay Display;
typedef unsigned long Window;
typedef struct xcb_connection_t xcb_connection_t;
typedef uint32_t xcb_window_t;
typedef struct HINSTANCE__* HINSTANCE;
typedef struct HWND__* HWND;

typedef VkFlags VkWaylandSurfaceCreateFlagsKHR;
typedef VkFlags VkXlibSurfaceCreateFlagsKHR;
typedef VkFlags VkXcbSurfaceCreateFlagsKHR;
typedef VkFlags VkWin32SurfaceCreateFlagsKHR;

typedef struct VkWaylandSurfaceCreateInfoKHR {
    VkStructureType sType;
    const void* pNext;
    VkWaylandSurfaceCreateFlagsKHR flags;
    struct wl_display* display;
    struct wl_surface* surface;
} VkWaylandSurfaceCreateInfoKHR;

typedef struct VkXlibSurfaceCreateInfoKHR {
    VkStructureType sType;
    const void* pNext;
    VkXlibSurfaceCreateFlagsKHR flags;
    Display* dpy;
    Window window;
} VkXlibSurfaceCreateInfoKHR;

typedef struct VkXcbSurfaceCreateInfoKHR {
    VkStructureType sType;
    const void* pNext;
    VkXcbSurfaceCreateFlagsKHR flags;
    xcb_connection_t* connection;
    xcb_window_t window;
} VkXcbSurfaceCreateInfoKHR;

typedef struct VkWin32SurfaceCreateInfoKHR {
    VkStructureType sType;
    const void* pNext;
    VkWin32SurfaceCreateFlagsKHR flags;
    HINSTANCE hinstance;
    HWND hwnd;
} VkWin32SurfaceCreateInfoKHR;

typedef VkResult(VKAPI_PTR* PFN_vkCreateWaylandSurfaceKHR)(
    VkInstance,
    const VkWaylandSurfaceCreateInfoKHR*,
    const VkAllocationCallbacks*,
    VkSurfaceKHR*);

typedef VkResult(VKAPI_PTR* PFN_vkCreateXlibSurfaceKHR)(
    VkInstance,
    const VkXlibSurfaceCreateInfoKHR*,
    const VkAllocationCallbacks*,
    VkSurfaceKHR*);

typedef VkResult(VKAPI_PTR* PFN_vkCreateXcbSurfaceKHR)(
    VkInstance,
    const VkXcbSurfaceCreateInfoKHR*,
    const VkAllocationCallbacks*,
    VkSurfaceKHR*);

typedef VkResult(VKAPI_PTR* PFN_vkCreateWin32SurfaceKHR)(
    VkInstance,
    const VkWin32SurfaceCreateInfoKHR*,
    const VkAllocationCallbacks*,
    VkSurfaceKHR*);

typedef struct PhysicalQueue {
    uint32_t familyIndex;
    VkPhysicalDevice phyDevice;
    VkQueue handle;
    VkQueueFlags usages;
    VkQueueFlags usedUsages;
} PhysicalQueue;

typedef struct DeviceLimits {
    uint32_t maxPayloadSize;
} DeviceLimits;

typedef struct ShaderEntry {
    uint32_t patchControlPoints;
    VkShaderStageFlagBits stage;
    char entryName[PAL_SHADER_ENTRY_NAME_SIZE];
} ShaderEntry;

typedef struct ShaderBindingTableInfo {
    uint32_t raygenCount;
    uint32_t raygenDataSize;
    uint32_t missCount;
    uint32_t missDataSize;
    uint32_t hitCount;
    uint32_t hitDataSize;
    uint32_t callableCount;
    uint32_t callableDataSize;
} ShaderBindingTableInfo;

typedef struct AddressRegion {
    uint32_t startIndex;
    uint32_t offset;
    VkStridedDeviceAddressRegionKHR region;
} AddressRegion;

typedef struct AdapterVk {
    void* reserved;
    VkPhysicalDevice handle;
} AdapterVk;

typedef struct DeviceVk {
    void* reserved;
    uint32_t phyQueueCount;
    uint32_t phyQueueIndex;
    uint32_t queueFamilyCount;
    PalAdapterFeatures features;
    uint32_t memoryClassMask[3];
    VkPhysicalDevice phyDevice;
    VkDevice handle;
    PhysicalQueue* phyQueues;
    PFN_vkGetBufferDeviceAddress getBufferAddress;
    VkShaderStageFlags shaderStages;
    DeviceLimits limits;

    PFN_vkCmdDispatchBase cmdDispatchBase;
    PFN_vkCmdDrawIndirectCount cmdDrawIndirectCount;
    PFN_vkCmdDrawIndexedIndirectCount cmdDrawIndexedIndirectCount;
    PFN_vkCreateSwapchainKHR createSwapchain;
    PFN_vkDestroySwapchainKHR destroySwapchain;
    PFN_vkGetSwapchainImagesKHR getSwapchainImages;
    PFN_vkAcquireNextImageKHR acquireNextImage;
    PFN_vkQueuePresentKHR queuePresent;
    PFN_vkWaitSemaphores waitSemaphore;
    PFN_vkSignalSemaphore signalSemaphore;
    PFN_vkGetSemaphoreCounterValue getSemaphoreValue;
    PFN_vkCmdSetFragmentShadingRateKHR cmdSetFragmentShadingRate;
    PFN_vkCmdDrawMeshTasksEXT cmdDrawMeshTask;
    PFN_vkCmdDrawMeshTasksIndirectEXT cmdDrawMeshTaskIndirect;
    PFN_vkCmdDrawMeshTasksIndirectCountEXT cmdDrawMeshTaskIndirectCount;

    PFN_vkCreateAccelerationStructureKHR createAccelerationStructure;
    PFN_vkDestroyAccelerationStructureKHR destroyAccelerationStructure;
    PFN_vkGetAccelerationStructureBuildSizesKHR getAccelerationBuildsize;
    PFN_vkCmdBuildAccelerationStructuresKHR cmdBuildAccelerationStructures;
    PFN_vkGetAccelerationStructureDeviceAddressKHR getAccelerationDeviceAddress;
    PFN_vkCmdTraceRaysKHR cmdTraceRays;
    PFN_vkCreateRayTracingPipelinesKHR createRayTracingPipeline;
    PFN_vkCmdTraceRaysIndirectKHR cmdTraceRaysIndirect;
    PFN_vkGetRayTracingShaderGroupHandlesKHR getRayTracingShaderGroupHandles;
    PFN_vkCmdBeginRendering cmdBeginRendering;
    PFN_vkCmdEndRendering cmdEndRendering;
    PFN_vkCmdPipelineBarrier2 cmdPipelineBarrier;
    PFN_vkQueueSubmit2 queueSubmit;
    PFN_vkCmdSetCullMode cmdSetCullMode;
    PFN_vkCmdSetFrontFace cmdSetFrontFace;
    PFN_vkCmdSetPrimitiveTopology cmdSetPrimitiveTopology;
    PFN_vkCmdSetDepthTestEnable cmdSetDepthTestEnable;
    PFN_vkCmdSetDepthWriteEnable cmdSetDepthWriteEnable;
    PFN_vkCmdSetStencilOp cmdSetStencilOp;
} DeviceVk;

typedef struct QueueVk {
    void* reserved;
    VkQueueFlags usage;
    PalPipelineStages supportedStages;
    DeviceVk* device;
    PhysicalQueue* phyQueue;
} QueueVk;

typedef struct MemoryVk {
    void* reserved;
    DeviceVk* device;
    PalMemoryType type;
    VkDeviceMemory handle;
} MemoryVk;

typedef struct ImageVk {
    void* reserved;
    PalBool isMemoryManaged;
    DeviceVk* device;
    MemoryVk* memory;
    VkImage handle;
    PalImageInfo info;
} ImageVk;

typedef struct ImageViewVk {
    void* reserved;
    uint32_t layerCount;
    DeviceVk* device;
    ImageVk* image;
    VkImageView handle;
} ImageViewVk;

typedef struct SurfaceVk {
    void* reserved;
    DeviceVk* device;
    VkSurfaceKHR handle;
} SurfaceVk;

typedef struct SwapchainVk {
    void* reserved;
    uint32_t imageCount;
    PalFormat imageFormat;
    DeviceVk* device;
    QueueVk* queue;
    VkSwapchainKHR handle;
    ImageVk* images;
    VkSwapchainCreateInfoKHR createInfo;
} SwapchainVk;

typedef struct ShaderVk {
    void* reserved;
    uint32_t entryCount;
    ShaderEntry* entries;
    DeviceVk* device;
    VkShaderModule handle;
} ShaderVk;

typedef struct CommandPoolVk {
    void* reserved;
    DeviceVk* device;
    QueueVk* queue;
    VkCommandPool handle;
} CommandPoolVk;

typedef struct CommandBufferVk {
    void* reserved;
    PalBool primary;
    DeviceVk* device;
    CommandPoolVk* pool;
    void* pipeline;
    VkBuffer buffer;
    VkDeviceMemory bufferMemory;
    VkCommandBuffer handle;
    PalLinearAllocator allocator;
} CommandBufferVk;

typedef struct FenceVk {
    void* reserved;
    DeviceVk* device;
    VkFence handle;
} FenceVk;

typedef struct SemaphoreVk {
    void* reserved;
    PalBool isTimeline;
    DeviceVk* device;
    VkSemaphore handle;
} SemaphoreVk;

typedef struct BufferVk {
    void* reserved;
    PalBool isMemoryManaged;
    PalBufferUsages usages;
    uint64_t memoryOffset;
    MemoryVk* memory;
    DeviceVk* device;
    VkBuffer handle;
} BufferVk;

typedef struct AccelerationStructureVk {
    void* reserved;
    VkDeviceAddress address;
    VkBuffer buffer;
    VkDeviceMemory bufferMemory;
    VkDeviceAddress bufferAddress;
    DeviceVk* device;
    VkAccelerationStructureKHR handle;
} AccelerationStructureVk;

typedef struct DescriptorSetLayoutVk {
    void* reserved;
    PalDescriptorIndexingFlags flags;
    DeviceVk* device;
    VkDescriptorSetLayout handle;
} DescriptorSetLayoutVk;

typedef struct DescriptorPoolVk {
    void* reserved;
    PalDescriptorIndexingFlags flags;
    DeviceVk* device;
    VkDescriptorPool handle;
} DescriptorPoolVk;

typedef struct DescriptorSetVk {
    void* reserved;
    DeviceVk* device;
    DescriptorPoolVk* pool;
    VkDescriptorSet handle;
} DescriptorSetVk;

typedef struct SamplerVk {
    void* reserved;
    DeviceVk* device;
    VkSampler handle;
} SamplerVk;

typedef struct PipelineLayoutVk {
    void* reserved;
    DeviceVk* device;
    VkPipelineLayout handle;
} PipelineLayoutVk;

typedef struct PipelineVk {
    void* reserved;
    VkPipelineBindPoint bindPoint;
    DeviceVk* device;
    VkPipeline handle;
    VkPipelineLayout layout;
    ShaderBindingTableInfo sbtInfo;
} PipelineVk;

typedef struct ShaderBindingTableVk {
    void* reserved;
    void* stagingPtr;
    PalBool isDirty;
    uint32_t stagingBufferSize;
    uint32_t handleSize;
    DeviceVk* device;
    VkBuffer buffer;
    VkBuffer stagingBuffer;
    VkDeviceMemory bufferMemory;
    VkDeviceMemory stagingBufferMemory;
    VkDeviceAddress baseAddress;
    PipelineVk* pipeline;
    AddressRegion raygen;
    AddressRegion miss;
    AddressRegion hit;
    AddressRegion callable;
} ShaderBindingTableVk;

typedef struct Vulkan {
    PalLibrary* libvulkan;
    VkInstance instance;
    VkDebugUtilsMessengerEXT messenger;
    PalDebugCallback callback;
    const PalAllocator* allocator;
    AdapterVk* adapters;
    VkAllocationCallbacks allocatorVk;

    PFN_vkEnumerateInstanceVersion enumerateInstanceVersion;
    PFN_vkEnumerateInstanceExtensionProperties enumerateInstanceExtensionProperties;
    PFN_vkDestroyInstance destroyInstance;
    PFN_vkCreateInstance createInstance;
    PFN_vkEnumeratePhysicalDevices enumeratePhysicalDevices;
    PFN_vkGetPhysicalDeviceProperties getPhysicalDeviceProperties;
    PFN_vkGetPhysicalDeviceMemoryProperties getPhysicalDeviceMemoryProperties;
    PFN_vkEnumerateInstanceLayerProperties enumerateInstanceLayerProperties;
    PFN_vkGetPhysicalDeviceQueueFamilyProperties getPhysicalDeviceQueueFamilyProperties;
    PFN_vkEnumerateDeviceExtensionProperties enumerateDeviceExtensionProperties;
    PFN_vkGetPhysicalDeviceFeatures getPhysicalDeviceFeatures;
    PFN_vkGetPhysicalDeviceFeatures2 getPhysicalDeviceFeatures2;
    PFN_vkGetInstanceProcAddr getInstanceProcAddr;
    PFN_vkCreateImageView createImageView;
    PFN_vkDestroyImageView destroyImageView;
    PFN_vkGetPhysicalDeviceProperties2 getPhysicalDeviceProperties2;
    PFN_vkGetPhysicalDeviceFormatProperties getPhysicalDeviceFormatProperties;
    PFN_vkGetPhysicalDeviceImageFormatProperties getPhysicalDeviceImageFormatProperties;
    PFN_vkGetImageMemoryRequirements getImageMemoryRequirements;
    PFN_vkAllocateMemory allocateMemory;
    PFN_vkFreeMemory freeMemory;
    PFN_vkBindImageMemory bindImageMemory;
    PFN_vkCreateDevice createDevice;
    PFN_vkDestroyDevice destroyDevice;
    PFN_vkGetDeviceQueue getDeviceQueue;
    PFN_vkQueueSubmit queueSubmit;
    PFN_vkGetDeviceProcAddr getDeviceProcAddr;
    PFN_vkCreateImage createImage;
    PFN_vkDestroyImage destroyImage;
    PFN_vkCreateShaderModule createShader;
    PFN_vkDestroyShaderModule destroyShader;
    PFN_vkCreateSampler createSampler;
    PFN_vkDestroySampler destroySampler;
    PFN_vkCreateCommandPool createCommandPool;
    PFN_vkDestroyCommandPool destroyCommandPool;
    PFN_vkAllocateCommandBuffers allocateCommandBuffer;
    PFN_vkFreeCommandBuffers freeCommandBuffer;
    PFN_vkCreateFence createFence;
    PFN_vkDestroyFence destroyFence;
    PFN_vkResetFences resetFence;
    PFN_vkWaitForFences waitFence;
    PFN_vkGetFenceStatus isFenceSignaled;
    PFN_vkCreateSemaphore createSemaphore;
    PFN_vkDestroySemaphore destroySemaphore;

    PFN_vkBeginCommandBuffer cmdBegin;
    PFN_vkEndCommandBuffer cmdEnd;
    PFN_vkResetCommandBuffer resetCommandBuffer;
    PFN_vkCmdExecuteCommands cmdExecuteCommandBuffer;
    PFN_vkCmdCopyBuffer cmdCopyBuffer;
    PFN_vkCmdCopyBufferToImage cmdCopyBufferToImage;
    PFN_vkCmdCopyImage cmdCopyImage;
    PFN_vkCmdCopyImageToBuffer cmdCopyImageToBuffer;
    PFN_vkCmdBindPipeline cmdBindPipeline;
    PFN_vkCmdSetViewport cmdSetViewports;
    PFN_vkCmdSetScissor cmdSetScissors;
    PFN_vkCmdBindVertexBuffers cmdBindVertexBuffers;
    PFN_vkCmdBindIndexBuffer cmdBindIndexBuffer;
    PFN_vkCmdDraw cmdDraw;
    PFN_vkCmdDrawIndirect cmdDrawIndirect;
    PFN_vkCmdDrawIndexed cmdDrawIndexed;
    PFN_vkCmdDrawIndexedIndirect cmdDrawIndexedIndirect;
    PFN_vkCmdDispatch cmdDispatch;
    PFN_vkCmdDispatchIndirect cmdDispatchIndirect;
    PFN_vkCmdBindDescriptorSets cmdBindDescriptorSets;
    PFN_vkCmdPushConstants cmdPushConstants;
    PFN_vkCreateWaylandSurfaceKHR createWaylandSurface;
    PFN_vkCreateXlibSurfaceKHR createXlibSurface;
    PFN_vkCreateXcbSurfaceKHR createXcbSurface;
    PFN_vkCreateWin32SurfaceKHR createWin32Surface;
    PFN_vkDestroySurfaceKHR destroySurface;
    PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR getSurfaceCapabilities;
    PFN_vkGetPhysicalDeviceSurfaceFormatsKHR getSurfaceFormats;
    PFN_vkGetPhysicalDeviceSurfacePresentModesKHR getSurfacePresentModes;
    PFN_vkGetPhysicalDeviceSurfaceSupportKHR checkSurfaceSupport;
    PFN_vkCreateBuffer createBuffer;
    PFN_vkDestroyBuffer destroyBuffer;
    PFN_vkGetBufferMemoryRequirements getBufferMemoryRequirements;
    PFN_vkBindBufferMemory bindBufferMemory;
    PFN_vkMapMemory mapMemory;
    PFN_vkUnmapMemory unmapMemory;

    PFN_vkCreateDescriptorSetLayout createDescriptorSetLayout;
    PFN_vkDestroyDescriptorSetLayout destroyDescriptorSetLayout;
    PFN_vkCreateDescriptorPool createDescriptorPool;
    PFN_vkDestroyDescriptorPool destroyDescriptorPool;
    PFN_vkResetDescriptorPool resetDescriptorPool;
    PFN_vkAllocateDescriptorSets allocateDescriptorSet;
    PFN_vkUpdateDescriptorSets updateDescriptorSet;
    PFN_vkCreatePipelineLayout createPipelineLayout;
    PFN_vkDestroyPipelineLayout destroyPipelineLayout;
    PFN_vkCreateGraphicsPipelines createGraphicsPipeline;
    PFN_vkCreateComputePipelines createComputePipeline;
    PFN_vkDestroyPipeline destroyPipeline;
    PFN_vkCreateDebugUtilsMessengerEXT createMessenger;
    PFN_vkDestroyDebugUtilsMessengerEXT destroyMessenger;
    PFN_vkQueueWaitIdle waitQueue;
} Vulkan;

extern Vulkan g_Vk;

PalResult makeResultVk(VkResult result);
VkFormat formatToVk(PalFormat format);
VkSampleCountFlags samplesToVk(PalSampleCount count);
VkExtent2D getShadingRateSizeVk(PalFragmentShadingRate rate);

VkFragmentShadingRateCombinerOpKHR combinerOpsToVk(PalFragmentShadingRateCombinerOp op);
VkImageAspectFlags imageAspectToVk(PalImageAspect aspect);
VkStencilOp stencilOpToVk(PalStencilOp op);
VkCompareOp compareOpToVk(PalCompareOp op);

uint32_t findBestMemoryIndexVk(
    VkPhysicalDevice phyDevice,
    uint32_t memoryMask);

VkFormat vertexTypeToVk(PalVertexType type);

void fillBuildInfoVk(
    PalBool getBuildSize,
    const PalAccelerationStructureBuildInfo* info,
    VkAccelerationStructureGeometryKHR* geometries,
    VkAccelerationStructureBuildGeometryInfoKHR* outBuildInfo,
    void* outData);

VkPipelineStageFlags2 pipelineStagesToVk(PalPipelineStages stages);

PalAdapterFeatures PAL_CALL getAdapterFeaturesVk(PalAdapter* adapter);

static inline uint64_t toNanosecondsVk(uint64_t timeout)
{
    if (timeout == 0) {
        return 0;
    }

    if (timeout == PAL_INFINITE || timeout > (UINT64_MAX / 1000000ULL)) {
        return UINT64_MAX;
    }

    return timeout * 1000000ULL;
}

#endif // PAL_HAS_VULKAN_BACKEND
#endif // VULKAN_HELPER_H