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

#include "pal2/graphics/device.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

#define MAX_DEVICE_EXTENSIONS 32

typedef struct FeatureChain {
    VkPhysicalDeviceFeatures core;
    VkPhysicalDeviceTimelineSemaphoreFeaturesKHR timeline;
    VkPhysicalDeviceShaderFloat16Int8FeaturesKHR shader16;
    VkPhysicalDeviceMeshShaderFeaturesEXT mesh;
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR ray;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR acc;
    VkPhysicalDeviceRayQueryFeaturesKHR rayQuery;
    VkPhysicalDeviceFragmentShadingRateFeaturesKHR fsr;
    VkPhysicalDeviceDescriptorIndexingFeatures descIndex;
    VkPhysicalDeviceMultiviewFeatures multiView;
    VkPhysicalDeviceExtendedDynamicStateFeaturesEXT dynamicState;
    VkPhysicalDeviceExtendedDynamicState2FeaturesEXT dynamicState2;
    VkPhysicalDeviceBufferDeviceAddressFeaturesKHR bufferAddress;
    VkPhysicalDeviceDynamicRenderingFeaturesKHR dynamicRendering;
    VkPhysicalDeviceSynchronization2FeaturesKHR sync2;
    VkPhysicalDeviceShaderDrawParametersFeatures drawParameters;
    VkPhysicalDeviceRobustness2FeaturesEXT nullDescriptors;
    void* head;
} FeatureChain;

/* =========================================================================
 * Helper
 * ========================================================================= */

static inline PFN_vkVoidFunction loadProc(
    VkDevice device,
    const char* coreName,
    const char* extName)
{
    PFN_vkVoidFunction fn = g_Vk.getDeviceProcAddr(device, coreName);
    if (!fn && extName) {
        fn = g_Vk.getDeviceProcAddr(device, extName);
    }
    return fn;
}

static void loadFeatureProcs(
    PalAdapterFeatures features,
    DeviceVk* device)
{
    VkDevice handle = device->handle;

    // clang-format on

    if (features & PAL_ADAPTER_FEATURE_SWAPCHAIN) {
        device->acquireNextImage = (PFN_vkAcquireNextImageKHR)loadProc(handle, "vkAcquireNextImageKHR", nullptr);

        device->createSwapchain = (PFN_vkCreateSwapchainKHR)loadProc(handle, "vkCreateSwapchainKHR", nullptr);

        device->destroySwapchain = (PFN_vkDestroySwapchainKHR)loadProc(handle, "vkDestroySwapchainKHR", nullptr);

        device->getSwapchainImages = (PFN_vkGetSwapchainImagesKHR)loadProc(handle, "vkGetSwapchainImagesKHR", nullptr);

        device->queuePresent = (PFN_vkQueuePresentKHR)loadProc(handle, "vkQueuePresentKHR", nullptr);
    }

    if (features & PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE) {
        device->waitSemaphore = (PFN_vkWaitSemaphores)loadProc(handle, "vkWaitSemaphores", "vkWaitSemaphoresKHR");

        device->signalSemaphore = (PFN_vkSignalSemaphore)loadProc(handle, "vkSignalSemaphore", "vkSignalSemaphoreKHR");

        device->getSemaphoreValue = (PFN_vkGetSemaphoreCounterValue)
            loadProc(handle, "vkGetSemaphoreCounterValue", "vkGetSemaphoreCounterValueKHR");
    }

    if (features & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE) {
        device->cmdSetFragmentShadingRate = (PFN_vkCmdSetFragmentShadingRateKHR)
            loadProc(handle, "vkCmdSetFragmentShadingRateKHR", nullptr);
    }

    if (features & PAL_ADAPTER_FEATURE_MESH_SHADER) {
        device->cmdDrawMeshTask = (PFN_vkCmdDrawMeshTasksEXT)loadProc(handle, "vkCmdDrawMeshTasksEXT", nullptr);

        device->cmdDrawMeshTaskIndirect = (PFN_vkCmdDrawMeshTasksIndirectEXT)
            loadProc(handle, "vkCmdDrawMeshTasksIndirectEXT", nullptr);

        device->cmdDrawMeshTaskIndirectCount = (PFN_vkCmdDrawMeshTasksIndirectCountEXT)
            loadProc(handle, "vkCmdDrawMeshTasksIndirectCountEXT", nullptr);
    }

    device->limits.maxPayloadSize = 0;
    if (features & PAL_ADAPTER_FEATURE_RAY_TRACING) {
        device->limits.maxPayloadSize = 64;

        device->createAccelerationStructure = (PFN_vkCreateAccelerationStructureKHR)
            loadProc(handle, "vkCreateAccelerationStructureKHR", nullptr);

        device->destroyAccelerationStructure = (PFN_vkDestroyAccelerationStructureKHR)
            loadProc(handle, "vkDestroyAccelerationStructureKHR", nullptr);

        device->getAccelerationBuildsize = (PFN_vkGetAccelerationStructureBuildSizesKHR)
            loadProc(handle, "vkGetAccelerationStructureBuildSizesKHR", nullptr);

        device->cmdBuildAccelerationStructures = (PFN_vkCmdBuildAccelerationStructuresKHR)
            loadProc(handle, "vkCmdBuildAccelerationStructuresKHR", nullptr);

        device->getAccelerationDeviceAddress = (PFN_vkGetAccelerationStructureDeviceAddressKHR)
            loadProc(handle, "vkGetAccelerationStructureDeviceAddressKHR", nullptr);

        device->cmdTraceRays = (PFN_vkCmdTraceRaysKHR)loadProc(handle, "vkCmdTraceRaysKHR", nullptr);

        device->createRayTracingPipeline = (PFN_vkCreateRayTracingPipelinesKHR)
            loadProc(handle, "vkCreateRayTracingPipelinesKHR", nullptr);

        device->cmdTraceRaysIndirect = (PFN_vkCmdTraceRaysIndirectKHR)
            loadProc(handle, "vkCmdTraceRaysIndirectKHR", nullptr);

        device->getRayTracingShaderGroupHandles = (PFN_vkGetRayTracingShaderGroupHandlesKHR)
            loadProc(handle, "vkGetRayTracingShaderGroupHandlesKHR", nullptr);
    }

    if (features & PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS) {
        device->getBufferAddress = (PFN_vkGetBufferDeviceAddress)
            loadProc(handle, "vkGetBufferDeviceAddress", "vkGetBufferDeviceAddressKHR");
    }

    if (features & PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT) {
        device->cmdDrawIndirectCount = (PFN_vkCmdDrawIndirectCount)
            loadProc(handle, "vkCmdDrawIndirectCount", "vkCmdDrawIndirectCountKHR");

        device->cmdDrawIndexedIndirectCount = (PFN_vkCmdDrawIndexedIndirectCount)
            loadProc(handle, "vkCmdDrawIndexedIndirectCount", "vkCmdDrawIndexedIndirectCountKHR");
    }

    if (features & PAL_ADAPTER_FEATURE_DISPATCH_BASE) {
        device->cmdDispatchBase = (PFN_vkCmdDispatchBase)loadProc(handle, "vkCmdDispatchBase", "vkCmdDispatchBaseKHR");
    }

    device->cmdBeginRendering = (PFN_vkCmdBeginRendering)
        loadProc(handle, "vkCmdBeginRendering", "vkCmdBeginRenderingKHR");

    device->cmdEndRendering = (PFN_vkCmdEndRendering)loadProc(handle, "vkCmdEndRendering", "vkCmdEndRenderingKHR");

    device->cmdPipelineBarrier = (PFN_vkCmdPipelineBarrier2)
        loadProc(handle, "vkCmdPipelineBarrier2", "vkCmdPipelineBarrier2KHR");

    device->queueSubmit = (PFN_vkQueueSubmit2)loadProc(handle, "vkQueueSubmit2", "vkQueueSubmit2KHR");

    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE) {
        device->cmdSetCullMode = (PFN_vkCmdSetCullMode)loadProc(handle, "vkCmdSetCullMode", "vkCmdSetCullModeEXT");
    }

    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE) {
        device->cmdSetFrontFace = (PFN_vkCmdSetFrontFace)loadProc(handle, "vkCmdSetFrontFace", "vkCmdSetFrontFaceEXT");
    }

    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY) {
        device->cmdSetPrimitiveTopology = (PFN_vkCmdSetPrimitiveTopology)
            loadProc(handle, "vkCmdSetPrimitiveTopology", "vkCmdSetPrimitiveTopologyEXT");
    }

    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE) {
        device->cmdSetDepthTestEnable = (PFN_vkCmdSetDepthTestEnable)
            loadProc(handle, "vkCmdSetDepthTestEnable", "vkCmdSetDepthTestEnableEXT");
    }

    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE) {
        device->cmdSetDepthWriteEnable = (PFN_vkCmdSetDepthWriteEnable)
            loadProc(handle, "vkCmdSetDepthWriteEnable", "vkCmdSetDepthWriteEnableEXT");
    }

    if (features & PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP) {
        device->cmdSetStencilOp = (PFN_vkCmdSetStencilOp)loadProc(handle, "vkCmdSetStencilOp", "vkCmdSetStencilOpEXT");
    }

    // clang-format on
}

static inline void pushExtension(
    const char** extensions,
    uint32_t* count,
    const char* name)
{
    ASSERT(*count < MAX_DEVICE_EXTENSIONS, "Device extension overflow");
    extensions[(*count)++] = name;
}

static void fillDescriptorIndexingFeatures(
    VkPhysicalDeviceDescriptorIndexingFeatures* feature,
    VkPhysicalDevice phyDevice)
{
    VkPhysicalDeviceDescriptorIndexingFeatures desc = {0};
    desc.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;

    VkPhysicalDeviceFeatures2 features = {0};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = &desc;
    g_Vk.getPhysicalDeviceFeatures2(phyDevice, &features);

    feature->runtimeDescriptorArray = PAL_TRUE;
    feature->descriptorBindingPartiallyBound = desc.descriptorBindingPartiallyBound;
    feature->descriptorBindingUpdateUnusedWhilePending = desc.descriptorBindingUpdateUnusedWhilePending;
    feature->shaderSampledImageArrayNonUniformIndexing = desc.shaderSampledImageArrayNonUniformIndexing;
    feature->descriptorBindingSampledImageUpdateAfterBind = desc.descriptorBindingSampledImageUpdateAfterBind;
    feature->shaderStorageImageArrayNonUniformIndexing = desc.shaderStorageImageArrayNonUniformIndexing;
    feature->descriptorBindingStorageImageUpdateAfterBind = desc.descriptorBindingStorageImageUpdateAfterBind;
    feature->shaderStorageBufferArrayNonUniformIndexing = desc.shaderStorageBufferArrayNonUniformIndexing;
    feature->descriptorBindingStorageBufferUpdateAfterBind = desc.descriptorBindingStorageBufferUpdateAfterBind;
    feature->shaderUniformBufferArrayNonUniformIndexing = desc.shaderUniformBufferArrayNonUniformIndexing;
    feature->descriptorBindingUniformBufferUpdateAfterBind = desc.descriptorBindingUniformBufferUpdateAfterBind;
}

static void buildFeatureChain(
    VkPhysicalDevice phyDevice,
    uint32_t apiVersion,
    PalAdapterFeatures features,
    FeatureChain* chain,
    const char** extensions,
    uint32_t* extCount)
{
    memset(chain, 0, sizeof(FeatureChain));
    *extCount = 0;

    if (features & PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY) {
        chain->core.samplerAnisotropy = PAL_TRUE;
    }

    if (features & PAL_ADAPTER_FEATURE_SAMPLE_RATE_SHADING) {
        chain->core.sampleRateShading = PAL_TRUE;
    }

    if (features & PAL_ADAPTER_FEATURE_MULTI_VIEWPORT) {
        chain->core.multiViewport = PAL_TRUE;
    }

    if (features & PAL_ADAPTER_FEATURE_TESSELLATION_SHADER) {
        chain->core.tessellationShader = PAL_TRUE;
    }

    if (features & PAL_ADAPTER_FEATURE_GEOMETRY_SHADER) {
        chain->core.geometryShader = PAL_TRUE;
    }

    if (features & PAL_ADAPTER_FEATURE_SHADER_INT16) {
        chain->core.shaderInt16 = PAL_TRUE;
    }

    if (features & PAL_ADAPTER_FEATURE_SHADER_INT64) {
        chain->core.shaderInt64 = PAL_TRUE;
    }

    if (features & PAL_ADAPTER_FEATURE_SHADER_FLOAT64) {
        chain->core.shaderFloat64 = PAL_TRUE;
    }

    if (features & PAL_ADAPTER_FEATURE_POLYGON_MODE_LINE) {
        chain->core.fillModeNonSolid = PAL_TRUE;
    }

    if (features & PAL_ADAPTER_FEATURE_INDIRECT_DRAW) {
        chain->core.multiDrawIndirect = PAL_TRUE;
    }

    void* next = nullptr;

    if (apiVersion < VK_API_VERSION_1_3) {
        if (apiVersion < VK_API_VERSION_1_2) {
            pushExtension(extensions, extCount, "VK_KHR_create_renderpass2");
            pushExtension(extensions, extCount, "VK_KHR_depth_stencil_resolve");
        }

        pushExtension(extensions, extCount, "VK_KHR_dynamic_rendering");
        pushExtension(extensions, extCount, "VK_KHR_synchronization2");
    }

    chain->dynamicRendering.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR;
    chain->dynamicRendering.dynamicRendering = PAL_TRUE;
    chain->dynamicRendering.pNext = next;
    next = &chain->dynamicRendering;

    chain->sync2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES_KHR;
    chain->sync2.synchronization2 = PAL_TRUE;
    chain->sync2.pNext = next;
    next = &chain->sync2;

    if (features & PAL_ADAPTER_FEATURE_SWAPCHAIN) {
        pushExtension(extensions, extCount, "VK_KHR_swapchain");
    }

    if ((features & PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE) && apiVersion >= VK_API_VERSION_1_2 &&
        apiVersion < VK_API_VERSION_1_3) {
        pushExtension(extensions, extCount, "VK_KHR_depth_stencil_resolve");
    }

    if (features & PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE) {
        if (apiVersion < VK_API_VERSION_1_2) {
            pushExtension(extensions, extCount, "VK_KHR_timeline_semaphore");
        }
        chain->timeline.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES_KHR;
        chain->timeline.timelineSemaphore = PAL_TRUE;
        chain->timeline.pNext = next;
        next = &chain->timeline;
    }

    if (features & PAL_ADAPTER_FEATURE_SHADER_FLOAT16) {
        if (apiVersion < VK_API_VERSION_1_2) {
            pushExtension(extensions, extCount, "VK_KHR_shader_float16_int8");
        }
        chain->shader16.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES_KHR;
        chain->shader16.shaderFloat16 = PAL_TRUE;
        chain->shader16.pNext = next;
        next = &chain->shader16;
    }

    if (features & PAL_ADAPTER_FEATURE_RAY_TRACING) {
        if (apiVersion < VK_API_VERSION_1_2) {
            pushExtension(extensions, extCount, "VK_KHR_spirv_1_4");
            pushExtension(extensions, extCount, "VK_KHR_shader_float_controls");
        }

        pushExtension(extensions, extCount, "VK_KHR_ray_tracing_pipeline");
        pushExtension(extensions, extCount, "VK_KHR_acceleration_structure");
        pushExtension(extensions, extCount, "VK_KHR_deferred_host_operations");

        chain->ray.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR;
        chain->ray.rayTracingPipeline = PAL_TRUE;
        chain->ray.pNext = next;

        chain->acc.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
        chain->acc.accelerationStructure = PAL_TRUE;
        chain->acc.pNext = &chain->ray;
        next = &chain->acc;
    }

    if (features & PAL_ADAPTER_FEATURE_RAY_QUERY) {
        pushExtension(extensions, extCount, "VK_KHR_ray_query");
        chain->rayQuery.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
        chain->rayQuery.rayQuery = PAL_TRUE;
        chain->rayQuery.pNext = next;
        next = &chain->rayQuery;
    }

    if (features & PAL_ADAPTER_FEATURE_MESH_SHADER) {
        pushExtension(extensions, extCount, "VK_EXT_mesh_shader");
        chain->mesh.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;
        chain->mesh.meshShader = PAL_TRUE;
        chain->mesh.taskShader = PAL_TRUE;
        chain->core.geometryShader = PAL_TRUE;

        if (features & PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH_COUNT) {
            pushExtension(extensions, extCount, "VK_KHR_draw_mesh_tasks_indirect_count");
        }

        chain->mesh.pNext = next;
        next = &chain->mesh;
    }

    if (features & PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT) {
        if (apiVersion < VK_API_VERSION_1_2) {
            pushExtension(extensions, extCount, "VK_KHR_draw_indirect_count");
        }
    }

    if ((features & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE) ||
        (features & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE_ATTACHMENT)) {
        pushExtension(extensions, extCount, "VK_KHR_fragment_shading_rate");
        chain->fsr.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR;
        chain->fsr.pipelineFragmentShadingRate = PAL_TRUE;

        if (features & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE_ATTACHMENT) {
            chain->fsr.attachmentFragmentShadingRate = PAL_TRUE;
        }

        chain->fsr.pNext = next;
        next = &chain->fsr;
    }

    if (features & PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING) {
        if (apiVersion < VK_API_VERSION_1_2) {
            pushExtension(extensions, extCount, "VK_EXT_descriptor_indexing");
        }

        chain->descIndex.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
        fillDescriptorIndexingFeatures(&chain->descIndex, phyDevice);
        chain->descIndex.pNext = next;
        next = &chain->descIndex;
    }

    if (features & PAL_ADAPTER_FEATURE_MULTI_VIEW) {
        if (apiVersion < VK_API_VERSION_1_2) {
            pushExtension(extensions, extCount, "VK_KHR_multiview");
        }

        chain->multiView.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES;
        chain->multiView.multiview = PAL_TRUE;
        chain->multiView.pNext = next;
        next = &chain->multiView;
    }

    if ((features & PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE) || (features & PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE) ||
        (features & PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY)) {
        if (apiVersion < VK_API_VERSION_1_3) {
            pushExtension(extensions, extCount, "VK_EXT_extended_dynamic_state");
        }

        chain->dynamicState.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT;
        chain->dynamicState.extendedDynamicState = PAL_TRUE;
        chain->dynamicState.pNext = next;
        next = &chain->dynamicState;
    }

    if ((features & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE) ||
        (features & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE) ||
        (features & PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP)) {
        if (apiVersion < VK_API_VERSION_1_3) {
            pushExtension(extensions, extCount, "VK_EXT_extended_dynamic_state2");
        }

        chain->dynamicState2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_2_FEATURES_EXT;
        chain->dynamicState2.extendedDynamicState2 = PAL_TRUE;
        chain->dynamicState2.pNext = next;
        next = &chain->dynamicState2;
    }

    if (features & PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS) {
        if (apiVersion < VK_API_VERSION_1_2) {
            pushExtension(extensions, extCount, "VK_KHR_buffer_device_address");
        }

        chain->bufferAddress.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_KHR;
        chain->bufferAddress.bufferDeviceAddress = PAL_TRUE;
        chain->bufferAddress.pNext = next;
        next = &chain->bufferAddress;
    }

    if (features & PAL_ADAPTER_FEATURE_DISPATCH_BASE) {
        if (apiVersion < VK_API_VERSION_1_2) {
            pushExtension(extensions, extCount, "VK_KHR_shader_draw_parameters");
        }

        chain->drawParameters.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DRAW_PARAMETERS_FEATURES;
        chain->drawParameters.shaderDrawParameters = PAL_TRUE;
        chain->drawParameters.pNext = next;
        next = &chain->drawParameters;
    }

    if (features & PAL_ADAPTER_FEATURE_NULL_DESCRIPTORS) {
        pushExtension(extensions, extCount, "VK_EXT_robustness2");

        chain->nullDescriptors.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT;
        chain->nullDescriptors.nullDescriptor = PAL_TRUE;
        chain->nullDescriptors.pNext = next;
        next = &chain->nullDescriptors;
    }

    chain->head = next;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createDeviceVk(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** device)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    uint32_t phyQueueCount = 0;
    uint32_t queueFamilyCount = 0;
    VkPhysicalDeviceProperties props = {0};
    AdapterVk* adapterVk = (AdapterVk*)adapter;
    VkPhysicalDevice phyDevice = (VkPhysicalDevice)adapterVk->handle;

    PalAdapterFeatures supportedFeatures = getAdapterFeaturesVk(adapter);
    if ((features & supportedFeatures) != features) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    g_Vk.getPhysicalDeviceProperties(phyDevice, &props);
    g_Vk.getPhysicalDeviceQueueFamilyProperties(phyDevice, &queueFamilyCount, nullptr);

    size_t queueFamilySize = sizeof(VkQueueFamilyProperties) * (size_t)queueFamilyCount;
    size_t queueCreateInfosSize = sizeof(VkDeviceQueueCreateInfo) * (size_t)queueFamilyCount;

    VkQueueFamilyProperties* queueFamilyProps = palAllocate(g_Vk.allocator, queueFamilySize, 0);
    VkDeviceQueueCreateInfo* queueCreateInfos = palAllocate(g_Vk.allocator, queueCreateInfosSize, 0);
    DeviceVk* deviceVk = palAllocate(g_Vk.allocator, sizeof(DeviceVk), 0);
    float* queuePriorities = nullptr;

    if (!queueFamilyProps || !queueCreateInfos || !deviceVk) {
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    memset(deviceVk, 0, sizeof(DeviceVk));
    deviceVk->phyDevice = phyDevice;
    g_Vk.getPhysicalDeviceQueueFamilyProperties(phyDevice, &queueFamilyCount, queueFamilyProps);

    uint32_t maxQueuesInFamily = 0;
    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        if (queueFamilyProps[i].queueCount > maxQueuesInFamily) {
            maxQueuesInFamily = queueFamilyProps[i].queueCount;
        }
        phyQueueCount += queueFamilyProps[i].queueCount;
    }

    queuePriorities = palAllocate(g_Vk.allocator, sizeof(float) * (size_t)maxQueuesInFamily, 0);
    deviceVk->phyQueues = palAllocate(g_Vk.allocator, sizeof(PhysicalQueue) * (size_t)phyQueueCount, 0);
    if (!queuePriorities || !deviceVk->phyQueues) {
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    for (uint32_t i = 0; i < maxQueuesInFamily; i++) {
        queuePriorities[i] = 1.0f;
    }

    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        queueCreateInfos[i].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfos[i].pNext = nullptr;
        queueCreateInfos[i].pQueuePriorities = queuePriorities;
        queueCreateInfos[i].queueFamilyIndex = i;
        queueCreateInfos[i].queueCount = queueFamilyProps[i].queueCount;
        queueCreateInfos[i].flags = 0;
    }

    uint32_t extCount = 0;
    const char* extensions[MAX_DEVICE_EXTENSIONS] = {0};
    FeatureChain featureChain;
    buildFeatureChain(phyDevice, props.apiVersion, features, &featureChain, extensions, &extCount);

    VkDeviceCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pEnabledFeatures = &featureChain.core;
    createInfo.enabledExtensionCount = extCount;
    createInfo.ppEnabledExtensionNames = extensions;
    createInfo.pQueueCreateInfos = queueCreateInfos;
    createInfo.queueCreateInfoCount = queueFamilyCount;
    createInfo.pNext = featureChain.head;

    VkResult result = g_Vk.createDevice(phyDevice, &createInfo, &g_Vk.allocatorVk, &deviceVk->handle);
    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    deviceVk->phyQueueIndex = 0;
    deviceVk->queueFamilyCount = queueFamilyCount;
    deviceVk->phyQueueCount = phyQueueCount;

    uint32_t phyQueueIdx = 0;
    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        VkQueueFamilyProperties* data = &queueFamilyProps[i];
        for (uint32_t j = 0; j < data->queueCount; j++) {
            PhysicalQueue* queue = &deviceVk->phyQueues[phyQueueIdx++];
            g_Vk.getDeviceQueue(deviceVk->handle, i, j, &queue->handle);
            queue->usages = data->queueFlags;
            queue->usedUsages = 0;
            queue->familyIndex = i;
            queue->phyDevice = phyDevice;
        }
    }

    VkPhysicalDeviceMemoryProperties memProps = {0};
    g_Vk.getPhysicalDeviceMemoryProperties(phyDevice, &memProps);

    memset(deviceVk->memoryClassMask, 0, sizeof(deviceVk->memoryClassMask));
    for (uint32_t i = 0; i < memProps.memoryTypeCount; i++) {
        VkMemoryPropertyFlags flags = memProps.memoryTypes[i].propertyFlags;
        uint32_t bit = (1u << i);

        if ((flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) && !(flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) {
            deviceVk->memoryClassMask[PAL_MEMORY_TYPE_GPU_ONLY] |= bit;
        }
        if ((flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) && (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
            deviceVk->memoryClassMask[PAL_MEMORY_TYPE_CPU_UPLOAD] |= bit;
        }
        if ((flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) && (flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT)) {
            deviceVk->memoryClassMask[PAL_MEMORY_TYPE_CPU_READBACK] |= bit;
        }
    }

    // HACK: most CPU drivers dont have a vram so we set the vram to system memory
    if (deviceVk->memoryClassMask[PAL_MEMORY_TYPE_GPU_ONLY] == 0) {
        deviceVk->memoryClassMask[PAL_MEMORY_TYPE_GPU_ONLY] = deviceVk->memoryClassMask[PAL_MEMORY_TYPE_CPU_UPLOAD];
    }

    deviceVk->shaderStages |= VK_SHADER_STAGE_VERTEX_BIT;
    deviceVk->shaderStages |= VK_SHADER_STAGE_FRAGMENT_BIT;
    deviceVk->shaderStages |= VK_SHADER_STAGE_COMPUTE_BIT;

    if (features & PAL_ADAPTER_FEATURE_GEOMETRY_SHADER) {
        deviceVk->shaderStages |= VK_SHADER_STAGE_GEOMETRY_BIT;
    }

    if (features & PAL_ADAPTER_FEATURE_TESSELLATION_SHADER) {
        deviceVk->shaderStages |= VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT;
        deviceVk->shaderStages |= VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
    }

    if (features & PAL_ADAPTER_FEATURE_MESH_SHADER) {
        deviceVk->shaderStages |= VK_SHADER_STAGE_TASK_BIT_EXT;
        deviceVk->shaderStages |= VK_SHADER_STAGE_MESH_BIT_EXT;
    }

    if (features & PAL_ADAPTER_FEATURE_RAY_TRACING) {
        deviceVk->shaderStages |= VK_SHADER_STAGE_RAYGEN_BIT_KHR;
        deviceVk->shaderStages |= VK_SHADER_STAGE_ANY_HIT_BIT_KHR;
        deviceVk->shaderStages |= VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;
        deviceVk->shaderStages |= VK_SHADER_STAGE_MISS_BIT_KHR;
        deviceVk->shaderStages |= VK_SHADER_STAGE_INTERSECTION_BIT_KHR;
        deviceVk->shaderStages |= VK_SHADER_STAGE_CALLABLE_BIT_KHR;
    }

    loadFeatureProcs(features, deviceVk);

    palFree(g_Vk.allocator, queuePriorities);
    palFree(g_Vk.allocator, queueFamilyProps);
    palFree(g_Vk.allocator, queueCreateInfos);

    deviceVk->features = features;
    *device = (PalDevice*)deviceVk;

    return PAL_RESULT_SUCCESS;

cleanup:
    if (queuePriorities) {
        palFree(g_Vk.allocator, queuePriorities);
    }

    if (queueFamilyProps) {
        palFree(g_Vk.allocator, queueFamilyProps);
    }

    if (queueCreateInfos) {
        palFree(g_Vk.allocator, queueCreateInfos);
    }

    if (deviceVk) {
        if (deviceVk->phyQueues) {
            palFree(g_Vk.allocator, deviceVk->phyQueues);
        }
        palFree(g_Vk.allocator, deviceVk);
    }

    return palResult;
}

void PAL_CALL destroyDeviceVk(PalDevice* device)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    g_Vk.destroyDevice(deviceVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, deviceVk->phyQueues);
    palFree(g_Vk.allocator, deviceVk);
}

uint32_t PAL_CALL getDeviceLostReasonVk(PalDevice* device)
{
    (void)device;

    return 0;
}

#endif // PAL_HAS_VULKAN_BACKEND