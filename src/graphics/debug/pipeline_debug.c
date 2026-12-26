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

/* =========================================================================
 * Helper
 * ========================================================================= */

static uint32_t getRayTracingGroupOrderRank(
    const PalRayTracingPipelineCreateInfo* info,
    const PalRayTracingShaderGroupCreateInfo* group)
{
    switch (group->type) {
    case PAL_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL: {
        if (group->generalShaderIndex != PAL_UNUSED_SHADER_INDEX && group->generalShaderIndex < info->shaderCount) {
            const ShaderDebug* shader = (const ShaderDebug*)info->shaders[group->generalShaderIndex];

            if (group->generalShaderEntryIndex < shader->entryCount &&
                shader->entries[group->generalShaderEntryIndex].stage == PAL_SHADER_STAGE_CALLABLE) {
                return 2;
            }
        }
        return 0;
    }

    case PAL_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT:
    case PAL_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT: {
        return 1;
    }

    default:
        return 3;
    }
}

static PalBool validateShaderEntryReflection(
    DeviceDebug* deviceDebug,
    const PipelineLayoutDebug* layoutDebug,
    const ShaderDebug* shaderDebug,
    PipelineBindPoint bindPoint,
    uint32_t entryIndex)
{
    if (!shaderDebug->hasReflections || !shaderDebug->hasReflections[entryIndex]) {
        return PAL_TRUE;
    }

    DebugVuid VuidBindingOutOfRange = DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_SHADER_DESCRIPTOR_BINDING_OUT_OF_RANGE;
    DebugVuid VuidCountMismatch = DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_SHADER_DESCRIPTOR_COUNT_MISMATCH;
    DebugVuid VuidSetOutOfRange = DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_SHADER_DESCRIPTOR_SET_OUT_OF_RANGE;
    DebugVuid VuidTypeMismatch = DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_SHADER_DESCRIPTOR_TYPE_MISMATCH;
    DebugVuid VuidConstantMismatch = DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_SHADER_PUSH_CONSTANT_MISMATCH;

    if (bindPoint == PIPELINE_BIND_POINT_COMPUTE) {
        VuidBindingOutOfRange = DEBUG_VUID_CREATE_COMPUTE_PIPELINE_SHADER_DESCRIPTOR_BINDING_OUT_OF_RANGE;
        VuidCountMismatch = DEBUG_VUID_CREATE_COMPUTE_PIPELINE_SHADER_DESCRIPTOR_COUNT_MISMATCH;
        VuidSetOutOfRange = DEBUG_VUID_CREATE_COMPUTE_PIPELINE_SHADER_DESCRIPTOR_SET_OUT_OF_RANGE;
        VuidTypeMismatch = DEBUG_VUID_CREATE_COMPUTE_PIPELINE_SHADER_DESCRIPTOR_TYPE_MISMATCH;
        VuidConstantMismatch = DEBUG_VUID_CREATE_COMPUTE_PIPELINE_SHADER_PUSH_CONSTANT_MISMATCH;

    } else if (bindPoint == PIPELINE_BIND_POINT_RAY_TRACING) {
        VuidBindingOutOfRange = DEBUG_VUID_CREATE_RAY_TRACING_PIPELINE_SHADER_DESCRIPTOR_BINDING_OUT_OF_RANGE;
        VuidCountMismatch = DEBUG_VUID_CREATE_RAY_TRACING_PIPELINE_SHADER_DESCRIPTOR_COUNT_MISMATCH;
        VuidSetOutOfRange = DEBUG_VUID_CREATE_RAY_TRACING_PIPELINE_SHADER_DESCRIPTOR_SET_OUT_OF_RANGE;
        VuidTypeMismatch = DEBUG_VUID_CREATE_RAY_TRACING_PIPELINE_SHADER_DESCRIPTOR_TYPE_MISMATCH;
        VuidConstantMismatch = DEBUG_VUID_CREATE_RAY_TRACING_PIPELINE_SHADER_PUSH_CONSTANT_MISMATCH;
    }

    const PalShaderReflectionInfo* refl = &shaderDebug->reflections[entryIndex];

    // Validate Descriptor Set & Binding Compatibility
    for (uint32_t b = 0; b < refl->bindingCount; b++) {
        const PalShaderBindingInfo* binding = &refl->bindings[b];

        if (binding->set >= layoutDebug->setLayoutCount) {
            DEBUG_LOG_ERROR(
                VuidSetOutOfRange,
                "\n  [device=%p]\n  [set=%u]\n  [setLayoutCount=%u]",
                (const void*)deviceDebug,
                binding->set,
                layoutDebug->setLayoutCount);
            return PAL_FALSE;
        }

        const DescriptorSetLayoutDebug* setLayout = layoutDebug->setLayouts[binding->set];
        if (!setLayout || binding->binding >= setLayout->bindingCount) {
            DEBUG_LOG_ERROR(
                VuidBindingOutOfRange,
                "\n  [device=%p]\n  [set=%u]\n  [binding=%u]\n  [layoutBindingCount=%u]",
                (const void*)deviceDebug,
                binding->set,
                binding->binding,
                setLayout ? setLayout->bindingCount : 0);
            return PAL_FALSE;
        }

        const PalDescriptorSetLayoutBinding* layoutBinding = &setLayout->bindings[binding->binding];
        if (layoutBinding->descriptorType != binding->type) {
            DEBUG_LOG_ERROR(
                VuidTypeMismatch,
                "\n  [device=%p]\n  [set=%u]\n  [binding=%u]\n  [shaderType=%u]\n  [layoutType=%u]",
                (const void*)deviceDebug,
                binding->set,
                binding->binding,
                binding->type,
                layoutBinding->descriptorType);
            return PAL_FALSE;
        }

        // Fixed-size shader arrays require at least `binding->descriptorCount` descriptors in the layout
        if (binding->descriptorCount > 0 && layoutBinding->descriptorCount < binding->descriptorCount) {
            DEBUG_LOG_ERROR(
                VuidCountMismatch,
                "\n  [device=%p]\n  [set=%u]\n  [binding=%u]\n  [shaderCount=%u]\n  [layoutCount=%u]",
                (const void*)deviceDebug,
                binding->set,
                binding->binding,
                binding->descriptorCount,
                layoutBinding->descriptorCount);
            return PAL_FALSE;
        }
    }

    // Validate Push Constant Range Compatibility
    if (refl->pushConstantSize > 0) {
        uint32_t shaderEnd = refl->pushConstantOffset + refl->pushConstantSize;
        uint32_t layoutEnd = layoutDebug->pushConstantInfo.offset + layoutDebug->pushConstantInfo.size;

        if (!layoutDebug->usePushConstant || refl->pushConstantOffset < layoutDebug->pushConstantInfo.offset ||
            shaderEnd > layoutEnd) {
            DEBUG_LOG_ERROR(
                VuidConstantMismatch,
                "\n  [device=%p]\n  [shaderOffset=%u]\n  [shaderSize=%u]\n  [usePushConstant=%u]\n  "
                "[layoutOffset=%u]\n  [layoutSize=%u]",
                (const void*)deviceDebug,
                refl->pushConstantOffset,
                refl->pushConstantSize,
                layoutDebug->usePushConstant,
                layoutDebug->pushConstantInfo.offset,
                layoutDebug->pushConstantInfo.size);
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static PalBool isVertexAttributeTypeCompatible(
    PalVertexType shaderType,
    PalVertexType attributeType)
{
    if (shaderType == attributeType || shaderType == PAL_VERTEX_TYPE_UNDEFINED) {
        return PAL_TRUE;
    }

    // Normalized integer and half-float vertex attributes widen to float vectors in the shader
    if (shaderType == PAL_VERTEX_TYPE_FLOAT2) {
        // clang-format off
        return (attributeType == PAL_VERTEX_TYPE_INT8_2NORM   || 
                attributeType == PAL_VERTEX_TYPE_UINT8_2NORM  ||
                attributeType == PAL_VERTEX_TYPE_INT16_2NORM  || 
                attributeType == PAL_VERTEX_TYPE_UINT16_2NORM ||
                attributeType == PAL_VERTEX_TYPE_HALF_FLOAT16_2)
                   ? PAL_TRUE
                   : PAL_FALSE;
        // clang-format on
    }

    if (shaderType == PAL_VERTEX_TYPE_FLOAT4) {
        // clang-format off
        return (attributeType == PAL_VERTEX_TYPE_INT8_4NORM   || 
                attributeType == PAL_VERTEX_TYPE_UINT8_4NORM  ||
                attributeType == PAL_VERTEX_TYPE_INT16_4NORM  || 
                attributeType == PAL_VERTEX_TYPE_UINT16_4NORM ||
                attributeType == PAL_VERTEX_TYPE_HALF_FLOAT16_4)
                   ? PAL_TRUE
                   : PAL_FALSE;
        // clang-format on
    }

    // Narrow 8/16-bit integer attributes widen to 32-bit int/uint vectors in the shader
    if (shaderType == PAL_VERTEX_TYPE_INT32_2) {
        return (attributeType == PAL_VERTEX_TYPE_INT8_2 || attributeType == PAL_VERTEX_TYPE_INT16_2) ? PAL_TRUE
                                                                                                     : PAL_FALSE;
    }

    if (shaderType == PAL_VERTEX_TYPE_INT32_4) {
        return (attributeType == PAL_VERTEX_TYPE_INT8_4 || attributeType == PAL_VERTEX_TYPE_INT16_4) ? PAL_TRUE
                                                                                                     : PAL_FALSE;
    }

    if (shaderType == PAL_VERTEX_TYPE_UINT32_2) {
        return (attributeType == PAL_VERTEX_TYPE_UINT8_2 || attributeType == PAL_VERTEX_TYPE_UINT16_2) ? PAL_TRUE
                                                                                                       : PAL_FALSE;
    }

    if (shaderType == PAL_VERTEX_TYPE_UINT32_4) {
        return (attributeType == PAL_VERTEX_TYPE_UINT8_4 || attributeType == PAL_VERTEX_TYPE_UINT16_4) ? PAL_TRUE
                                                                                                       : PAL_FALSE;
    }

    return PAL_FALSE;
}

static PalBool validateVertexInputs(
    DeviceDebug* deviceDebug,
    const PalGraphicsPipelineCreateInfo* info,
    const PalShaderReflectionInfo* vsReflection)
{
    for (uint32_t i = 0; i < vsReflection->inputCount; i++) {
        const PalShaderVariable* input = &vsReflection->inputs[i];
        PalBool found = PAL_FALSE;

        // Match input location against sequential vertex attributes across all vertex layouts
        uint32_t currentLocation = 0;
        for (uint32_t l = 0; l < info->vertexLayoutCount && !found; l++) {
            const PalVertexLayout* layout = &info->vertexLayouts[l];
            for (uint32_t a = 0; a < layout->attributeCount; a++) {
                if (currentLocation == input->location) {
                    if (!isVertexAttributeTypeCompatible(input->type, layout->attributes[a].type)) {
                        DEBUG_LOG_ERROR(
                            DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_VERTEX_INPUT_TYPE_MISMATCH,
                            "\n  [device=%p]\n  [location=%u]\n  [shaderType=%u]\n  [attributeType=%u]",
                            (const void*)deviceDebug,
                            input->location,
                            input->type,
                            layout->attributes[a].type);
                        return PAL_FALSE;
                    }
                    found = PAL_TRUE;
                    break;
                }
                currentLocation++;
            }
        }

        if (!found) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_VERTEX_INPUT_MISSING,
                "\n  [device=%p]\n  [location=%u]",
                (const void*)deviceDebug,
                input->location);
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static PalBool validateFragmentOutputs(
    DeviceDebug* deviceDebug,
    const PalGraphicsPipelineCreateInfo* info,
    const PalShaderReflectionInfo* fsReflection)
{
    uint32_t colorAttachmentCount = info->renderingLayout ? info->renderingLayout->colorAttachmentCount : 0;

    for (uint32_t i = 0; i < fsReflection->outputCount; i++) {
        const PalShaderVariable* output = &fsReflection->outputs[i];
        if (output->location >= colorAttachmentCount ||
            info->renderingLayout->colorAttachmentsFormat[output->location] == PAL_FORMAT_UNDEFINED) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_FRAGMENT_OUTPUT_MISMATCH,
                "\n  [device=%p]\n  [location=%u]\n  [colorAttachmentCount=%u]",
                (const void*)deviceDebug,
                output->location,
                colorAttachmentCount);
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createPipelineLayoutDebug(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** layout)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_PIPELINE_LAYOUT_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;

    PipelineLayoutDebug* layoutDebug = palAllocate(g_Debug.allocator, sizeof(PipelineLayoutDebug), 0);
    if (!layoutDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalDescriptorSetLayout** setLayouts = nullptr;
    DescriptorSetLayoutDebug** setLayoutsDebug = nullptr;

    if (info->descriptorSetLayoutCount) {
        setLayouts = palAllocate(
            g_Debug.allocator,
            sizeof(PalDescriptorSetLayout*) * info->descriptorSetLayoutCount,
            0);

        if (!setLayouts) {
            palFree(g_Debug.allocator, layoutDebug);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
        }

        setLayoutsDebug = palAllocate(
            g_Debug.allocator,
            sizeof(DescriptorSetLayoutDebug*) * info->descriptorSetLayoutCount,
            0);

        if (!setLayoutsDebug) {
            palFree(g_Debug.allocator, layoutDebug);
            palFree(g_Debug.allocator, setLayouts);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    memset(layoutDebug, 0, sizeof(PipelineLayoutDebug));

    for (uint32_t i = 0; i < info->descriptorSetLayoutCount; i++) {
        DescriptorSetLayoutDebug* tmp = (DescriptorSetLayoutDebug*)info->descriptorSetLayouts[i];
        setLayoutsDebug[i] = tmp;
        setLayouts[i] = (PalDescriptorSetLayout*)tmp->base.inner;
    }

    PalPipelineLayoutCreateInfo innerCreateInfo = {0};
    innerCreateInfo.descriptorSetLayoutCount = info->descriptorSetLayoutCount;
    innerCreateInfo.pushConstantInfo = info->pushConstantInfo;
    innerCreateInfo.usePushConstant = info->usePushConstant;
    innerCreateInfo.descriptorSetLayouts = setLayouts;

    PalPipelineLayout* tmpLayout = nullptr;
    PalResult result = inner->backend->vtbl1->createPipelineLayout(inner, &innerCreateInfo, &tmpLayout);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, layoutDebug);
        if (info->descriptorSetLayoutCount) {
            palFree(g_Debug.allocator, setLayouts);
            palFree(g_Debug.allocator, setLayoutsDebug);
        }
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    if (info->descriptorSetLayoutCount) {
        palFree(g_Debug.allocator, setLayouts);
    }

    tmpLayout->backend = inner->backend;
    layoutDebug->base.backend = deviceDebug->base.backend;
    layoutDebug->base.device = deviceDebug;
    layoutDebug->base.inner = tmpLayout;
    layoutDebug->base.type = PAL_NATIVE_HANDLE_TYPE_PIPELINE_LAYOUT;

    layoutDebug->setLayoutCount = info->descriptorSetLayoutCount;
    layoutDebug->setLayouts = setLayoutsDebug;
    layoutDebug->usePushConstant = info->usePushConstant;
    layoutDebug->pushConstantInfo = info->pushConstantInfo;

    incrementCounter(&deviceDebug->childObjectCount);
    *layout = (PalPipelineLayout*)layoutDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyPipelineLayoutDebug(PalPipelineLayout* layout)
{
    PipelineLayoutDebug* layoutDebug = (PipelineLayoutDebug*)layout;
    PalPipelineLayout* inner = layoutDebug->base.inner;
    DeviceDebug* deviceDebug = layoutDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_PIPELINE_LAYOUT_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyPipelineLayout(inner);
    decrementCounter(&deviceDebug->childObjectCount);

    if (layoutDebug->setLayouts) {
        palFree(g_Debug.allocator, layoutDebug->setLayouts);
    }

    palFree(g_Debug.allocator, layoutDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

PalResult PAL_CALL createGraphicsPipelineDebug(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;
    PipelineLayoutDebug* layoutDebug = (PipelineLayoutDebug*)info->pipelineLayout;
    PalShader* shaders[7] = {0};

    uint32_t seenShaderStages = 0;
    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderDebug* tmp = (ShaderDebug*)info->shaders[i];

        for (uint32_t j = 0; j < tmp->entryCount; j++) {
            uint32_t bit = (1U << tmp->entries[j].stage);
            if ((seenShaderStages & bit) != 0) {
                DEBUG_LOG_ERROR(
                    DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_GRAPHICS_PIPELINE_DUPLICATE_SHADER_STAGE,
                    "\n  [device=%p]\n  [shaderIndex=%u]\n  [stage=0x%x]",
                    (const void*)device,
                    i,
                    tmp->entries[j].stage);
                LEAVE_DEBUG_OBJECT(deviceDebug);
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
            }

            if (!validateShaderEntryReflection(deviceDebug, layoutDebug, tmp, PIPELINE_BIND_POINT_GRAPHICS, j)) {
                LEAVE_DEBUG_OBJECT(deviceDebug);
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
            }

            if (tmp->entries[j].stage == PAL_SHADER_STAGE_VERTEX && tmp->hasReflections[j]) {
                if (!validateVertexInputs(deviceDebug, info, &tmp->reflections[j])) {
                    LEAVE_DEBUG_OBJECT(deviceDebug);
                    return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
                }
            }

            if (tmp->entries[j].stage == PAL_SHADER_STAGE_FRAGMENT && tmp->hasReflections[j]) {
                if (!validateFragmentOutputs(deviceDebug, info, &tmp->reflections[j])) {
                    LEAVE_DEBUG_OBJECT(deviceDebug);
                    return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
                }
            }

            seenShaderStages |= bit;
        }

        shaders[i] = tmp->base.inner;
    }

    if (info->rasterizerState && info->rasterizerState->polygonMode == PAL_POLYGON_MODE_LINE &&
        (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_POLYGON_MODE_LINE) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_POLYGON_MODE_LINE_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->multisampleState && info->multisampleState->enableSampleShading == PAL_TRUE &&
        (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SAMPLE_RATE_SHADING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_SAMPLE_RATE_SHADING_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->renderingLayout && info->renderingLayout->viewCount > 1 &&
        (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_MULTI_VIEW) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_MULTI_VIEW_NOT_ENABLED,
            "\n  [device=%p]\n  [viewCount=%u]",
            (const void*)device,
            info->renderingLayout->viewCount);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->fragmentShadingRateState != nullptr &&
        (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_GRAPHICS_PIPELINE_FRAGMENT_SHADING_RATE_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PipelineDebug* pipelineDebug = palAllocate(g_Debug.allocator, sizeof(PipelineDebug), 0);
    if (!pipelineDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(pipelineDebug, 0, sizeof(PipelineDebug));

    PalGraphicsPipelineCreateInfo innerCreateInfo = {0};
    innerCreateInfo.colorBlendAttachmentCount = info->colorBlendAttachmentCount;
    innerCreateInfo.colorBlendAttachments = info->colorBlendAttachments;
    innerCreateInfo.depthStencilState = info->depthStencilState;
    innerCreateInfo.fragmentShadingRateState = info->fragmentShadingRateState;
    innerCreateInfo.indexType = info->indexType;

    innerCreateInfo.multisampleState = info->multisampleState;
    innerCreateInfo.primitiveRestartEnable = info->primitiveRestartEnable;
    innerCreateInfo.rasterizerState = info->rasterizerState;
    innerCreateInfo.renderingLayout = info->renderingLayout;
    innerCreateInfo.topology = info->topology;

    innerCreateInfo.vertexLayoutCount = info->vertexLayoutCount;
    innerCreateInfo.vertexLayouts = info->vertexLayouts;
    innerCreateInfo.pipelineLayout = layoutDebug->base.inner;
    innerCreateInfo.shaderCount = info->shaderCount;
    innerCreateInfo.shaders = shaders;

    PalPipeline* tmpPipeline = nullptr;
    PalResult result = inner->backend->vtbl1->createGraphicsPipeline(inner, &innerCreateInfo, &tmpPipeline);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, pipelineDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpPipeline->backend = inner->backend;
    pipelineDebug->base.backend = deviceDebug->base.backend;
    pipelineDebug->base.device = deviceDebug;
    pipelineDebug->base.inner = tmpPipeline;
    pipelineDebug->base.type = PAL_NATIVE_HANDLE_TYPE_PIPELINE;

    pipelineDebug->bindPoint = PIPELINE_BIND_POINT_GRAPHICS;
    pipelineDebug->layout = layoutDebug;

    incrementCounter(&deviceDebug->childObjectCount);
    *pipeline = (PalPipeline*)pipelineDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL createComputePipelineDebug(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_COMPUTE_PIPELINE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;
    PipelineLayoutDebug* layoutDebug = (PipelineLayoutDebug*)info->pipelineLayout;
    ShaderDebug* shaderDebug = (ShaderDebug*)info->computeShader;

    if (shaderDebug->entryCount > 0 &&
        !validateShaderEntryReflection(deviceDebug, layoutDebug, shaderDebug, PIPELINE_BIND_POINT_COMPUTE, 0)) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PipelineDebug* pipelineDebug = palAllocate(g_Debug.allocator, sizeof(PipelineDebug), 0);
    if (!pipelineDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(pipelineDebug, 0, sizeof(PipelineDebug));

    PalComputePipelineCreateInfo innerCreateInfo = {0};
    innerCreateInfo.computeShader = shaderDebug->base.inner;
    innerCreateInfo.pipelineLayout = layoutDebug->base.inner;

    PalPipeline* tmpPipeline = nullptr;
    PalResult result = inner->backend->vtbl1->createComputePipeline(inner, &innerCreateInfo, &tmpPipeline);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, pipelineDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpPipeline->backend = inner->backend;
    pipelineDebug->base.backend = deviceDebug->base.backend;
    pipelineDebug->base.device = deviceDebug;
    pipelineDebug->base.inner = tmpPipeline;
    pipelineDebug->base.type = PAL_NATIVE_HANDLE_TYPE_PIPELINE;

    pipelineDebug->bindPoint = PIPELINE_BIND_POINT_COMPUTE;
    pipelineDebug->layout = layoutDebug;

    incrementCounter(&deviceDebug->childObjectCount);
    *pipeline = (PalPipeline*)pipelineDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL createRayTracingPipelineDebug(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_RAY_TRACING_PIPELINE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;
    PipelineLayoutDebug* layoutDebug = (PipelineLayoutDebug*)info->pipelineLayout;
    PalShader** shaders = nullptr;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_RAY_TRACING_PIPELINE_RAY_TRACING_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    uint32_t currentRank = 0;
    for (uint32_t i = 0; i < info->shaderGroupCount; i++) {
        const PalRayTracingShaderGroupCreateInfo* group = &info->shaderGroups[i];
        uint32_t rank = getRayTracingGroupOrderRank(info, group);

        if (rank < currentRank) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CREATE_RAY_TRACING_PIPELINE_RAY_TRACING_SHADER_GROUP_ORDER,
                "\n  [device=%p]\n  [groupIndex=%u]\n  [groupType=%u]",
                (const void*)device,
                i,
                group->type);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }

        const uint32_t shaderIndices[4] = {
            group->generalShaderIndex,
            group->closestHitShaderIndex,
            group->anyHitShaderIndex,
            group->intersectionShaderIndex,
        };

        const uint32_t entryIndices[4] = {
            group->generalShaderEntryIndex,
            group->closestHitShaderEntryIndex,
            group->anyHitShaderEntryIndex,
            group->intersectionShaderEntryIndex,
        };

        for (uint32_t k = 0; k < 4; k++) {
            uint32_t sIdx = shaderIndices[k];
            uint32_t eIdx = entryIndices[k];

            if (sIdx != PAL_UNUSED_SHADER_INDEX && sIdx < info->shaderCount) {
                const ShaderDebug* tmp = (const ShaderDebug*)info->shaders[sIdx];
                if (eIdx < tmp->entryCount && !validateShaderEntryReflection(
                                                  deviceDebug,
                                                  layoutDebug,
                                                  tmp,
                                                  PIPELINE_BIND_POINT_RAY_TRACING,
                                                  eIdx)) {
                    LEAVE_DEBUG_OBJECT(deviceDebug);
                    return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
                }
            }
        }

        currentRank = rank;
    }

    PipelineDebug* pipelineDebug = palAllocate(g_Debug.allocator, sizeof(PipelineDebug), 0);
    if (!pipelineDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    shaders = palAllocate(g_Debug.allocator, sizeof(PalShader*) * info->shaderCount, 0);
    if (!shaders) {
        palFree(g_Debug.allocator, pipelineDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    uint32_t* dataSizes = palAllocate(g_Debug.allocator, sizeof(uint32_t) * info->shaderGroupCount, 0);
    if (!dataSizes) {
        palFree(g_Debug.allocator, pipelineDebug);
        palFree(g_Debug.allocator, shaders);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(pipelineDebug, 0, sizeof(PipelineDebug));
    memset(shaders, 0, sizeof(PalShader*) * info->shaderCount);
    memset(dataSizes, 0, sizeof(uint32_t) * info->shaderGroupCount);

    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderDebug* tmp = (ShaderDebug*)info->shaders[i];
        shaders[i] = tmp->base.inner;
    }

    PalRayTracingPipelineCreateInfo innerCreateInfo = {0};
    innerCreateInfo.maxAttributeSize = info->maxAttributeSize;
    innerCreateInfo.maxPayloadSize = info->maxPayloadSize;
    innerCreateInfo.maxRecursionDepth = info->maxRecursionDepth;
    innerCreateInfo.shaderGroupCount = info->shaderGroupCount;
    innerCreateInfo.shaderGroups = info->shaderGroups;

    innerCreateInfo.pipelineLayout = layoutDebug->base.inner;
    innerCreateInfo.shaders = shaders;
    innerCreateInfo.shaderCount = info->shaderCount;

    PalPipeline* tmpPipeline = nullptr;
    PalResult result = inner->backend->vtbl1->createRayTracingPipeline(inner, &innerCreateInfo, &tmpPipeline);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, pipelineDebug);
        palFree(g_Debug.allocator, shaders);
        palFree(g_Debug.allocator, dataSizes);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpPipeline->backend = inner->backend;
    pipelineDebug->base.backend = deviceDebug->base.backend;
    pipelineDebug->base.device = deviceDebug;
    pipelineDebug->base.inner = tmpPipeline;
    pipelineDebug->base.type = PAL_NATIVE_HANDLE_TYPE_PIPELINE;

    pipelineDebug->bindPoint = PIPELINE_BIND_POINT_RAY_TRACING;
    pipelineDebug->layout = layoutDebug;
    pipelineDebug->shaderGroupCount = info->shaderGroupCount;

    for (uint32_t i = 0; i < info->shaderGroupCount; i++) {
        dataSizes[i] = info->shaderGroups[i].maxDataSize;
    }
    pipelineDebug->shaderGroupMaxDataSizes = dataSizes;

    palFree(g_Debug.allocator, shaders);

    incrementCounter(&deviceDebug->childObjectCount);
    *pipeline = (PalPipeline*)pipelineDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyPipelineDebug(PalPipeline* pipeline)
{
    PipelineDebug* pipelineDebug = (PipelineDebug*)pipeline;
    PalPipeline* inner = pipelineDebug->base.inner;
    DeviceDebug* deviceDebug = pipelineDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_PIPELINE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyPipeline(inner);
    decrementCounter(&deviceDebug->childObjectCount);

    if (pipelineDebug->shaderGroupMaxDataSizes) {
        palFree(g_Debug.allocator, pipelineDebug->shaderGroupMaxDataSizes);
    }
    palFree(g_Debug.allocator, pipelineDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

void PAL_CALL queryMultiViewportCapabilitiesDebug(
    PalDevice* device,
    PalMultiViewportCapabilities* caps)
{
    if (!device || !caps) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_MULTI_VIEWPORT_CAPABILITIES_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [caps=%p]",
            (const void*)device,
            (const void*)caps);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_MULTI_VIEWPORT) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_MULTI_VIEWPORT_CAPABILITIES_MULTI_VIEWPORT_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    inner->backend->vtbl1->queryMultiViewportCapabilities(inner, caps);
}

void PAL_CALL queryMultiViewCapabilitiesDebug(
    PalDevice* device,
    PalMultiViewCapabilities* caps)
{
    if (!device || !caps) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_MULTI_VIEW_CAPABILITIES_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [caps=%p]",
            (const void*)device,
            (const void*)caps);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_MULTI_VIEW) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_MULTI_VIEW_CAPABILITIES_MULTI_VIEW_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    inner->backend->vtbl1->queryMultiViewCapabilities(inner, caps);
}

void PAL_CALL queryDepthStencilCapabilitiesDebug(
    PalDevice* device,
    PalDepthStencilCapabilities* caps)
{
    if (!device || !caps) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_DEPTH_STENCIL_CAPABILITIES_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [caps=%p]",
            (const void*)device,
            (const void*)caps);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_DEPTH_STENCIL_CAPABILITIES_DEPTH_STENCIL_RESOLVE_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    inner->backend->vtbl1->queryDepthStencilCapabilities(inner, caps);
}

void PAL_CALL queryFragmentShadingRateCapabilitiesDebug(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps)
{
    if (!device || !caps) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_FRAGMENT_SHADING_RATE_CAPABILITIES_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [caps=%p]",
            (const void*)device,
            (const void*)caps);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_FRAGMENT_SHADING_RATE_CAPABILITIES_FRAGMENT_SHADING_RATE_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    inner->backend->vtbl1->queryFragmentShadingRateCapabilities(inner, caps);
}

void PAL_CALL queryRayTracingCapabilitiesDebug(
    PalDevice* device,
    PalRayTracingCapabilities* caps)
{
    if (!device || !caps) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_RAY_TRACING_CAPABILITIES_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [caps=%p]",
            (const void*)device,
            (const void*)caps);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_RAY_TRACING_CAPABILITIES_RAY_TRACING_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    inner->backend->vtbl1->queryRayTracingCapabilities(inner, caps);
}
