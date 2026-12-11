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
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static VkBlendOp blendOpToVk(PalBlendOp op)
{
    switch (op) {
    case PAL_BLEND_OP_ADD:
        return VK_BLEND_OP_ADD;

    case PAL_BLEND_OP_SUBTRACT:
        return VK_BLEND_OP_SUBTRACT;

    case PAL_BLEND_OP_REVERSE_SUBTRACT:
        return VK_BLEND_OP_REVERSE_SUBTRACT;

    case PAL_BLEND_OP_MIN:
        return VK_BLEND_OP_MIN;

    case PAL_BLEND_OP_MAX:
        return VK_BLEND_OP_MAX;
    }

    return VK_BLEND_OP_ADD;
}

static VkBlendFactor blendFactorToVk(PalBlendFactor op)
{
    switch (op) {
    case PAL_BLEND_FACTOR_ZERO:
        return VK_BLEND_FACTOR_ZERO;

    case PAL_BLEND_FACTOR_ONE:
        return VK_BLEND_FACTOR_ONE;

    case PAL_BLEND_FACTOR_SRC_COLOR:
        return VK_BLEND_FACTOR_SRC_COLOR;

    case PAL_BLEND_FACTOR_ONE_MINUS_SRC_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;

    case PAL_BLEND_FACTOR_DST_COLOR:
        return VK_BLEND_FACTOR_DST_COLOR;

    case PAL_BLEND_FACTOR_ONE_MINUS_DST_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;

    case PAL_BLEND_FACTOR_SRC_ALPHA:
        return VK_BLEND_FACTOR_SRC_ALPHA;

    case PAL_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA:
        return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;

    case PAL_BLEND_FACTOR_DST_ALPHA:
        return VK_BLEND_FACTOR_DST_ALPHA;

    case PAL_BLEND_FACTOR_ONE_MINUS_DST_ALPHA:
        return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;

    case PAL_BLEND_FACTOR_CONSTANT_COLOR:
        return VK_BLEND_FACTOR_CONSTANT_COLOR;

    case PAL_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR:
        return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;

    case PAL_BLEND_FACTOR_CONSTANT_ALPHA:
        return VK_BLEND_FACTOR_CONSTANT_ALPHA;

    case PAL_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA:
        return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
    }

    return VK_BLEND_FACTOR_ZERO;
}

static uint32_t getVertexTypeSizeVk(PalVertexType type)
{
    // count x sizeof type returned as size
    switch (type) {
    case PAL_VERTEX_TYPE_INT8_2:
    case PAL_VERTEX_TYPE_UINT8_2:
    case PAL_VERTEX_TYPE_INT8_2NORM:
    case PAL_VERTEX_TYPE_UINT8_2NORM: {
        return 2;
    }

    case PAL_VERTEX_TYPE_INT32:
    case PAL_VERTEX_TYPE_UINT32:
    case PAL_VERTEX_TYPE_INT8_4:
    case PAL_VERTEX_TYPE_INT8_4NORM:
    case PAL_VERTEX_TYPE_UINT8_4:
    case PAL_VERTEX_TYPE_UINT8_4NORM:
    case PAL_VERTEX_TYPE_INT16_2NORM:
    case PAL_VERTEX_TYPE_INT16_2:
    case PAL_VERTEX_TYPE_UINT16_2:
    case PAL_VERTEX_TYPE_UINT16_2NORM:
    case PAL_VERTEX_TYPE_FLOAT:
    case PAL_VERTEX_TYPE_HALF_FLOAT16_2: {
        return 4;
    }

    case PAL_VERTEX_TYPE_INT32_2:
    case PAL_VERTEX_TYPE_UINT32_2:
    case PAL_VERTEX_TYPE_INT16_4:
    case PAL_VERTEX_TYPE_UINT16_4:
    case PAL_VERTEX_TYPE_UINT16_4NORM:
    case PAL_VERTEX_TYPE_INT16_4NORM:
    case PAL_VERTEX_TYPE_FLOAT2:
    case PAL_VERTEX_TYPE_HALF_FLOAT16_4: {
        return 8;
    }

    case PAL_VERTEX_TYPE_INT32_3:
    case PAL_VERTEX_TYPE_UINT32_3:
    case PAL_VERTEX_TYPE_FLOAT3: {
        return 12;
    }

    case PAL_VERTEX_TYPE_INT32_4:
    case PAL_VERTEX_TYPE_UINT32_4:
    case PAL_VERTEX_TYPE_FLOAT4: {
        return 16;
    }
    }

    return 0;
}

static PalBool formatHasStencilVk(VkFormat format)
{
    switch (format) {
    case VK_FORMAT_S8_UINT:
    case VK_FORMAT_D16_UNORM_S8_UINT:
    case VK_FORMAT_D24_UNORM_S8_UINT:
    case VK_FORMAT_D32_SFLOAT_S8_UINT:
        return PAL_TRUE;

    default:
        return PAL_FALSE;
    }
}

static inline uint32_t findMax(
    uint32_t a,
    uint32_t b)
{
    return (a > b) ? a : b;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createPipelineLayoutVk(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** layout)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPushConstantRange pushConstantRange = {0};
    VkDescriptorSetLayout* descriptorLayouts = nullptr;

    PipelineLayoutVk* layoutVk = palAllocate(g_Vk.allocator, sizeof(PipelineLayoutVk), 0);
    if (!layoutVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    if (info->descriptorSetLayoutCount > 0) {
        descriptorLayouts = palAllocate(
            g_Vk.allocator,
            sizeof(VkDescriptorSetLayout) * (size_t)info->descriptorSetLayoutCount,
            0);

        if (!descriptorLayouts) {
            palFree(g_Vk.allocator, layoutVk);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
        }

        for (uint32_t i = 0; i < info->descriptorSetLayoutCount; i++) {
            DescriptorSetLayoutVk* tmp = (DescriptorSetLayoutVk*)info->descriptorSetLayouts[i];
            descriptorLayouts[i] = tmp->handle;
        }
    }

    VkPipelineLayoutCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    createInfo.setLayoutCount = info->descriptorSetLayoutCount;
    createInfo.pSetLayouts = descriptorLayouts;

    if (info->usePushConstant) {
        pushConstantRange.size = info->pushConstantInfo.size;
        pushConstantRange.stageFlags = deviceVk->shaderStages;
        pushConstantRange.offset = info->pushConstantInfo.offset;
        createInfo.pushConstantRangeCount = 1;
        createInfo.pPushConstantRanges = &pushConstantRange;
    }

    VkResult result = g_Vk.createPipelineLayout(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &layoutVk->handle);
    if (descriptorLayouts) {
        palFree(g_Vk.allocator, descriptorLayouts);
    }

    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, layoutVk);
        return makeResultVk(result);
    }

    layoutVk->device = deviceVk;
    *layout = (PalPipelineLayout*)layoutVk;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyPipelineLayoutVk(PalPipelineLayout* layout)
{
    PipelineLayoutVk* layoutVk = (PipelineLayoutVk*)layout;
    g_Vk.destroyPipelineLayout(layoutVk->device->handle, layoutVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, layout);
}

PalResult PAL_CALL createGraphicsPipelineVk(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceVk* deviceVk = (DeviceVk*)device;
    PipelineLayoutVk* layoutVk = (PipelineLayoutVk*)info->pipelineLayout;

    PipelineVk* pipelineVk = nullptr;
    VkPipelineShaderStageCreateInfo* shaderStages = nullptr;
    VkVertexInputBindingDescription* bindingDescs = nullptr;
    VkVertexInputAttributeDescription* attribDescs = nullptr;
    VkPipelineColorBlendAttachmentState* blendAttachments = nullptr;
    VkFormat* colorAttachments = nullptr;
    VkDynamicState dynamicStates[16];

    VkPipelineVertexInputStateCreateInfo vertexInputState = {0};
    vertexInputState.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    VkPipelineInputAssemblyStateCreateInfo inputAssemblyState = {0};
    inputAssemblyState.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    VkPipelineDynamicStateCreateInfo dynamicState = {0};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;

    VkPipelineRasterizationStateCreateInfo rasterizerState = {0};
    rasterizerState.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    VkPipelineMultisampleStateCreateInfo multisampleState = {0};
    multisampleState.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;

    VkPipelineDepthStencilStateCreateInfo depthStencilState = {0};
    depthStencilState.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    VkPipelineColorBlendStateCreateInfo colorBlendState = {0};
    colorBlendState.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;

    VkPipelineTessellationStateCreateInfo tessellationState = {0};
    tessellationState.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO;
    VkPipelineViewportStateCreateInfo viewportState = {0};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;

    VkPipelineFragmentShadingRateStateCreateInfoKHR fsrState = {0};
    fsrState.sType = VK_STRUCTURE_TYPE_PIPELINE_FRAGMENT_SHADING_RATE_STATE_CREATE_INFO_KHR;
    VkPipelineRenderingCreateInfoKHR dynRendering = {0};
    dynRendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR;

    VkGraphicsPipelineCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    createInfo.renderPass = VK_NULL_HANDLE;
    createInfo.layout = layoutVk->handle;

    uint32_t stageCount = 0;
    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderVk* shaderVk = (ShaderVk*)info->shaders[i];
        stageCount += shaderVk->entryCount;
    }

    pipelineVk = palAllocate(g_Vk.allocator, sizeof(PipelineVk), 0);
    shaderStages = palAllocate(g_Vk.allocator, sizeof(VkPipelineShaderStageCreateInfo) * (size_t)stageCount, 0);
    if (!pipelineVk || !shaderStages) {
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    memset(pipelineVk, 0, sizeof(PipelineVk));
    memset(shaderStages, 0, sizeof(VkPipelineShaderStageCreateInfo) * (size_t)stageCount);

    uint32_t stageIndex = 0;
    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderVk* tmp = (ShaderVk*)info->shaders[i];

        for (uint32_t j = 0; j < tmp->entryCount; j++) {
            ShaderEntry* entry = &tmp->entries[j];
            VkPipelineShaderStageCreateInfo* stageInfo = &shaderStages[stageIndex++];

            if (entry->patchControlPoints) {
                tessellationState.patchControlPoints = entry->patchControlPoints;
                createInfo.pTessellationState = &tessellationState;

                if (info->topology != PAL_PRIMITIVE_TOPOLOGY_PATCH) {
                    palResult = palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_VULKAN, 0);
                    goto cleanup;
                }
            }

            stageInfo->sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            stageInfo->module = tmp->handle;
            stageInfo->pName = entry->entryName;
            stageInfo->stage = entry->stage;
        }
    }

    if (info->topology == PAL_PRIMITIVE_TOPOLOGY_PATCH && !createInfo.pTessellationState) {
        palResult = palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    createInfo.stageCount = stageCount;
    createInfo.pStages = shaderStages;

    uint32_t vertexCount = 0;
    for (uint32_t i = 0; i < info->vertexLayoutCount; i++) {
        PalVertexLayout* layout = &info->vertexLayouts[i];
        vertexCount += layout->attributeCount;
    }

    if (vertexCount > 0) {
        size_t tmpBindingSize = sizeof(VkVertexInputBindingDescription) * (size_t)info->vertexLayoutCount;
        size_t tmpAttribSize = sizeof(VkVertexInputAttributeDescription) * (size_t)vertexCount;
        bindingDescs = palAllocate(g_Vk.allocator, tmpBindingSize, 0);
        attribDescs = palAllocate(g_Vk.allocator, tmpAttribSize, 0);
        if (!bindingDescs || !attribDescs) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
            goto cleanup;
        }

        uint32_t location = 0;
        for (uint32_t i = 0; i < info->vertexLayoutCount; i++) {
            PalVertexLayout* layout = &info->vertexLayouts[i];
            VkVertexInputBindingDescription* bindingDesc = &bindingDescs[i];

            bindingDesc->binding = layout->binding;
            if (layout->type == PAL_VERTEX_LAYOUT_TYPE_PER_INSTANCE) {
                bindingDesc->inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;
            } else {
                bindingDesc->inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
            }

            bindingDesc->stride = 0;
            uint32_t offset = 0;
            for (uint32_t j = 0; j < layout->attributeCount; j++) {
                PalVertexAttribute* vertexAttrib = &layout->attributes[j];
                VkVertexInputAttributeDescription* attribDesc = &attribDescs[location];

                attribDesc->format = vertexTypeToVk(vertexAttrib->type);
                attribDesc->binding = bindingDesc->binding;
                attribDesc->location = location++;

                uint32_t size = getVertexTypeSizeVk(vertexAttrib->type);
                attribDesc->offset = offset;
                offset += size;
                bindingDesc->stride += size;
            }
        }

        vertexInputState.pVertexAttributeDescriptions = attribDescs;
        vertexInputState.vertexAttributeDescriptionCount = vertexCount;
        vertexInputState.pVertexBindingDescriptions = bindingDescs;
        vertexInputState.vertexBindingDescriptionCount = info->vertexLayoutCount;
    }
    createInfo.pVertexInputState = &vertexInputState;

    VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    switch (info->topology) {
    case PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST: {
        topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP: {
        topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_LINE_LIST: {
        topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_LINE_STRIP: {
        topology = VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_POINT_LIST: {
        topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_PATCH: {
        topology = VK_PRIMITIVE_TOPOLOGY_PATCH_LIST;
        break;
    }
    }
    inputAssemblyState.topology = topology;
    inputAssemblyState.primitiveRestartEnable = info->primitiveRestartEnable ? VK_TRUE : VK_FALSE;
    createInfo.pInputAssemblyState = &inputAssemblyState;

    uint32_t dynCount = 0;
    dynamicStates[dynCount++] = VK_DYNAMIC_STATE_VIEWPORT;
    dynamicStates[dynCount++] = VK_DYNAMIC_STATE_SCISSOR;
    dynamicStates[dynCount++] = VK_DYNAMIC_STATE_LINE_WIDTH;
    dynamicStates[dynCount++] = VK_DYNAMIC_STATE_BLEND_CONSTANTS;
    dynamicStates[dynCount++] = VK_DYNAMIC_STATE_DEPTH_BIAS;
    dynamicStates[dynCount++] = VK_DYNAMIC_STATE_STENCIL_REFERENCE;

    if (deviceVk->features & PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE) {
        dynamicStates[dynCount++] = VK_DYNAMIC_STATE_CULL_MODE;
    }

    if (deviceVk->features & PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE) {
        dynamicStates[dynCount++] = VK_DYNAMIC_STATE_FRONT_FACE;
    }

    if (deviceVk->features & PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY) {
        dynamicStates[dynCount++] = VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY;
    }

    if (deviceVk->features & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE) {
        dynamicStates[dynCount++] = VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE;
    }

    if (deviceVk->features & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE) {
        dynamicStates[dynCount++] = VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE;
    }

    if (deviceVk->features & PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP) {
        dynamicStates[dynCount++] = VK_DYNAMIC_STATE_STENCIL_OP;
    }

    if (info->fragmentShadingRateState) {
        dynamicStates[dynCount++] = VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR;
    }

    ASSERT(dynCount <= 16, "Dynamic state overflow");
    dynamicState.dynamicStateCount = dynCount;
    dynamicState.pDynamicStates = dynamicStates;
    createInfo.pDynamicState = &dynamicState;

    rasterizerState.frontFace = VK_FRONT_FACE_CLOCKWISE;
    if (info->rasterizerState) {
        PalRasterizerState* state = info->rasterizerState;
        if (state->cullMode == PAL_CULL_MODE_NONE) {
            rasterizerState.cullMode = VK_CULL_MODE_NONE;
        } else if (state->cullMode == PAL_CULL_MODE_BACK) {
            rasterizerState.cullMode = VK_CULL_MODE_BACK_BIT;
        } else if (state->cullMode == PAL_CULL_MODE_FRONT) {
            rasterizerState.cullMode = VK_CULL_MODE_FRONT_BIT;
        }

        if (state->polygonMode == PAL_POLYGON_MODE_FILL) {
            rasterizerState.polygonMode = VK_POLYGON_MODE_FILL;
        } else {
            rasterizerState.polygonMode = VK_POLYGON_MODE_LINE;
        }

        if (state->frontFace == PAL_FRONT_FACE_CLOCKWISE) {
            rasterizerState.frontFace = VK_FRONT_FACE_CLOCKWISE;
        } else {
            rasterizerState.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        }

        rasterizerState.depthBiasEnable = state->enableDepthBias;
        rasterizerState.depthClampEnable = state->enableDepthClamp;
        rasterizerState.depthBiasConstantFactor = state->depthBiasConstant;
        rasterizerState.depthBiasSlopeFactor = state->depthBiasSlope;
        rasterizerState.depthBiasClamp = state->depthBiasClamp;
    }

    rasterizerState.lineWidth = 1.0f;
    createInfo.pRasterizationState = &rasterizerState;

    uint32_t sampleMask[2] = {0};
    multisampleState.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    multisampleState.pSampleMask = nullptr;
    if (info->multisampleState) {
        PalMultisampleState* state = info->multisampleState;
        multisampleState.alphaToCoverageEnable = state->enableAlphaToCoverage;
        multisampleState.minSampleShading = state->minSampleShading;
        multisampleState.sampleShadingEnable = state->enableSampleShading;
        multisampleState.rasterizationSamples = samplesToVk(state->sampleCount);

        // clang-format off
        if (state->sampleMask) {
            if (state->sampleCount == PAL_SAMPLE_COUNT_1  || 
                state->sampleCount == PAL_SAMPLE_COUNT_2  ||
                state->sampleCount == PAL_SAMPLE_COUNT_4  ||
                state->sampleCount == PAL_SAMPLE_COUNT_8  ||
                state->sampleCount == PAL_SAMPLE_COUNT_16 ||
                state->sampleCount == PAL_SAMPLE_COUNT_32) {
                sampleMask[0] = (uint32_t)(state->sampleMask & 0xFFFFFFFFULL);

            } else {
                sampleMask[0] = (uint32_t)(state->sampleMask & 0xFFFFFFFFULL);
                sampleMask[1] = (uint32_t)((state->sampleMask >> 32) & 0xFFFFFFFFULL);
            }
            multisampleState.pSampleMask = sampleMask;

        } else {
            multisampleState.pSampleMask = nullptr;
        }
        // clang-format on
    }
    createInfo.pMultisampleState = &multisampleState;

    if (info->depthStencilState) {
        PalDepthStencilState* state = info->depthStencilState;
        PalStencilOpState* back = &state->backStencilOpState;
        PalStencilOpState* front = &state->frontStencilOpState;

        VkStencilOpState* backImpl = &depthStencilState.back;
        VkStencilOpState* frontImpl = &depthStencilState.front;

        backImpl->compareOp = compareOpToVk(back->compareOp);
        backImpl->depthFailOp = stencilOpToVk(back->depthFailOp);
        backImpl->failOp = stencilOpToVk(back->failOp);
        backImpl->passOp = stencilOpToVk(back->passOp);

        frontImpl->compareOp = compareOpToVk(front->compareOp);
        frontImpl->depthFailOp = stencilOpToVk(front->depthFailOp);
        frontImpl->failOp = stencilOpToVk(front->failOp);
        frontImpl->passOp = stencilOpToVk(front->passOp);

        depthStencilState.depthCompareOp = compareOpToVk(state->compareOp);
        depthStencilState.depthTestEnable = state->enableDepthTest;
        depthStencilState.depthWriteEnable = state->enableDepthWrite;
        depthStencilState.stencilTestEnable = state->enableStencilTest;
    }
    createInfo.pDepthStencilState = &depthStencilState;

    if (info->colorBlendAttachmentCount > 0) {
        uint32_t count = info->colorBlendAttachmentCount;
        blendAttachments = palAllocate(g_Vk.allocator, sizeof(VkPipelineColorBlendAttachmentState) * (size_t)count, 0);
        if (!blendAttachments) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
            goto cleanup;
        }

        for (uint32_t i = 0; i < count; i++) {
            VkPipelineColorBlendAttachmentState* tmp = &blendAttachments[i];
            PalColorBlendAttachment* desc = &info->colorBlendAttachments[i];

            tmp->blendEnable = desc->enableBlend;
            tmp->alphaBlendOp = blendOpToVk(desc->alphaBlendOp);
            tmp->colorBlendOp = blendOpToVk(desc->colorBlendOp);

            tmp->srcAlphaBlendFactor = blendFactorToVk(desc->srcAlphaBlendFactor);
            tmp->srcColorBlendFactor = blendFactorToVk(desc->srcColorBlendFactor);

            tmp->dstAlphaBlendFactor = blendFactorToVk(desc->dstAlphaBlendFactor);
            tmp->dstColorBlendFactor = blendFactorToVk(desc->dstColorBlendFactor);

            tmp->colorWriteMask = 0;
            if (desc->colorWriteMask & PAL_COLOR_MASK_RED) {
                tmp->colorWriteMask |= VK_COLOR_COMPONENT_R_BIT;
            }

            if (desc->colorWriteMask & PAL_COLOR_MASK_GREEN) {
                tmp->colorWriteMask |= VK_COLOR_COMPONENT_G_BIT;
            }

            if (desc->colorWriteMask & PAL_COLOR_MASK_BLUE) {
                tmp->colorWriteMask |= VK_COLOR_COMPONENT_B_BIT;
            }

            if (desc->colorWriteMask & PAL_COLOR_MASK_ALPHA) {
                tmp->colorWriteMask |= VK_COLOR_COMPONENT_A_BIT;
            }
        }

        colorBlendState.attachmentCount = count;
        colorBlendState.pAttachments = blendAttachments;
    }
    createInfo.pColorBlendState = &colorBlendState;

    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;
    createInfo.pViewportState = &viewportState;

    if (info->fragmentShadingRateState) {
        PalFragmentShadingRateState* state = info->fragmentShadingRateState;
        for (uint32_t i = 0; i < 2; i++) {
            fsrState.combinerOps[i] = combinerOpsToVk(state->combinerOps[i]);
        }

        fsrState.fragmentSize = getShadingRateSizeVk(state->rate);
        fsrState.pNext = createInfo.pNext;
        createInfo.pNext = &fsrState;
    }

    PalRenderingLayoutInfo* renderingLayout = info->renderingLayout;
    if (renderingLayout->colorAttachentCount > 0) {
        colorAttachments = palAllocate(
            g_Vk.allocator,
            sizeof(VkFormat) * (size_t)renderingLayout->colorAttachentCount,
            0);
        if (!colorAttachments) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
            goto cleanup;
        }

        for (uint32_t i = 0; i < renderingLayout->colorAttachentCount; i++) {
            colorAttachments[i] = formatToVk(renderingLayout->colorAttachmentsFormat[i]);
        }
    }

    dynRendering.colorAttachmentCount = renderingLayout->colorAttachentCount;
    dynRendering.pColorAttachmentFormats = colorAttachments;

    VkFormat depthStencilFormat = formatToVk(renderingLayout->depthStencilAttachmentFormat);
    dynRendering.depthAttachmentFormat = (renderingLayout->depthStencilAttachmentFormat == PAL_FORMAT_S8_UINT)
                                             ? VK_FORMAT_UNDEFINED
                                             : depthStencilFormat;
    dynRendering.stencilAttachmentFormat = formatHasStencilVk(depthStencilFormat) ? depthStencilFormat
                                                                                  : VK_FORMAT_UNDEFINED;

    if (renderingLayout->viewCount <= 1) {
        dynRendering.viewMask = 0;
    } else {
        dynRendering.viewMask = (1u << renderingLayout->viewCount) - 1u;
    }

    dynRendering.pNext = createInfo.pNext;
    createInfo.pNext = &dynRendering;

    VkResult result = g_Vk.createGraphicsPipeline(
        deviceVk->handle,
        VK_NULL_HANDLE,
        1,
        &createInfo,
        &g_Vk.allocatorVk,
        &pipelineVk->handle);

    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    pipelineVk->bindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    pipelineVk->device = deviceVk;
    pipelineVk->layout = layoutVk->handle;
    *pipeline = (PalPipeline*)pipelineVk;
    pipelineVk = nullptr;

cleanup:
    if (colorAttachments) {
        palFree(g_Vk.allocator, colorAttachments);
    }

    if (blendAttachments) {
        palFree(g_Vk.allocator, blendAttachments);
    }

    if (attribDescs) {
        palFree(g_Vk.allocator, attribDescs);
    }

    if (bindingDescs) {
        palFree(g_Vk.allocator, bindingDescs);
    }

    if (shaderStages) {
        palFree(g_Vk.allocator, shaderStages);
    }

    if (pipelineVk) {
        palFree(g_Vk.allocator, pipelineVk);
    }

    return palResult;
}

PalResult PAL_CALL createComputePipelineVk(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    PipelineLayoutVk* layoutVk = (PipelineLayoutVk*)info->pipelineLayout;
    ShaderVk* shaderVk = (ShaderVk*)info->computeShader;

    PipelineVk* pipelineVk = palAllocate(g_Vk.allocator, sizeof(PipelineVk), 0);
    if (!pipelineVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkComputePipelineCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    createInfo.layout = layoutVk->handle;

    createInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    createInfo.stage.module = shaderVk->handle;
    createInfo.stage.stage = shaderVk->entries[0].stage;
    createInfo.stage.pName = shaderVk->entries[0].entryName;

    VkResult result = g_Vk.createComputePipeline(
        deviceVk->handle,
        VK_NULL_HANDLE,
        1,
        &createInfo,
        &g_Vk.allocatorVk,
        &pipelineVk->handle);

    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, pipelineVk);
        return makeResultVk(result);
    }

    pipelineVk->bindPoint = VK_PIPELINE_BIND_POINT_COMPUTE;
    pipelineVk->device = deviceVk;
    pipelineVk->layout = layoutVk->handle;
    *pipeline = (PalPipeline*)pipelineVk;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL createRayTracingPipelineVk(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceVk* deviceVk = (DeviceVk*)device;
    PipelineLayoutVk* layout = (PipelineLayoutVk*)info->pipelineLayout;

    if (!(deviceVk->features & PAL_ADAPTER_FEATURE_RAY_TRACING) || !deviceVk->createRayTracingPipeline) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    if (info->maxPayloadSize > deviceVk->limits.maxPayloadSize) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    PipelineVk* pipelineVk = nullptr;
    VkPipelineShaderStageCreateInfo* shaderStages = nullptr;
    VkRayTracingShaderGroupCreateInfoKHR* groups = nullptr;
    uint32_t* shaderStageOffsets = nullptr;

    uint32_t stageCount = 0;
    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderVk* shaderVk = (ShaderVk*)info->shaders[i];
        stageCount += shaderVk->entryCount;
    }

    pipelineVk = palAllocate(g_Vk.allocator, sizeof(PipelineVk), 0);
    groups = palAllocate(
        g_Vk.allocator,
        sizeof(VkRayTracingShaderGroupCreateInfoKHR) * (size_t)info->shaderGroupCount,
        0);
    shaderStages = palAllocate(g_Vk.allocator, sizeof(VkPipelineShaderStageCreateInfo) * (size_t)stageCount, 0);
    shaderStageOffsets = palAllocate(g_Vk.allocator, sizeof(uint32_t) * (size_t)info->shaderCount, 0);

    if (!pipelineVk || !groups || !shaderStages || !shaderStageOffsets) {
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        goto cleanup;
    }

    memset(pipelineVk, 0, sizeof(PipelineVk));
    memset(shaderStages, 0, sizeof(VkPipelineShaderStageCreateInfo) * (size_t)stageCount);

    uint32_t stageIndex = 0;
    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderVk* tmp = (ShaderVk*)info->shaders[i];
        shaderStageOffsets[i] = stageIndex;

        for (uint32_t j = 0; j < tmp->entryCount; j++) {
            ShaderEntry* entry = &tmp->entries[j];
            VkPipelineShaderStageCreateInfo* stageInfo = &shaderStages[stageIndex++];

            stageInfo->sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            stageInfo->module = tmp->handle;
            stageInfo->pName = entry->entryName;
            stageInfo->stage = entry->stage;
        }
    }

    ShaderBindingTableInfo* sbtInfo = &pipelineVk->sbtInfo;
    for (uint32_t i = 0; i < info->shaderGroupCount; i++) {
        VkRayTracingShaderGroupCreateInfoKHR* group = &groups[i];
        PalRayTracingShaderGroupCreateInfo* tmp = &info->shaderGroups[i];

        group->sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
        group->pShaderGroupCaptureReplayHandle = nullptr;
        group->pNext = nullptr;

        if (tmp->type == PAL_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL) {
            ShaderVk* shaderVk = (ShaderVk*)info->shaders[tmp->generalShaderIndex];
            ShaderEntry* entry = &shaderVk->entries[tmp->generalShaderEntryIndex];

            switch (entry->stage) {
            case VK_SHADER_STAGE_RAYGEN_BIT_KHR: {
                sbtInfo->raygenCount++;
                sbtInfo->raygenDataSize = findMax(sbtInfo->raygenDataSize, tmp->maxDataSize);
                break;
            }

            case VK_SHADER_STAGE_MISS_BIT_KHR: {
                sbtInfo->missCount++;
                sbtInfo->missDataSize = findMax(sbtInfo->missDataSize, tmp->maxDataSize);
                break;
            }

            case VK_SHADER_STAGE_CALLABLE_BIT_KHR: {
                sbtInfo->callableCount++;
                sbtInfo->callableDataSize = findMax(sbtInfo->callableDataSize, tmp->maxDataSize);
                break;
            }
            }

            group->type = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR;
            group->generalShader = shaderStageOffsets[tmp->generalShaderIndex] + tmp->generalShaderEntryIndex;
            group->anyHitShader = VK_SHADER_UNUSED_KHR;
            group->closestHitShader = VK_SHADER_UNUSED_KHR;
            group->intersectionShader = VK_SHADER_UNUSED_KHR;

        } else {
            sbtInfo->hitCount++;
            sbtInfo->hitDataSize = findMax(sbtInfo->hitDataSize, tmp->maxDataSize);

            group->generalShader = VK_SHADER_UNUSED_KHR;
            if (tmp->anyHitShaderIndex != PAL_UNUSED_SHADER_INDEX) {
                group->anyHitShader = shaderStageOffsets[tmp->anyHitShaderIndex] + tmp->anyHitShaderEntryIndex;
            } else {
                group->anyHitShader = VK_SHADER_UNUSED_KHR;
            }

            if (tmp->closestHitShaderIndex != PAL_UNUSED_SHADER_INDEX) {
                group->closestHitShader = shaderStageOffsets[tmp->closestHitShaderIndex] +
                                          tmp->closestHitShaderEntryIndex;
            } else {
                group->closestHitShader = VK_SHADER_UNUSED_KHR;
            }

            if (tmp->intersectionShaderIndex != PAL_UNUSED_SHADER_INDEX) {
                group->intersectionShader = shaderStageOffsets[tmp->intersectionShaderIndex] +
                                            tmp->intersectionShaderEntryIndex;
            } else {
                group->intersectionShader = VK_SHADER_UNUSED_KHR;
            }

            if (tmp->type == PAL_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT) {
                group->type = VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR;
            } else {
                group->type = VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR;
            }
        }
    }

    VkRayTracingPipelineCreateInfoKHR createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR;
    createInfo.stageCount = stageCount;
    createInfo.pStages = shaderStages;
    createInfo.pGroups = groups;
    createInfo.groupCount = info->shaderGroupCount;
    createInfo.maxPipelineRayRecursionDepth = info->maxRecursionDepth;
    createInfo.layout = layout->handle;

    VkResult result = deviceVk->createRayTracingPipeline(
        deviceVk->handle,
        VK_NULL_HANDLE,
        VK_NULL_HANDLE,
        1,
        &createInfo,
        &g_Vk.allocatorVk,
        &pipelineVk->handle);

    if (result != VK_SUCCESS) {
        palResult = makeResultVk(result);
        goto cleanup;
    }

    pipelineVk->bindPoint = VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR;
    pipelineVk->device = deviceVk;
    pipelineVk->layout = layout->handle;
    *pipeline = (PalPipeline*)pipelineVk;
    pipelineVk = nullptr;

cleanup:
    if (shaderStageOffsets) {
        palFree(g_Vk.allocator, shaderStageOffsets);
    }

    if (groups) {
        palFree(g_Vk.allocator, groups);
    }

    if (shaderStages) {
        palFree(g_Vk.allocator, shaderStages);
    }

    if (pipelineVk) {
        palFree(g_Vk.allocator, pipelineVk);
    }

    return palResult;
}

void PAL_CALL destroyPipelineVk(PalPipeline* pipeline)
{
    PipelineVk* pipelineVk = (PipelineVk*)pipeline;
    g_Vk.destroyPipeline(pipelineVk->device->handle, pipelineVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, pipeline);
}

void PAL_CALL queryMultiViewCapabilitiesVk(
    PalDevice* device,
    PalMultiViewCapabilities* caps)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPhysicalDeviceMultiviewPropertiesKHR props = {0};
    VkPhysicalDeviceProperties2 properties2 = {0};
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_PROPERTIES_KHR;
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties2.pNext = &props;
    g_Vk.getPhysicalDeviceProperties2(deviceVk->phyDevice, &properties2);

    caps->maxViewCount = props.maxMultiviewViewCount;
    if (caps->maxViewCount == 0) {
        caps->maxViewCount = 1;
    }
}

void PAL_CALL queryMultiViewportCapabilitiesVk(
    PalDevice* device,
    PalMultiViewportCapabilities* caps)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPhysicalDeviceProperties props = {0};
    g_Vk.getPhysicalDeviceProperties(deviceVk->phyDevice, &props);
    caps->maxCount = props.limits.maxViewports;
}

void PAL_CALL queryRayTracingCapabilitiesVk(
    PalDevice* device,
    PalRayTracingCapabilities* caps)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPhysicalDeviceProperties2 properties2 = {0};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR props = {0};
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;

    VkPhysicalDeviceAccelerationStructurePropertiesKHR accProps = {0};
    accProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR;
    props.pNext = &accProps;
    properties2.pNext = &props;
    g_Vk.getPhysicalDeviceProperties2(deviceVk->phyDevice, &properties2);

    caps->maxRecursionDepth = props.maxRayRecursionDepth;
    caps->maxHitAttributeSize = props.maxRayHitAttributeSize;
    caps->maxInstanceCount = (uint32_t)accProps.maxInstanceCount;
    caps->maxPrimitiveCount = (uint32_t)accProps.maxPrimitiveCount;
    caps->maxGeometryCount = (uint32_t)accProps.maxGeometryCount;

    caps->maxPayloadSize = 64; // safe
    caps->maxDispatchInvocations = props.maxRayDispatchInvocationCount;
}

void PAL_CALL queryDepthStencilCapabilitiesVk(
    PalDevice* device,
    PalDepthStencilCapabilities* caps)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPhysicalDeviceProperties2 properties2 = {0};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;

    VkPhysicalDeviceDepthStencilResolvePropertiesKHR props = {0};
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_STENCIL_RESOLVE_PROPERTIES_KHR;
    properties2.pNext = &props;
    g_Vk.getPhysicalDeviceProperties2(deviceVk->phyDevice, &properties2);

    memset(caps, 0, sizeof(PalDepthStencilCapabilities));
    caps->supportsIndependentResolve = props.independentResolve;
    caps->supportsIndependentResolveNone = props.independentResolveNone;

    if (props.supportedDepthResolveModes & VK_RESOLVE_MODE_AVERAGE_BIT_KHR) {
        caps->supportedDepthResolveModes |= (1u << PAL_RESOLVE_MODE_AVERAGE);
    }

    if (props.supportedDepthResolveModes & VK_RESOLVE_MODE_SAMPLE_ZERO_BIT_KHR) {
        caps->supportedDepthResolveModes |= (1u << PAL_RESOLVE_MODE_SAMPLE_ZERO);
    }

    if (props.supportedDepthResolveModes & VK_RESOLVE_MODE_MIN_BIT_KHR) {
        caps->supportedDepthResolveModes |= (1u << PAL_RESOLVE_MODE_MIN);
    }

    if (props.supportedDepthResolveModes & VK_RESOLVE_MODE_MAX_BIT_KHR) {
        caps->supportedDepthResolveModes |= (1u << PAL_RESOLVE_MODE_MAX);
    }

    if (props.supportedStencilResolveModes & VK_RESOLVE_MODE_AVERAGE_BIT_KHR) {
        caps->supportedStencilResolveModes |= (1u << PAL_RESOLVE_MODE_AVERAGE);
    }

    if (props.supportedStencilResolveModes & VK_RESOLVE_MODE_SAMPLE_ZERO_BIT_KHR) {
        caps->supportedStencilResolveModes |= (1u << PAL_RESOLVE_MODE_SAMPLE_ZERO);
    }

    if (props.supportedStencilResolveModes & VK_RESOLVE_MODE_MIN_BIT_KHR) {
        caps->supportedStencilResolveModes |= (1u << PAL_RESOLVE_MODE_MIN);
    }

    if (props.supportedStencilResolveModes & VK_RESOLVE_MODE_MAX_BIT_KHR) {
        caps->supportedStencilResolveModes |= (1u << PAL_RESOLVE_MODE_MAX);
    }
}

void PAL_CALL queryFragmentShadingRateCapabilitiesVk(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPhysicalDeviceProperties2 properties2 = {0};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;

    VkPhysicalDeviceFragmentShadingRatePropertiesKHR props = {0};
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_PROPERTIES_KHR;
    properties2.pNext = &props;
    g_Vk.getPhysicalDeviceProperties2(deviceVk->phyDevice, &properties2);

    memset(caps, 0, sizeof(PalFragmentShadingRateCapabilities));
    for (uint32_t i = 0; i < PAL_FRAGMENT_SHADING_RATE_COUNT; i++) {
        VkExtent2D size = getShadingRateSizeVk((PalFragmentShadingRate)i);

        if (size.width <= props.maxFragmentSize.width && size.height <= props.maxFragmentSize.height) {
            caps->supportedShadingRates |= (1u << i);
        }
    }

    caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP);
    caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE);
    if (props.fragmentShadingRateNonTrivialCombinerOps) {
        caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MIN);
        caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MAX);
        caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MUL);
    }

    VkExtent2D size = props.minFragmentShadingRateAttachmentTexelSize;
    caps->minTexelWidth = size.width;
    caps->minTexelHeight = size.height;
    size = props.maxFragmentShadingRateAttachmentTexelSize;
    caps->maxTexelWidth = size.width;
    caps->maxTexelHeight = size.height;
}

#endif // PAL_HAS_VULKAN_BACKEND