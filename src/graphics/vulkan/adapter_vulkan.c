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

#include "pal2/graphics/adapter.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

PalResult PAL_CALL enumerateAdaptersVk(
    uint32_t* count,
    PalAdapter** adapters)
{
    if (!g_Vk.instance || !g_Vk.getPhysicalDeviceFeatures2) {
        if (!adapters) {
            *count = 0;
        }
        return PAL_RESULT_SUCCESS;
    }

    uint32_t deviceCount = 0;
    VkResult ret = g_Vk.enumeratePhysicalDevices(g_Vk.instance, &deviceCount, nullptr);
    if (ret != VK_SUCCESS) {
        return makeResultVk(ret);
    }

    if (deviceCount == 0) {
        *count = 0;
        return PAL_RESULT_SUCCESS;
    }

    VkPhysicalDevice* devices = palAllocate(g_Vk.allocator, sizeof(VkPhysicalDevice) * (size_t)deviceCount, 0);
    if (!devices) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    ret = g_Vk.enumeratePhysicalDevices(g_Vk.instance, &deviceCount, devices);
    if (ret != VK_SUCCESS) {
        palFree(g_Vk.allocator, devices);
        return makeResultVk(ret);
    }

    if (adapters) {
        if (g_Vk.adapters) {
            palFree(g_Vk.allocator, g_Vk.adapters);
            g_Vk.adapters = nullptr;
        }

        g_Vk.adapters = palAllocate(g_Vk.allocator, sizeof(AdapterVk) * (size_t)deviceCount, 0);
        if (!g_Vk.adapters) {
            palFree(g_Vk.allocator, devices);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        }
    }

    uint32_t adapterCount = 0;
    VkPhysicalDeviceProperties props = {0};

    for (uint32_t i = 0; i < deviceCount; i++) {
        VkPhysicalDevice phyDevice = devices[i];
        g_Vk.getPhysicalDeviceProperties(phyDevice, &props);

        if (props.apiVersion < VK_API_VERSION_1_3) {
            uint32_t extCount = 0;
            ret = g_Vk.enumerateDeviceExtensionProperties(phyDevice, nullptr, &extCount, nullptr);
            if (ret != VK_SUCCESS || extCount == 0) {
                continue;
            }

            VkExtensionProperties* exts = palAllocate(
                g_Vk.allocator,
                sizeof(VkExtensionProperties) * (size_t)extCount,
                0);
            if (!exts) {
                palFree(g_Vk.allocator, devices);
                if (g_Vk.adapters) {
                    palFree(g_Vk.allocator, g_Vk.adapters);
                    g_Vk.adapters = nullptr;
                }
                return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
            }

            PalBool found = PAL_FALSE;
            g_Vk.enumerateDeviceExtensionProperties(phyDevice, nullptr, &extCount, exts);
            for (uint32_t j = 0; j < extCount; j++) {
                if (strcmp(exts[j].extensionName, "VK_KHR_dynamic_rendering") == 0) {
                    found = PAL_TRUE;
                    break;
                }
            }

            palFree(g_Vk.allocator, exts);
            if (!found) {
                continue;
            }
        }

        VkPhysicalDeviceDynamicRenderingFeaturesKHR required = {0};
        required.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;

        VkPhysicalDeviceFeatures2KHR features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2_KHR;
        features.pNext = &required;
        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);

        if (!required.dynamicRendering) {
            continue;
        }

        if (adapters) {
            if (adapterCount < *count) {
                AdapterVk* tmp = &g_Vk.adapters[adapterCount];
                tmp->handle = phyDevice;
                adapters[adapterCount] = (PalAdapter*)tmp;
                adapterCount++;
            }
        } else {
            adapterCount++;
        }
    }

    *count = adapterCount;
    palFree(g_Vk.allocator, devices);

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL getAdapterInfoVk(
    PalAdapter* adapter,
    PalAdapterInfo* info)
{
    AdapterVk* adapterVk = (AdapterVk*)adapter;
    VkPhysicalDevice phyDevice = (VkPhysicalDevice)adapterVk->handle;
    VkPhysicalDeviceProperties props = {0};
    VkPhysicalDeviceMemoryProperties memProps = {0};

    g_Vk.getPhysicalDeviceMemoryProperties(phyDevice, &memProps);
    g_Vk.getPhysicalDeviceProperties(phyDevice, &props);

    info->apiType = PAL_ADAPTER_API_TYPE_VULKAN;
    info->shaderFormats = PAL_SHADER_FORMAT_SPIRV;
    info->deviceId = props.deviceID;
    info->vendorId = props.vendorID;

    info->vtableVersion = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2;
    info->driverVersion = props.driverVersion;
    strcpy(info->name, props.deviceName);
    strcpy(info->backendName, "PAL Vulkan");

    info->vram = 0;
    info->sharedMemory = 0;
    for (uint32_t i = 0; i < memProps.memoryHeapCount; i++) {
        if (memProps.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
            info->vram += memProps.memoryHeaps[i].size;
        } else {
            info->sharedMemory += memProps.memoryHeaps[i].size;
        }
    }

    switch (props.deviceType) {
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: {
        info->type = PAL_ADAPTER_TYPE_INTEGRATED;
        break;
    }

    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: {
        info->type = PAL_ADAPTER_TYPE_DISCRETE;
        break;
    }

    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: {
        info->type = PAL_ADAPTER_TYPE_VIRTUAL;
        break;
    }

    case VK_PHYSICAL_DEVICE_TYPE_CPU: {
        info->type = PAL_ADAPTER_TYPE_CPU;
        break;
    }

    default: {
        info->type = PAL_ADAPTER_TYPE_UNKNOWN;
        break;
    }
    }
}

void PAL_CALL getAdapterCapabilitiesVk(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps)
{
    AdapterVk* adapterVk = (AdapterVk*)adapter;
    VkPhysicalDevice phyDevice = (VkPhysicalDevice)adapterVk->handle;

    VkPhysicalDeviceProperties props = {0};
    g_Vk.getPhysicalDeviceProperties(phyDevice, &props);
    VkPhysicalDeviceLimits* limits = &props.limits;

    VkPhysicalDeviceProperties2 properties2 = {0};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;

    VkPhysicalDeviceAccelerationStructurePropertiesKHR accProps = {0};
    accProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR;
    properties2.pNext = &accProps;
    g_Vk.getPhysicalDeviceProperties2(phyDevice, &properties2);

    PalViewportCapabilities* viewportCaps = &caps->viewportCaps;
    PalImageCapabilities* imageCaps = &caps->imageCaps;
    PalResourceCapabilities* resourceCaps = &caps->resourceCaps;
    PalComputeCapabilities* computeCaps = &caps->computeCaps;

    uint32_t count = 0;
    g_Vk.getPhysicalDeviceQueueFamilyProperties(phyDevice, &count, nullptr);

    VkQueueFamilyProperties stackQueueProps[16];
    VkQueueFamilyProperties* queueProps = stackQueueProps;
    PalBool heapAllocated = PAL_FALSE;

    if (count > 16) {
        queueProps = palAllocate(g_Vk.allocator, sizeof(VkQueueFamilyProperties) * (size_t)count, 0);
        if (!queueProps) {
            return;
        }
        heapAllocated = PAL_TRUE;
    }

    g_Vk.getPhysicalDeviceQueueFamilyProperties(phyDevice, &count, queueProps);

    caps->maxComputeQueues = 0;
    caps->maxGraphicsQueues = 0;
    caps->maxCopyQueues = 0;

    for (uint32_t i = 0; i < count; i++) {
        if (queueProps[i].queueFlags & VK_QUEUE_COMPUTE_BIT) {
            caps->maxComputeQueues += queueProps[i].queueCount;
        }

        if (queueProps[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            caps->maxGraphicsQueues += queueProps[i].queueCount;
        }

        if (queueProps[i].queueFlags & VK_QUEUE_TRANSFER_BIT) {
            caps->maxCopyQueues += queueProps[i].queueCount;
        }
    }

    if (heapAllocated) {
        palFree(g_Vk.allocator, queueProps);
    }

    caps->maxColorAttachments = limits->maxColorAttachments;
    caps->maxUniformBufferSize = limits->maxUniformBufferRange;
    caps->maxStorageBufferSize = limits->maxStorageBufferRange;
    caps->maxPushConstantSize = limits->maxPushConstantsSize;

    caps->maxVertexLayouts = limits->maxVertexInputBindings;
    caps->maxVertexAttributes = limits->maxVertexInputAttributes;
    caps->maxTessellationPatchPoint = limits->maxTessellationPatchSize;

    viewportCaps->maxWidth = limits->maxViewportDimensions[0];
    viewportCaps->maxHeight = limits->maxViewportDimensions[1];
    viewportCaps->minBoundsRange = limits->viewportBoundsRange[0];
    viewportCaps->maxBoundsRange = limits->viewportBoundsRange[1];

    imageCaps->maxWidth = limits->maxImageDimension2D;
    imageCaps->maxHeight = limits->maxImageDimension2D;
    imageCaps->maxDepth = limits->maxImageDimension3D;
    imageCaps->maxArrayLayers = limits->maxImageArrayLayers;

    uint32_t a = imageCaps->maxWidth;
    uint32_t b = imageCaps->maxHeight;
    uint32_t c = imageCaps->maxDepth;

    uint32_t tmp = a > b ? a : b;
    uint32_t size = tmp > c ? tmp : c;
    uint32_t levels = 0;
    while (size > 0) {
        size = size / 2;
        levels++;
    }
    imageCaps->maxMipLevels = levels;

    resourceCaps->maxPerStageSampledImages = limits->maxPerStageDescriptorSampledImages;
    resourceCaps->maxPerSetSampledImages = limits->maxDescriptorSetSampledImages;
    resourceCaps->maxPerStageStorageImages = limits->maxPerStageDescriptorStorageImages;
    resourceCaps->maxPerSetStorageImages = limits->maxDescriptorSetStorageImages;

    resourceCaps->maxPerStageSamplers = limits->maxPerStageDescriptorSamplers;
    resourceCaps->maxPerSetSamplers = limits->maxDescriptorSetSamplers;
    resourceCaps->maxPerStageStorageBuffers = limits->maxPerStageDescriptorStorageBuffers;
    resourceCaps->maxPerSetStorageBuffers = limits->maxDescriptorSetStorageBuffers;

    resourceCaps->maxPerStageUniformBuffers = limits->maxPerStageDescriptorUniformBuffers;
    resourceCaps->maxPerSetUniformBuffers = limits->maxDescriptorSetUniformBuffers;

    tmp = accProps.maxPerStageDescriptorAccelerationStructures;
    resourceCaps->maxPerStageAccelerationStructure = tmp;
    resourceCaps->maxPerSetAccelerationStructure = accProps.maxDescriptorSetAccelerationStructures;
    resourceCaps->maxBoundSets = limits->maxBoundDescriptorSets;

    computeCaps->maxWorkGroupInvocations = limits->maxComputeWorkGroupInvocations;
    computeCaps->maxWorkGroupCount[0] = limits->maxComputeWorkGroupCount[0];
    computeCaps->maxWorkGroupCount[1] = limits->maxComputeWorkGroupCount[1];
    computeCaps->maxWorkGroupCount[2] = limits->maxComputeWorkGroupCount[2];
    computeCaps->maxWorkGroupSize[0] = limits->maxComputeWorkGroupSize[0];
    computeCaps->maxWorkGroupSize[1] = limits->maxComputeWorkGroupSize[1];
    computeCaps->maxWorkGroupSize[2] = limits->maxComputeWorkGroupSize[2];
}

PalAdapterFeatures PAL_CALL getAdapterFeaturesVk(PalAdapter* adapter)
{
    PalAdapterFeatures adapterFeatures = 0;
    uint32_t extensionCount = 0;
    VkPhysicalDeviceProperties props = {0};

    AdapterVk* adapterVk = (AdapterVk*)adapter;
    VkPhysicalDevice phyDevice = (VkPhysicalDevice)adapterVk->handle;

    g_Vk.getPhysicalDeviceProperties(phyDevice, &props);
    VkResult result = g_Vk.enumerateDeviceExtensionProperties(phyDevice, nullptr, &extensionCount, nullptr);
    if (result != VK_SUCCESS) {
        return 0;
    }

    VkExtensionProperties* extensionProps = nullptr;
    if (extensionCount > 0) {
        extensionProps = palAllocate(g_Vk.allocator, sizeof(VkExtensionProperties) * (size_t)extensionCount, 0);
        if (!extensionProps) {
            return 0;
        }

        g_Vk.enumerateDeviceExtensionProperties(phyDevice, nullptr, &extensionCount, extensionProps);
    }

    PalBool hasRayTracing = PAL_FALSE;
    PalBool hasAccelerationStructure = PAL_FALSE;
    PalBool hasMeshShader = PAL_FALSE;
    PalBool hasFragmentRateShading = PAL_FALSE;
    PalBool hasTimelineSemaphore = PAL_FALSE;
    PalBool hasDescriptorIndexing = PAL_FALSE;
    PalBool hasShaderFloat16 = PAL_FALSE;
    PalBool hasMultiView = PAL_FALSE;
    PalBool hasDynamicState = PAL_FALSE;
    PalBool hasDynamicState2 = PAL_FALSE;
    PalBool hasBufferDeviceAddress = PAL_FALSE;
    PalBool hasShaderParameters = PAL_FALSE;
    PalBool hasNullDescriptors = PAL_FALSE;
    PalBool hasRayQuery = PAL_FALSE;

    for (uint32_t i = 0; i < extensionCount; i++) {
        const char* extName = extensionProps[i].extensionName;
        if (strcmp(extName, "VK_KHR_ray_tracing_pipeline") == 0) {
            hasRayTracing = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_acceleration_structure") == 0) {
            hasAccelerationStructure = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_ray_query") == 0) {
            hasRayQuery = PAL_TRUE;

        } else if (strcmp(extName, "VK_EXT_mesh_shader") == 0) {
            hasMeshShader = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_fragment_shading_rate") == 0) {
            hasFragmentRateShading = PAL_TRUE;

        } else if (strcmp(extName, "VK_EXT_descriptor_indexing") == 0) {
            hasDescriptorIndexing = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_swapchain") == 0) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_SWAPCHAIN;

        } else if (strcmp(extName, "VK_KHR_shader_float16_int8") == 0) {
            hasShaderFloat16 = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_timeline_semaphore") == 0) {
            hasTimelineSemaphore = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_multiview") == 0) {
            hasMultiView = PAL_TRUE;

        } else if (strcmp(extName, "VK_EXT_extended_dynamic_state") == 0) {
            hasDynamicState = PAL_TRUE;

        } else if (strcmp(extName, "VK_EXT_extended_dynamic_state2") == 0) {
            hasDynamicState2 = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_depth_stencil_resolve") == 0) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE;

        } else if (strcmp(extName, "VK_KHR_draw_indirect_count") == 0) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT;

        } else if (strcmp(extName, "VK_KHR_draw_mesh_tasks_indirect_count") == 0) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH_COUNT;

        } else if (strcmp(extName, "VK_KHR_buffer_device_address") == 0) {
            hasBufferDeviceAddress = PAL_TRUE;

        } else if (strcmp(extName, "VK_KHR_shader_draw_parameters") == 0) {
            hasShaderParameters = PAL_TRUE;

        } else if (strcmp(extName, "VK_EXT_robustness2") == 0) {
            hasNullDescriptors = PAL_TRUE;
        }
    }

    if (extensionProps) {
        palFree(g_Vk.allocator, extensionProps);
    }

    if (hasRayTracing && hasAccelerationStructure) {
        VkPhysicalDeviceRayTracingPipelineFeaturesKHR ray = {0};
        VkPhysicalDeviceAccelerationStructureFeaturesKHR acc = {0};

        ray.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR;
        acc.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
        ray.pNext = &acc;

        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &ray;

        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (ray.rayTracingPipeline && acc.accelerationStructure) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_RAY_TRACING;
        }

        if (ray.rayTracingPipelineTraceRaysIndirect) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING;
        }
    }

    if (hasMeshShader) {
        VkPhysicalDeviceMeshShaderFeaturesEXT mesh = {0};
        mesh.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;

        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &mesh;

        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (mesh.meshShader && mesh.taskShader) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_MESH_SHADER;
            adapterFeatures |= PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH;
        }
    }

    if (hasFragmentRateShading) {
        VkPhysicalDeviceFragmentShadingRateFeaturesKHR frag = {0};
        frag.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR;

        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &frag;

        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (frag.pipelineFragmentShadingRate) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE;
        }

        if (frag.attachmentFragmentShadingRate) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE_ATTACHMENT;
        }
    }

    if (props.apiVersion >= VK_API_VERSION_1_2 || hasDescriptorIndexing) {
        VkPhysicalDeviceDescriptorIndexingFeaturesEXT desc = {0};
        desc.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES_EXT;

        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &desc;

        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (desc.runtimeDescriptorArray) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING;
        }
    }

    if (props.apiVersion >= VK_API_VERSION_1_2 || hasTimelineSemaphore) {
        VkPhysicalDeviceTimelineSemaphoreFeaturesKHR timeline = {0};
        timeline.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES_KHR;

        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &timeline;

        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (timeline.timelineSemaphore) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE;
        }
    }

    if (props.apiVersion >= VK_API_VERSION_1_2 || hasShaderFloat16) {
        VkPhysicalDeviceShaderFloat16Int8FeaturesKHR shader16 = {0};
        shader16.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES_KHR;

        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &shader16;

        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (shader16.shaderFloat16) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_SHADER_FLOAT16;
        }
    }

    if (props.apiVersion >= VK_API_VERSION_1_1 || hasMultiView) {
        VkPhysicalDeviceMultiviewFeaturesKHR multiView = {0};
        multiView.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES_KHR;

        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &multiView;

        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (multiView.multiview) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_MULTI_VIEW;
        }
    }

    if (props.apiVersion >= VK_API_VERSION_1_3 || hasDynamicState) {
        VkPhysicalDeviceExtendedDynamicStateFeaturesEXT dynState = {0};
        dynState.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT;

        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &dynState;

        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (dynState.extendedDynamicState) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE;
            adapterFeatures |= PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE;
            adapterFeatures |= PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY;
        }
    }

    if (props.apiVersion >= VK_API_VERSION_1_3 || hasDynamicState2) {
        VkPhysicalDeviceExtendedDynamicState2FeaturesEXT dynState2 = {0};
        dynState2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_2_FEATURES_EXT;

        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &dynState2;

        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (dynState2.extendedDynamicState2) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE;
            adapterFeatures |= PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE;
            adapterFeatures |= PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP;
        }
    }

    if (props.apiVersion >= VK_API_VERSION_1_2 || hasBufferDeviceAddress) {
        VkPhysicalDeviceBufferDeviceAddressFeaturesKHR bufferAddress = {0};
        bufferAddress.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_KHR;
        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &bufferAddress;
        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (bufferAddress.bufferDeviceAddress) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS;
        }
    }

    if (props.apiVersion >= VK_API_VERSION_1_2) {
        VkPhysicalDeviceVulkan12Features features12 = {0};
        features12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &features12;
        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (features12.drawIndirectCount) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT;
        }
    }

    if (props.apiVersion >= VK_API_VERSION_1_2 || hasShaderParameters) {
        VkPhysicalDeviceShaderDrawParametersFeatures drawParameters = {0};
        drawParameters.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DRAW_PARAMETERS_FEATURES;
        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &drawParameters;
        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (drawParameters.shaderDrawParameters) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_DISPATCH_BASE;
        }
    }

    if (hasNullDescriptors) {
        VkPhysicalDeviceRobustness2FeaturesEXT nullDescriptors = {0};
        nullDescriptors.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT;
        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &nullDescriptors;
        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (nullDescriptors.nullDescriptor) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_NULL_DESCRIPTORS;
        }
    }

    if (hasRayQuery) {
        VkPhysicalDeviceRayQueryFeaturesKHR query = {0};
        query.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
        VkPhysicalDeviceFeatures2 features = {0};
        features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features.pNext = &query;
        g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);
        if (query.rayQuery) {
            adapterFeatures |= PAL_ADAPTER_FEATURE_RAY_QUERY;
        }
    }

    VkPhysicalDeviceFeatures features = {0};
    g_Vk.getPhysicalDeviceFeatures(phyDevice, &features);
    if (features.multiViewport) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_MULTI_VIEWPORT;
    }

    if (features.samplerAnisotropy) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY;
    }

    if (features.sampleRateShading) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_SAMPLE_RATE_SHADING;
    }

    if (features.shaderFloat64) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_SHADER_FLOAT64;
    }

    if (features.shaderInt64) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_SHADER_INT64;
    }

    if (features.shaderInt16) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_SHADER_INT16;
    }

    if (features.geometryShader) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_GEOMETRY_SHADER;
    }

    if (features.tessellationShader) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_TESSELLATION_SHADER;
    }

    if (features.fillModeNonSolid) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_POLYGON_MODE_LINE;
    }

    if (features.imageCubeArray) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_IMAGE_VIEW_CUBE_ARRAY;
    }

    if (features.multiDrawIndirect) {
        adapterFeatures |= PAL_ADAPTER_FEATURE_INDIRECT_DRAW;
    }

    adapterFeatures |= PAL_ADAPTER_FEATURE_FENCE_RESET;
    adapterFeatures |= PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH;

    return adapterFeatures;
}

uint32_t PAL_CALL getHighestSupportedShaderTargetVk(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat)
{
    if (shaderFormat != PAL_SHADER_FORMAT_SPIRV) {
        return 0;
    }

    AdapterVk* adapterVk = (AdapterVk*)adapter;
    VkPhysicalDeviceProperties props = {0};
    g_Vk.getPhysicalDeviceProperties(adapterVk->handle, &props);

    if (props.apiVersion >= VK_API_VERSION_1_3) {
        return PAL_MAKE_SHADER_TARGET(1, 6);

    } else if (props.apiVersion >= VK_API_VERSION_1_2) {
        return PAL_MAKE_SHADER_TARGET(1, 5);

    } else if (props.apiVersion >= VK_API_VERSION_1_1) {
        return PAL_MAKE_SHADER_TARGET(1, 4);

    } else if (props.apiVersion >= VK_API_VERSION_1_0) {
        return PAL_MAKE_SHADER_TARGET(1, 2);
    }

    return 0;
}

uint64_t PAL_CALL getNativeHandleCapabilitiesVk(PalAdapter* adapter)
{
    (void)adapter;

    uint64_t supportedMask = (1ULL << PAL_NATIVE_HANDLE_TYPE_ADAPTER);

    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_DEVICE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_QUEUE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_COMMAND_POOL);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_COMMAND_BUFFER);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_BUFFER);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_IMAGE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_IMAGE_VIEW);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_SAMPLER);

    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_PIPELINE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_PIPELINE_LAYOUT);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_POOL);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET_LAYOUT);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_FENCE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_SEMAPHORE);

    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_SURFACE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_SWAPCHAIN);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_SHADER);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_ACCELERATION_STRUCTURE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_MEMORY);

    return supportedMask;
}

PalResult PAL_CALL getNativeHandleVk(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle)
{
    switch (type) {
    case PAL_NATIVE_HANDLE_TYPE_ADAPTER: {
        const AdapterVk* adapter = (const AdapterVk*)handle;
        *nativeHandle = (uint64_t)(uintptr_t)adapter->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_DEVICE: {
        const DeviceVk* device = (const DeviceVk*)handle;
        *nativeHandle = (uint64_t)(uintptr_t)device->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_QUEUE: {
        const QueueVk* queue = (const QueueVk*)handle;
        *nativeHandle = (uint64_t)(uintptr_t)queue->phyQueue->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_COMMAND_POOL: {
        const CommandPoolVk* pool = (const CommandPoolVk*)handle;
        *nativeHandle = (uint64_t)pool->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_COMMAND_BUFFER: {
        const CommandBufferVk* cmd = (const CommandBufferVk*)handle;
        *nativeHandle = (uint64_t)(uintptr_t)cmd->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_BUFFER: {
        const BufferVk* buffer = (const BufferVk*)handle;
        *nativeHandle = (uint64_t)buffer->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_IMAGE: {
        const ImageVk* image = (const ImageVk*)handle;
        *nativeHandle = (uint64_t)image->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_IMAGE_VIEW: {
        const ImageViewVk* view = (const ImageViewVk*)handle;
        *nativeHandle = (uint64_t)view->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_SAMPLER: {
        const SamplerVk* sampler = (const SamplerVk*)handle;
        *nativeHandle = (uint64_t)sampler->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_PIPELINE: {
        const PipelineVk* pipeline = (const PipelineVk*)handle;
        *nativeHandle = (uint64_t)pipeline->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_PIPELINE_LAYOUT: {
        const PipelineLayoutVk* layout = (const PipelineLayoutVk*)handle;
        *nativeHandle = (uint64_t)layout->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET: {
        const DescriptorSetVk* set = (const DescriptorSetVk*)handle;
        *nativeHandle = (uint64_t)set->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_POOL: {
        const DescriptorPoolVk* pool = (const DescriptorPoolVk*)handle;
        *nativeHandle = (uint64_t)pool->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET_LAYOUT: {
        const DescriptorSetLayoutVk* layout = (const DescriptorSetLayoutVk*)handle;
        *nativeHandle = (uint64_t)layout->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_FENCE: {
        const FenceVk* fence = (const FenceVk*)handle;
        *nativeHandle = (uint64_t)fence->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_SEMAPHORE: {
        const SemaphoreVk* semaphore = (const SemaphoreVk*)handle;
        *nativeHandle = (uint64_t)semaphore->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_SURFACE: {
        const SurfaceVk* surface = (const SurfaceVk*)handle;
        *nativeHandle = (uint64_t)surface->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_SWAPCHAIN: {
        const SwapchainVk* swapchain = (const SwapchainVk*)handle;
        *nativeHandle = (uint64_t)swapchain->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_SHADER: {
        const ShaderVk* shader = (const ShaderVk*)handle;
        *nativeHandle = (uint64_t)shader->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_ACCELERATION_STRUCTURE: {
        const AccelerationStructureVk* as = (const AccelerationStructureVk*)handle;
        *nativeHandle = (uint64_t)as->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_MEMORY: {
        const MemoryVk* memory = (const MemoryVk*)handle;
        *nativeHandle = (uint64_t)memory->handle;
        break;
    }

    default: {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    }

    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_VULKAN_BACKEND