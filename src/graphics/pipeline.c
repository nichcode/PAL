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

#include "pal2/graphics/pipeline.h"
#include "platform.h"

PalResult PAL_CALL palCreatePipelineLayout(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** layout)
{
    if (!device || !info || !layout) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->descriptorSetLayoutCount > 0 && !info->descriptorSetLayouts) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalPipelineLayout* backendLayout = nullptr;
    result = device->backend->vtbl1->createPipelineLayout(device, info, &backendLayout);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendLayout->backend = device->backend;
    *layout = backendLayout;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyPipelineLayout(PalPipelineLayout* layout)
{
    if (!layout) {
        return;
    }

    layout->backend->vtbl1->destroyPipelineLayout(layout);
}

PalResult PAL_CALL palCreateGraphicsPipeline(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    if (!device || !info || !pipeline) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!info->pipelineLayout || !info->renderingLayout || info->shaderCount == 0 || info->shaderCount > 7) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!info->shaders || info->topology >= PAL_PRIMITIVE_TOPOLOGY_COUNT || info->indexType >= PAL_INDEX_TYPE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalPipeline* backendPipeline = nullptr;
    result = device->backend->vtbl1->createGraphicsPipeline(device, info, &backendPipeline);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendPipeline->backend = device->backend;
    *pipeline = backendPipeline;

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL palCreateComputePipeline(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    if (!device || !info || !info->pipelineLayout || !info->computeShader || !pipeline) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalPipeline* backendPipeline = nullptr;
    result = device->backend->vtbl1->createComputePipeline(device, info, &backendPipeline);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendPipeline->backend = device->backend;
    *pipeline = backendPipeline;

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL palCreateRayTracingPipeline(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    if (!device || !info || !pipeline) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!info->pipelineLayout || info->shaderCount == 0 || !info->shaders) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->shaderGroupCount == 0 || !info->shaderGroups) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!device->backend->vtbl1->createRayTracingPipeline) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalPipeline* backendPipeline = nullptr;
    result = device->backend->vtbl1->createRayTracingPipeline(device, info, &backendPipeline);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendPipeline->backend = device->backend;
    *pipeline = backendPipeline;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyPipeline(PalPipeline* pipeline)
{
    if (!pipeline) {
        return;
    }

    pipeline->backend->vtbl1->destroyPipeline(pipeline);
}

void PAL_CALL palQueryMultiViewCapabilities(
    PalDevice* device,
    PalMultiViewCapabilities* caps)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(caps != nullptr, "caps parameter is nullptr");

    device->backend->vtbl1->queryMultiViewCapabilities(device, caps);
}

void PAL_CALL palQueryMultiViewportCapabilities(
    PalDevice* device,
    PalMultiViewportCapabilities* caps)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(caps != nullptr, "caps parameter is nullptr");

    device->backend->vtbl1->queryMultiViewportCapabilities(device, caps);
}

void PAL_CALL palQueryRayTracingCapabilities(
    PalDevice* device,
    PalRayTracingCapabilities* caps)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(caps != nullptr, "caps parameter is nullptr");

    device->backend->vtbl1->queryRayTracingCapabilities(device, caps);
}

void PAL_CALL palQueryDepthStencilCapabilities(
    PalDevice* device,
    PalDepthStencilCapabilities* caps)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(caps != nullptr, "caps parameter is nullptr");

    device->backend->vtbl1->queryDepthStencilCapabilities(device, caps);
}

void PAL_CALL palQueryFragmentShadingRateCapabilities(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(caps != nullptr, "caps parameter is nullptr");

    device->backend->vtbl1->queryFragmentShadingRateCapabilities(device, caps);
}