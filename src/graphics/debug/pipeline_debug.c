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

#include "debug_helper.h"
#include "pal2/graphics/pipeline.h"
#include <string.h>

PalResult PAL_CALL createPipelineLayoutDebug(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** layout)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    PipelineLayoutDebug* layoutDebug = palAllocate(g_Debug.allocator, sizeof(PipelineLayoutDebug), 0);
    if (!layoutDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    DescriptorSetLayoutDebug** setLayoutsCopy = nullptr;
    PalDescriptorSetLayout** baseSetLayouts = nullptr;
    if (info->descriptorSetLayoutCount > 0) {
        size_t bytes = sizeof(void*) * info->descriptorSetLayoutCount;
        setLayoutsCopy = palAllocate(g_Debug.allocator, bytes, 0);
        baseSetLayouts = palAllocate(g_Debug.allocator, bytes, 0);
        if (!setLayoutsCopy || !baseSetLayouts) {
            palFree(g_Debug.allocator, setLayoutsCopy);
            palFree(g_Debug.allocator, baseSetLayouts);
            palFree(g_Debug.allocator, layoutDebug);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
        }

        for (uint32_t i = 0; i < info->descriptorSetLayoutCount; i++) {
            DescriptorSetLayoutDebug* setLayoutDebug = (DescriptorSetLayoutDebug*)info->descriptorSetLayouts[i];
            setLayoutsCopy[i] = setLayoutDebug;
            baseSetLayouts[i] = setLayoutDebug ? setLayoutDebug->base : nullptr;
        }
    }

    PalPipelineLayoutCreateInfo unwrappedInfo = *info;
    unwrappedInfo.descriptorSetLayouts = baseSetLayouts;

    PalPipelineLayout* baseLayout = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createPipelineLayout(
        deviceDebug->base,
        &unwrappedInfo,
        &baseLayout);
        
    palFree(g_Debug.allocator, baseSetLayouts);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, setLayoutsCopy);
        palFree(g_Debug.allocator, layoutDebug);
        return result;
    }

    layoutDebug->backend = &g_DebugBackend;
    layoutDebug->adapter = deviceDebug->adapter;
    layoutDebug->base = baseLayout;
    layoutDebug->device = deviceDebug;
    layoutDebug->setLayouts = setLayoutsCopy;
    layoutDebug->setLayoutCount = info->descriptorSetLayoutCount;
    layoutDebug->pushConstantInfo = info->pushConstantInfo;
    layoutDebug->usePushConstant = info->usePushConstant;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *layout = (PalPipelineLayout*)layoutDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyPipelineLayoutDebug(PalPipelineLayout* layout)
{
    PipelineLayoutDebug* layoutDebug = (PipelineLayoutDebug*)layout;
    DeviceDebug* deviceDebug = layoutDebug->device;

    deviceDebug->base->backend->vtbl1->destroyPipelineLayout(layoutDebug->base);

    palFree(g_Debug.allocator, layoutDebug->setLayouts);
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, layoutDebug);
}

PalResult PAL_CALL createGraphicsPipelineDebug(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalAdapterFeatures features = deviceDebug->enabledFeatures;

    if (info->rasterizerState &&
        info->rasterizerState->polygonMode == PAL_POLYGON_MODE_LINE &&
        !(features & PAL_ADAPTER_FEATURE_POLYGON_MODE_LINE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_GFX_PIPELINE_POLYGON_LINE_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->multisampleState &&
        info->multisampleState->enableSampleShading &&
        !(features & PAL_ADAPTER_FEATURE_SAMPLE_RATE_SHADING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_GFX_PIPELINE_SAMPLE_SHADING_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->renderingLayout->viewCount > 1 &&
        !(features & PAL_ADAPTER_FEATURE_MULTI_VIEW)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_GFX_PIPELINE_MULTIVIEW_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->fragmentShadingRateState != nullptr &&
        !(features & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_GFX_PIPELINE_FSR_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PipelineDebug* pipelineDebug = palAllocate(g_Debug.allocator, sizeof(PipelineDebug), 0);
    if (!pipelineDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalShader** baseShaders = palAllocate(g_Debug.allocator, sizeof(PalShader*) * info->shaderCount, 0);
    if (!baseShaders) {
        palFree(g_Debug.allocator, pipelineDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderDebug* shaderDebug = (ShaderDebug*)info->shaders[i];
        baseShaders[i] = shaderDebug ? shaderDebug->base : nullptr;
    }

    PipelineLayoutDebug* layoutDebug = (PipelineLayoutDebug*)info->pipelineLayout;
    PalGraphicsPipelineCreateInfo unwrappedInfo = *info;
    unwrappedInfo.pipelineLayout = layoutDebug->base;
    unwrappedInfo.shaders = baseShaders;

    PalPipeline* basePipeline = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createGraphicsPipeline(
        deviceDebug->base,
        &unwrappedInfo,
        &basePipeline);

    palFree(g_Debug.allocator, baseShaders);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, pipelineDebug);
        return result;
    }

    pipelineDebug->backend = &g_DebugBackend;
    pipelineDebug->adapter = deviceDebug->adapter;
    pipelineDebug->base = basePipeline;
    pipelineDebug->device = deviceDebug;
    pipelineDebug->layout = layoutDebug;
    pipelineDebug->bindPoint = PIPELINE_BIND_POINT_GRAPHICS;
    pipelineDebug->shaderGroupCount = 0;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *pipeline = (PalPipeline*)pipelineDebug;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL createComputePipelineDebug(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    PipelineDebug* pipelineDebug = palAllocate(g_Debug.allocator, sizeof(PipelineDebug), 0);
    if (!pipelineDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PipelineLayoutDebug* layoutDebug = (PipelineLayoutDebug*)info->pipelineLayout;
    ShaderDebug* shaderDebug = (ShaderDebug*)info->computeShader;

    PalComputePipelineCreateInfo unwrappedInfo = *info;
    unwrappedInfo.pipelineLayout = layoutDebug->base;
    unwrappedInfo.computeShader = shaderDebug->base;

    PalPipeline* basePipeline = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createComputePipeline(
        deviceDebug->base,
        &unwrappedInfo,
        &basePipeline);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, pipelineDebug);
        return result;
    }

    pipelineDebug->backend = &g_DebugBackend;
    pipelineDebug->adapter = deviceDebug->adapter;
    pipelineDebug->base = basePipeline;
    pipelineDebug->device = deviceDebug;
    pipelineDebug->layout = layoutDebug;
    pipelineDebug->bindPoint = PIPELINE_BIND_POINT_COMPUTE;
    pipelineDebug->shaderGroupCount = 0;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *pipeline = (PalPipeline*)pipelineDebug;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL createRayTracingPipelineDebug(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_RT_PIPELINE_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PipelineDebug* pipelineDebug = palAllocate(g_Debug.allocator, sizeof(PipelineDebug), 0);
    if (!pipelineDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalShader** baseShaders = palAllocate(g_Debug.allocator, sizeof(PalShader*) * info->shaderCount, 0);
    if (!baseShaders) {
        palFree(g_Debug.allocator, pipelineDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderDebug* shaderDebug = (ShaderDebug*)info->shaders[i];
        baseShaders[i] = shaderDebug ? shaderDebug->base : nullptr;
    }

    PipelineLayoutDebug* layoutDebug = (PipelineLayoutDebug*)info->pipelineLayout;
    PalRayTracingPipelineCreateInfo unwrappedInfo = *info;
    unwrappedInfo.pipelineLayout = layoutDebug->base;
    unwrappedInfo.shaders = baseShaders;

    PalPipeline* basePipeline = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createRayTracingPipeline(
        deviceDebug->base,
        &unwrappedInfo,
        &basePipeline);

    palFree(g_Debug.allocator, baseShaders);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, pipelineDebug);
        return result;
    }

    pipelineDebug->backend = &g_DebugBackend;
    pipelineDebug->adapter = deviceDebug->adapter;
    pipelineDebug->base = basePipeline;
    pipelineDebug->device = deviceDebug;
    pipelineDebug->layout = layoutDebug;
    pipelineDebug->bindPoint = PIPELINE_BIND_POINT_RAY_TRACING;
    pipelineDebug->shaderGroupCount = info->shaderGroupCount;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *pipeline = (PalPipeline*)pipelineDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyPipelineDebug(PalPipeline* pipeline)
{
    PipelineDebug* pipelineDebug = (PipelineDebug*)pipeline;
    DeviceDebug* deviceDebug = pipelineDebug->device;

    deviceDebug->base->backend->vtbl1->destroyPipeline(pipelineDebug->base);

    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, pipelineDebug);
}

void PAL_CALL queryMultiViewCapabilitiesDebug(
    PalDevice* device,
    PalMultiViewCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_MULTI_VIEW)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUERY_MULTIVIEW_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->queryMultiViewCapabilities(deviceDebug->base, caps);
}

void PAL_CALL queryMultiViewportCapabilitiesDebug(
    PalDevice* device,
    PalMultiViewportCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_MULTI_VIEWPORT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUERY_MULTIVIEWPORT_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->queryMultiViewportCapabilities(deviceDebug->base, caps);
}

void PAL_CALL queryRayTracingCapabilitiesDebug(
    PalDevice* device,
    PalRayTracingCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUERY_RT_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->queryRayTracingCapabilities(deviceDebug->base, caps);
}

void PAL_CALL queryDepthStencilCapabilitiesDebug(
    PalDevice* device,
    PalDepthStencilCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUERY_DEPTH_STENCIL_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->queryDepthStencilCapabilities(deviceDebug->base, caps);
}

void PAL_CALL queryFragmentShadingRateCapabilitiesDebug(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUERY_FSR_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->queryFragmentShadingRateCapabilities(deviceDebug->base, caps);
}