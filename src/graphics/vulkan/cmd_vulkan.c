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

#include "pal2/graphics/cmd.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

typedef struct BarrierInfo {
    VkAccessFlags2 access;
    VkImageLayout layout;
} BarrierInfo;

/* =========================================================================
 * Helper
 * ========================================================================= */

static void commitShaderbindingTableUpdate(
    CommandBufferVk* cmdBuffer,
    ShaderBindingTableVk* sbt)
{
    if (!sbt->isDirty) {
        return;
    }

    VkBufferCopy copyRegion = {0};
    copyRegion.size = sbt->stagingBufferSize;
    g_Vk.cmdCopyBuffer(cmdBuffer->handle, sbt->stagingBuffer, sbt->buffer, 1, &copyRegion);

    VkBufferMemoryBarrier2KHR barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2_KHR;

    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT_KHR;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT_KHR;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
    barrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT_KHR;

    barrier.buffer = sbt->buffer;
    barrier.offset = 0;
    barrier.size = VK_WHOLE_SIZE;

    VkDependencyInfo dependencyInfo = {0};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.bufferMemoryBarrierCount = 1;
    dependencyInfo.pBufferMemoryBarriers = &barrier;

    cmdBuffer->device->cmdPipelineBarrier(cmdBuffer->handle, &dependencyInfo);
    sbt->isDirty = PAL_FALSE;
}

static BarrierInfo barrierToVk(PalUsageState state)
{
    BarrierInfo barrier = {0};
    switch (state) {
    case PAL_USAGE_STATE_PRESENT: {
        barrier.access = 0;
        barrier.layout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        return barrier;
    }

    case PAL_USAGE_STATE_COLOR_ATTACHMENT_WRITE: {
        barrier.access = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        return barrier;
    }

    case PAL_USAGE_STATE_DEPTH_ATTACHMENT_READ: {
        barrier.access = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        return barrier;
    }

    case PAL_USAGE_STATE_DEPTH_ATTACHMENT_WRITE: {
        barrier.access = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        return barrier;
    }

    case PAL_USAGE_STATE_STENCIL_ATTACHMENT_READ: {
        barrier.access = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        return barrier;
    }

    case PAL_USAGE_STATE_STENCIL_ATTACHMENT_WRITE: {
        barrier.access = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        return barrier;
    }

    case PAL_USAGE_STATE_FRAGMENT_SHADING_RATE_ATTACHMENT_READ: {
        barrier.access = VK_ACCESS_2_FRAGMENT_SHADING_RATE_ATTACHMENT_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
        return barrier;
    }

    case PAL_USAGE_STATE_TRANSFER_READ: {
        barrier.access = VK_ACCESS_2_TRANSFER_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        return barrier;
    }

    case PAL_USAGE_STATE_TRANSFER_WRITE: {
        barrier.access = VK_ACCESS_2_TRANSFER_WRITE_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        return barrier;
    }

    case PAL_USAGE_STATE_VERTEX_READ: {
        barrier.access = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_UNDEFINED;
        return barrier;
    }

    case PAL_USAGE_STATE_INDEX_READ: {
        barrier.access = VK_ACCESS_2_INDEX_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_UNDEFINED;
        return barrier;
    }

    case PAL_USAGE_STATE_INDIRECT_READ: {
        barrier.access = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_UNDEFINED;
        return barrier;
    }

    case PAL_USAGE_STATE_UNIFORM_READ: {
        barrier.access = VK_ACCESS_2_UNIFORM_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_UNDEFINED;
        return barrier;
    }

    case PAL_USAGE_STATE_SHADER_READ: {
        barrier.access = VK_ACCESS_2_SHADER_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        return barrier;
    }

    case PAL_USAGE_STATE_SHADER_WRITE: {
        barrier.access = VK_ACCESS_2_SHADER_WRITE_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_GENERAL;
        return barrier;
    }

    case PAL_USAGE_STATE_STORAGE_READ: {
        barrier.access = VK_ACCESS_2_SHADER_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_GENERAL;
        return barrier;
    }

    case PAL_USAGE_STATE_STORAGE_WRITE: {
        barrier.access = VK_ACCESS_2_SHADER_WRITE_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_GENERAL;
        return barrier;
    }

    case PAL_USAGE_STATE_HOST_READ: {
        barrier.access = VK_ACCESS_2_HOST_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_UNDEFINED;
        return barrier;
    }

    case PAL_USAGE_STATE_HOST_WRITE: {
        barrier.access = VK_ACCESS_2_HOST_WRITE_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_UNDEFINED;
        return barrier;
    }

    case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_READ: {
        barrier.access = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_UNDEFINED;
        return barrier;
    }

    case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_WRITE: {
        barrier.access = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
        barrier.layout = VK_IMAGE_LAYOUT_UNDEFINED;
        return barrier;
    }
    }

    barrier.access = 0;
    barrier.layout = VK_IMAGE_LAYOUT_UNDEFINED;
    return barrier;
}

static VkRenderingFlags renderingFlagToVk(PalRenderingFlags flags)
{
    VkRenderingFlags renderingFlags = 0;
    if (flags == PAL_RENDERING_FLAG_NONE) {
        renderingFlags = 0;
    }

    if (flags & PAL_RENDERING_FLAG_RESUMING) {
        renderingFlags |= VK_RENDERING_RESUMING_BIT;
    }

    if (flags & PAL_RENDERING_FLAG_SUSPENDING) {
        renderingFlags |= VK_RENDERING_SUSPENDING_BIT;
    }

    return renderingFlags;
}

static VkResolveModeFlags resolveModeToVk(PalResolveMode mode)
{
    switch (mode) {
    case PAL_RESOLVE_MODE_SAMPLE_ZERO:
        return VK_RESOLVE_MODE_SAMPLE_ZERO_BIT_KHR;

    case PAL_RESOLVE_MODE_AVERAGE:
        return VK_RESOLVE_MODE_AVERAGE_BIT_KHR;

    case PAL_RESOLVE_MODE_MIN:
        return VK_RESOLVE_MODE_MIN_BIT_KHR;

    case PAL_RESOLVE_MODE_MAX:
        return VK_RESOLVE_MODE_MAX_BIT_KHR;
    }

    return VK_RESOLVE_MODE_NONE_KHR;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL cmdBeginVk(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    VkCommandBufferBeginInfo beginInfo = {0};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    VkCommandBufferInheritanceInfo inheritanceInfo = {0};
    inheritanceInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
    VkCommandBufferInheritanceRenderingInfoKHR layout = {0};
    layout.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO_KHR;

    VkRenderingFragmentShadingRateAttachmentInfoKHR fsrInfo = {0};
    fsrInfo.sType = VK_STRUCTURE_TYPE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_INFO_KHR;

    palLinearReset(&cmdBufferVk->allocator);

    VkFormat* colorAttachments = nullptr;
    if (!cmdBufferVk->primary) {
        beginInfo.pInheritanceInfo = &inheritanceInfo;

        if (info) {
            if (info->colorAttachentCount > 0) {
                colorAttachments = palLinearAlloc(
                    &cmdBufferVk->allocator,
                    sizeof(VkFormat) * (size_t)info->colorAttachentCount,
                    0);

                if (!colorAttachments) {
                    return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
                }

                for (uint32_t i = 0; i < info->colorAttachentCount; i++) {
                    colorAttachments[i] = formatToVk(info->colorAttachmentsFormat[i]);
                }
            }

            layout.colorAttachmentCount = info->colorAttachentCount;
            layout.pColorAttachmentFormats = colorAttachments;

            VkFormat dsFormat = formatToVk(info->depthStencilAttachmentFormat);
            if (info->depthStencilAttachmentFormat == PAL_FORMAT_S8_UINT) {
                layout.depthAttachmentFormat = VK_FORMAT_UNDEFINED;
                layout.stencilAttachmentFormat = dsFormat;
            } else if (info->depthStencilAttachmentFormat == PAL_FORMAT_D16_UNORM ||
                       info->depthStencilAttachmentFormat == PAL_FORMAT_D32_SFLOAT) {
                layout.depthAttachmentFormat = dsFormat;
                layout.stencilAttachmentFormat = VK_FORMAT_UNDEFINED;
            } else {
                layout.depthAttachmentFormat = dsFormat;
                layout.stencilAttachmentFormat = dsFormat;
            }

            layout.rasterizationSamples = samplesToVk(info->sampleCount);
            layout.flags = renderingFlagToVk(info->flags);
            if (info->viewCount <= 1) {
                layout.viewMask = 0;
            } else {
                layout.viewMask = (1u << info->viewCount) - 1;
            }

            if (info->fragmentShadingRateAttachmentFormat != PAL_FORMAT_UNDEFINED) {
                fsrInfo.imageLayout = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
                layout.pNext = &fsrInfo;
            }

            beginInfo.flags |= VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
            inheritanceInfo.pNext = &layout;
        }
    }

    VkResult result = g_Vk.cmdBegin(cmdBufferVk->handle, &beginInfo);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL cmdEndVk(PalCommandBuffer* cmdBuffer)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    VkResult result = g_Vk.cmdEnd(cmdBufferVk->handle);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL cmdExecuteCommandBufferVk(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer)
{
    CommandBufferVk* primaryCmdBufferVk = (CommandBufferVk*)primaryCmdBuffer;
    CommandBufferVk* secondaryCmdBufferVk = (CommandBufferVk*)secondaryCmdBuffer;
    g_Vk.cmdExecuteCommandBuffer(primaryCmdBufferVk->handle, 1, &secondaryCmdBufferVk->handle);
}

void PAL_CALL cmdSetFragmentShadingRateVk(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;
    VkExtent2D size = getShadingRateSizeVk(state->rate);
    VkFragmentShadingRateCombinerOpKHR combinerOps[2];

    for (int i = 0; i < 2; i++) {
        combinerOps[i] = combinerOpsToVk(state->combinerOps[i]);
    }

    device->cmdSetFragmentShadingRate(cmdBufferVk->handle, &size, combinerOps);
}

void PAL_CALL cmdDrawMeshTasksVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;
    device->cmdDrawMeshTask(cmdBufferVk->handle, groupCountX, groupCountY, groupCountZ);
}

void PAL_CALL cmdDrawMeshTasksIndirectVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;
    BufferVk* bufferVk = (BufferVk*)buffer;

    uint32_t stride = sizeof(VkDrawMeshTasksIndirectCommandEXT);
    device->cmdDrawMeshTaskIndirect(cmdBufferVk->handle, bufferVk->handle, 0, drawCount, stride);
}

void PAL_CALL cmdDrawMeshTasksIndirectCountVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;
    BufferVk* bufferVk = (BufferVk*)buffer;
    BufferVk* countBufferVk = (BufferVk*)countBuffer;

    uint32_t stride = sizeof(VkDrawMeshTasksIndirectCommandEXT);
    device->cmdDrawMeshTaskIndirectCount(
        cmdBufferVk->handle,
        bufferVk->handle,
        0,
        countBufferVk->handle,
        0,
        maxDrawCount,
        stride);
}

void PAL_CALL cmdBuildAccelerationStructureVk(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    uint32_t count = (info->type == PAL_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL) ? 1 : info->count;

    VkAccelerationStructureGeometryKHR* geometries = nullptr;
    VkAccelerationStructureBuildRangeInfoKHR* rangeInfos = nullptr;
    const VkAccelerationStructureBuildRangeInfoKHR** tmpRangeInfos = nullptr;
    VkAccelerationStructureBuildGeometryInfoKHR buildInfo = {0};

    tmpRangeInfos = palLinearAlloc(&cmdBufferVk->allocator, sizeof(void*) * (size_t)count, 0);
    geometries = palLinearAlloc(&cmdBufferVk->allocator, sizeof(VkAccelerationStructureGeometryKHR) * (size_t)count, 0);
    rangeInfos = palLinearAlloc(
        &cmdBufferVk->allocator,
        sizeof(VkAccelerationStructureBuildRangeInfoKHR) * (size_t)count,
        0);

    memset(geometries, 0, sizeof(VkAccelerationStructureGeometryKHR) * (size_t)count);
    memset(rangeInfos, 0, sizeof(VkAccelerationStructureBuildRangeInfoKHR) * (size_t)count);
    fillBuildInfoVk(PAL_FALSE, info, geometries, &buildInfo, rangeInfos);

    for (uint32_t i = 0; i < count; i++) {
        tmpRangeInfos[i] = &rangeInfos[i];
    }

    cmdBufferVk->device->cmdBuildAccelerationStructures(cmdBufferVk->handle, 1, &buildInfo, tmpRangeInfos);
}

void PAL_CALL cmdBeginRenderingVk(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    VkRenderingInfoKHR rendering = {0};
    rendering.sType = VK_STRUCTURE_TYPE_RENDERING_INFO_KHR;

    VkRenderingAttachmentInfoKHR depthAttachment = {0};
    VkRenderingAttachmentInfoKHR stencilAttachment = {0};

    VkRenderingAttachmentInfoKHR* colorAttachments = nullptr;
    colorAttachments = palLinearAlloc(
        &cmdBufferVk->allocator,
        sizeof(VkRenderingAttachmentInfoKHR) * info->colorAttachentCount,
        0);

    VkRenderingAttachmentInfoKHR* attachment = nullptr;
    PalAttachmentDesc* desc = nullptr;
    ImageViewVk* imageView = nullptr;
    ImageViewVk* resolveImageView = nullptr;
    VkImageLayout layout = VK_IMAGE_LAYOUT_GENERAL;

    VkRenderingFragmentShadingRateAttachmentInfoKHR fsrInfo = {0};
    fsrInfo.sType = VK_STRUCTURE_TYPE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_INFO_KHR;

    for (uint32_t i = 0; i < info->colorAttachentCount; i++) {
        attachment = &colorAttachments[i];
        desc = &info->colorAttachments[i];
        imageView = (ImageViewVk*)desc->imageView;
        resolveImageView = (ImageViewVk*)desc->resolveImageView;

        attachment->sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR;
        attachment->pNext = nullptr;
        layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        attachment->resolveImageView = nullptr;
        attachment->resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        attachment->clearValue.color.float32[0] = desc->clearValue.color[0];
        attachment->clearValue.color.float32[1] = desc->clearValue.color[1];
        attachment->clearValue.color.float32[2] = desc->clearValue.color[2];
        attachment->clearValue.color.float32[3] = desc->clearValue.color[3];

        attachment->imageView = imageView->handle;
        if (resolveImageView) {
            attachment->resolveImageView = resolveImageView->handle;
            attachment->resolveImageLayout = layout;
        }

        if (desc->loadOp == PAL_LOAD_OP_CLEAR) {
            attachment->loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        } else if (desc->loadOp == PAL_LOAD_OP_LOAD) {
            attachment->loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        } else if (desc->loadOp == PAL_LOAD_OP_DONT_CARE) {
            attachment->loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        }

        if (desc->storeOp == PAL_STORE_OP_STORE) {
            attachment->storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        } else if (desc->storeOp == PAL_STORE_OP_DONT_CARE) {
            attachment->storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        }

        attachment->resolveMode = resolveModeToVk(desc->resolveMode);
        attachment->imageLayout = layout;
    }

    rendering.colorAttachmentCount = info->colorAttachentCount;
    rendering.pColorAttachments = colorAttachments;

    if (info->depthStencilAttachment) {
        attachment = &depthAttachment;
        desc = info->depthStencilAttachment;
        imageView = (ImageViewVk*)desc->imageView;
        resolveImageView = (ImageViewVk*)desc->resolveImageView;

        attachment->sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR;
        attachment->pNext = nullptr;
        attachment->resolveImageView = nullptr;
        attachment->resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        stencilAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO_KHR;
        stencilAttachment.pNext = nullptr;
        stencilAttachment.resolveImageView = nullptr;
        stencilAttachment.resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        attachment->clearValue.depthStencil.depth = desc->clearValue.depth;
        stencilAttachment.clearValue.depthStencil.stencil = desc->clearValue.stencil;

        attachment->imageView = imageView->handle;
        stencilAttachment.imageView = imageView->handle;
        if (resolveImageView) {
            attachment->resolveImageView = resolveImageView->handle;
            attachment->resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
            stencilAttachment.resolveImageView = resolveImageView->handle;
            stencilAttachment.resolveImageLayout = VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL;
        }

        if (desc->loadOp == PAL_LOAD_OP_CLEAR) {
            attachment->loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        } else if (desc->loadOp == PAL_LOAD_OP_LOAD) {
            attachment->loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        } else if (desc->loadOp == PAL_LOAD_OP_DONT_CARE) {
            attachment->loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        }

        if (desc->storeOp == PAL_STORE_OP_STORE) {
            attachment->storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        } else if (desc->storeOp == PAL_STORE_OP_DONT_CARE) {
            attachment->storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        }

        if (desc->stencilLoadOp == PAL_LOAD_OP_CLEAR) {
            stencilAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        } else if (desc->stencilLoadOp == PAL_LOAD_OP_LOAD) {
            stencilAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        } else if (desc->stencilLoadOp == PAL_LOAD_OP_DONT_CARE) {
            stencilAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        }

        if (desc->stencilStoreOp == PAL_STORE_OP_STORE) {
            stencilAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        } else if (desc->stencilStoreOp == PAL_STORE_OP_DONT_CARE) {
            stencilAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        }

        attachment->resolveMode = resolveModeToVk(desc->resolveMode);
        attachment->imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        stencilAttachment.resolveMode = resolveModeToVk(desc->resolveMode);
        stencilAttachment.imageLayout = VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL;

        PalFormat dsFormat = imageView->image ? imageView->image->info.format : PAL_FORMAT_UNDEFINED;
        if (dsFormat == PAL_FORMAT_S8_UINT) {
            rendering.pStencilAttachment = &stencilAttachment;
        } else if (dsFormat == PAL_FORMAT_D16_UNORM || dsFormat == PAL_FORMAT_D32_SFLOAT) {
            rendering.pDepthAttachment = &depthAttachment;
        } else {
            rendering.pDepthAttachment = &depthAttachment;
            rendering.pStencilAttachment = &stencilAttachment;
        }
    }

    if (info->fragmentShadingRateImageView) {
        imageView = (ImageViewVk*)info->fragmentShadingRateImageView;
        fsrInfo.imageView = imageView->handle;
        fsrInfo.shadingRateAttachmentTexelSize.width = info->fragmentShadingRateTexelWidth;
        fsrInfo.shadingRateAttachmentTexelSize.height = info->fragmentShadingRateTexelHeight;
        fsrInfo.imageLayout = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
        rendering.pNext = &fsrInfo;
    }

    rendering.layerCount = info->arrayLayerCount;
    rendering.renderArea.offset.x = info->renderArea.x;
    rendering.renderArea.offset.y = info->renderArea.y;
    rendering.renderArea.extent.width = info->renderArea.width;
    rendering.renderArea.extent.height = info->renderArea.height;

    if (info->viewCount == 1) {
        rendering.viewMask = 0;
    } else {
        rendering.viewMask = (uint32_t)(1 << info->viewCount) - 1;
    }

    rendering.flags = renderingFlagToVk(info->flags);
    cmdBufferVk->device->cmdBeginRendering(cmdBufferVk->handle, &rendering);
}

void PAL_CALL cmdEndRenderingVk(PalCommandBuffer* cmdBuffer)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    cmdBufferVk->device->cmdEndRendering(cmdBufferVk->handle);
}

void PAL_CALL cmdCopyBufferVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    BufferVk* dstBuffer = (BufferVk*)dst;
    BufferVk* srcBuffer = (BufferVk*)src;

    VkBufferCopy copyRegion = {0};
    copyRegion.size = copyInfo->size;
    copyRegion.dstOffset = copyInfo->dstOffset;
    copyRegion.srcOffset = copyInfo->srcOffset;
    g_Vk.cmdCopyBuffer(cmdBufferVk->handle, srcBuffer->handle, dstBuffer->handle, 1, &copyRegion);
}

void PAL_CALL cmdCopyBufferToImageVk(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    ImageVk* dst = (ImageVk*)dstImage;
    BufferVk* src = (BufferVk*)srcBuffer;

    VkBufferImageCopy copyRegion = {0};
    copyRegion.bufferImageHeight = copyInfo->bufferImageHeight;
    copyRegion.bufferOffset = copyInfo->bufferOffset;
    copyRegion.bufferRowLength = copyInfo->bufferRowLength;

    copyRegion.imageOffset.x = copyInfo->imageOffsetX;
    copyRegion.imageOffset.y = copyInfo->imageOffsetY;
    copyRegion.imageOffset.z = copyInfo->imageOffsetZ;

    copyRegion.imageExtent.width = copyInfo->imageWidth;
    copyRegion.imageExtent.height = copyInfo->imageHeight;
    copyRegion.imageExtent.depth = copyInfo->imageDepth;

    copyRegion.imageSubresource.aspectMask = imageAspectToVk(copyInfo->imageAspect);
    copyRegion.imageSubresource.baseArrayLayer = copyInfo->ImageStartArrayLayer;
    copyRegion.imageSubresource.layerCount = copyInfo->ImageArrayLayerCount;
    copyRegion.imageSubresource.mipLevel = copyInfo->ImageMipLevel;

    g_Vk.cmdCopyBufferToImage(
        cmdBufferVk->handle,
        src->handle,
        dst->handle,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &copyRegion);
}

void PAL_CALL cmdCopyImageVk(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    ImageVk* dstImage = (ImageVk*)dst;
    ImageVk* srcImage = (ImageVk*)src;

    VkImageCopy copyRegion = {0};
    copyRegion.dstOffset.x = copyInfo->dstOffsetX;
    copyRegion.dstOffset.y = copyInfo->dstOffsetY;
    copyRegion.dstOffset.z = copyInfo->dstOffsetZ;

    copyRegion.srcOffset.x = copyInfo->srcOffsetX;
    copyRegion.srcOffset.y = copyInfo->srcOffsetY;
    copyRegion.srcOffset.z = copyInfo->srcOffsetZ;

    copyRegion.extent.width = copyInfo->width;
    copyRegion.extent.height = copyInfo->height;
    copyRegion.extent.depth = copyInfo->depth;

    copyRegion.dstSubresource.aspectMask = imageAspectToVk(copyInfo->aspect);
    copyRegion.dstSubresource.baseArrayLayer = copyInfo->dstStartArrayLayer;
    copyRegion.dstSubresource.layerCount = copyInfo->arrayLayerCount;
    copyRegion.dstSubresource.mipLevel = copyInfo->dstMipLevel;

    copyRegion.srcSubresource.aspectMask = imageAspectToVk(copyInfo->aspect);
    copyRegion.srcSubresource.baseArrayLayer = copyInfo->srcStartArrayLayer;
    copyRegion.srcSubresource.layerCount = copyInfo->arrayLayerCount;
    copyRegion.srcSubresource.mipLevel = copyInfo->srcMipLevel;

    g_Vk.cmdCopyImage(
        cmdBufferVk->handle,
        srcImage->handle,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        dstImage->handle,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &copyRegion);
}

void PAL_CALL cmdCopyImageToBufferVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    BufferVk* dst = (BufferVk*)dstBuffer;
    ImageVk* src = (ImageVk*)srcImage;

    VkBufferImageCopy copyRegion = {0};
    copyRegion.bufferImageHeight = copyInfo->bufferImageHeight;
    copyRegion.bufferOffset = copyInfo->bufferOffset;
    copyRegion.bufferRowLength = copyInfo->bufferRowLength;

    copyRegion.imageOffset.x = copyInfo->imageOffsetX;
    copyRegion.imageOffset.y = copyInfo->imageOffsetY;
    copyRegion.imageOffset.z = copyInfo->imageOffsetZ;

    copyRegion.imageExtent.width = copyInfo->imageWidth;
    copyRegion.imageExtent.height = copyInfo->imageHeight;
    copyRegion.imageExtent.depth = copyInfo->imageDepth;

    copyRegion.imageSubresource.aspectMask = imageAspectToVk(copyInfo->imageAspect);
    copyRegion.imageSubresource.baseArrayLayer = copyInfo->ImageStartArrayLayer;
    copyRegion.imageSubresource.layerCount = copyInfo->ImageArrayLayerCount;
    copyRegion.imageSubresource.mipLevel = copyInfo->ImageMipLevel;

    g_Vk.cmdCopyImageToBuffer(
        cmdBufferVk->handle,
        src->handle,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        dst->handle,
        1,
        &copyRegion);
}

void PAL_CALL cmdBindPipelineVk(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    PipelineVk* pipelineVk = (PipelineVk*)pipeline;
    g_Vk.cmdBindPipeline(cmdBufferVk->handle, pipelineVk->bindPoint, pipelineVk->handle);

    cmdBufferVk->pipeline = pipelineVk;
}

void PAL_CALL cmdSetViewportVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    VkViewport* viewportsVk = nullptr;
    viewportsVk = palLinearAlloc(&cmdBufferVk->allocator, sizeof(VkViewport) * count, 0);

    for (uint32_t i = 0; i < count; i++) {
        VkViewport* tmp = &viewportsVk[i];
        tmp->x = viewports[i].x;
        tmp->y = viewports[i].y;
        tmp->width = viewports[i].width;
        tmp->height = viewports[i].height;
        tmp->minDepth = viewports[i].minDepth;
        tmp->maxDepth = viewports[i].maxDepth;
    }

    g_Vk.cmdSetViewports(cmdBufferVk->handle, 0, count, viewportsVk);
}

void PAL_CALL cmdSetScissorsVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    VkRect2D* scissorsVk = nullptr;
    scissorsVk = palLinearAlloc(&cmdBufferVk->allocator, sizeof(VkRect2D) * count, 0);

    for (uint32_t i = 0; i < count; i++) {
        VkRect2D* tmp = &scissorsVk[i];
        tmp->offset.x = scissors[i].x;
        tmp->offset.y = scissors[i].y;
        tmp->extent.width = scissors[i].width;
        tmp->extent.height = scissors[i].height;
    }

    g_Vk.cmdSetScissors(cmdBufferVk->handle, 0, count, scissorsVk);
}

void PAL_CALL cmdBindVertexBuffersVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    VkBuffer* buffersVk = nullptr;
    buffersVk = palLinearAlloc(&cmdBufferVk->allocator, sizeof(VkBuffer) * count, 0);

    for (uint32_t i = 0; i < count; i++) {
        BufferVk* tmp = (BufferVk*)buffers[i];
        buffersVk[i] = tmp->handle;
    }

    g_Vk.cmdBindVertexBuffers(cmdBufferVk->handle, firstSlot, count, buffersVk, offsets);
}

void PAL_CALL cmdBindIndexBufferVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    BufferVk* bufferVk = (BufferVk*)buffer;
    VkIndexType bufferType = VK_INDEX_TYPE_UINT32;
    if (type == PAL_INDEX_TYPE_UINT16) {
        bufferType = VK_INDEX_TYPE_UINT16;
    }

    g_Vk.cmdBindIndexBuffer(cmdBufferVk->handle, bufferVk->handle, offset, bufferType);
}

void PAL_CALL cmdDrawVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    g_Vk.cmdDraw(cmdBufferVk->handle, vertexCount, instanceCount, firstVertex, firstInstance);
}

void PAL_CALL cmdDrawIndirectVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    BufferVk* bufferVk = (BufferVk*)buffer;
    uint32_t stride = sizeof(VkDrawIndirectCommand);
    g_Vk.cmdDrawIndirect(cmdBufferVk->handle, bufferVk->handle, 0, count, stride);
}

void PAL_CALL cmdDrawIndirectCountVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    BufferVk* bufferVk = (BufferVk*)buffer;
    BufferVk* countBufferVk = (BufferVk*)countBuffer;
    DeviceVk* device = cmdBufferVk->device;

    uint32_t stride = sizeof(VkDrawIndirectCommand);
    device->cmdDrawIndirectCount(
        cmdBufferVk->handle,
        bufferVk->handle,
        0,
        countBufferVk->handle,
        0,
        maxDrawCount,
        stride);
}

void PAL_CALL cmdDrawIndexedVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    g_Vk.cmdDrawIndexed(cmdBufferVk->handle, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
}

void PAL_CALL cmdDrawIndexedIndirectVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    BufferVk* bufferVk = (BufferVk*)buffer;
    uint32_t stride = sizeof(VkDrawIndexedIndirectCommand);
    g_Vk.cmdDrawIndexedIndirect(cmdBufferVk->handle, bufferVk->handle, 0, count, stride);
}

void PAL_CALL cmdDrawIndexedIndirectCountVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    BufferVk* bufferVk = (BufferVk*)buffer;
    BufferVk* countBufferVk = (BufferVk*)countBuffer;
    DeviceVk* device = cmdBufferVk->device;

    uint32_t stride = sizeof(VkDrawIndexedIndirectCommand);
    device->cmdDrawIndexedIndirectCount(
        cmdBufferVk->handle,
        bufferVk->handle,
        0,
        countBufferVk->handle,
        0,
        maxDrawCount,
        stride);
}

void PAL_CALL cmdAccelerationStructureBarrierVk(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info)
{
    (void)as;

    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    VkMemoryBarrier2KHR barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2_KHR;

    BarrierInfo old = barrierToVk(info->oldState);
    BarrierInfo new = barrierToVk(info->newState);

    barrier.srcStageMask = pipelineStagesToVk(info->srcStages);
    barrier.srcAccessMask = old.access;
    barrier.dstStageMask = pipelineStagesToVk(info->dstStages);
    barrier.dstAccessMask = new.access;

    VkDependencyInfo dependencyInfo = {0};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.memoryBarrierCount = 1;
    dependencyInfo.pMemoryBarriers = &barrier;
    cmdBufferVk->device->cmdPipelineBarrier(cmdBufferVk->handle, &dependencyInfo);
}

void PAL_CALL cmdImageBarrierVk(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    ImageVk* imageImpl = (ImageVk*)image;
    VkImageMemoryBarrier2KHR barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2_KHR;

    BarrierInfo old = barrierToVk(info->oldState);
    BarrierInfo new = barrierToVk(info->newState);
    if (old.layout != VK_IMAGE_LAYOUT_UNDEFINED) {
        if (new.layout == VK_IMAGE_LAYOUT_UNDEFINED) {
            new.layout = old.layout;
        }
    }

    barrier.srcStageMask = pipelineStagesToVk(info->srcStages);
    barrier.srcAccessMask = old.access;
    barrier.oldLayout = old.layout;
    barrier.dstStageMask = pipelineStagesToVk(info->dstStages);
    barrier.dstAccessMask = new.access;
    barrier.newLayout = new.layout;

    barrier.image = imageImpl->handle;
    barrier.subresourceRange.aspectMask = imageAspectToVk(subresourceRange->aspect);
    barrier.subresourceRange.baseArrayLayer = subresourceRange->startArrayLayer;
    barrier.subresourceRange.baseMipLevel = subresourceRange->startMipLevel;
    barrier.subresourceRange.layerCount = subresourceRange->layerArrayCount;
    barrier.subresourceRange.levelCount = subresourceRange->mipLevelCount;

    VkDependencyInfo dependencyInfo = {0};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.imageMemoryBarrierCount = 1;
    dependencyInfo.pImageMemoryBarriers = &barrier;
    cmdBufferVk->device->cmdPipelineBarrier(cmdBufferVk->handle, &dependencyInfo);
}

void PAL_CALL cmdImageOwnershipTransferVk(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    ImageVk* imageImpl = (ImageVk*)image;
    CommandBufferVk* srcCmdBufferVk = (CommandBufferVk*)srcCmdBuffer;
    CommandBufferVk* dstCmdBufferVk = (CommandBufferVk*)dstCmdBuffer;
    uint32_t srcQueueFamily = (uint32_t)srcCmdBufferVk->pool->queue->phyQueue->familyIndex;
    uint32_t dstQueueFamily = (uint32_t)dstCmdBufferVk->pool->queue->phyQueue->familyIndex;

    if (srcQueueFamily == dstQueueFamily) {
        PalBarrierInfo info = {0};
        info.oldState = srcUsageState;
        info.newState = srcUsageState;
        info.srcStages = srcPipelineStages;
        info.dstStages = srcPipelineStages;
        cmdImageBarrierVk(srcCmdBuffer, image, subresourceRange, &info);
        return;
    }

    VkImageSubresourceRange range = {0};
    range.aspectMask = imageAspectToVk(subresourceRange->aspect);
    range.baseArrayLayer = subresourceRange->startArrayLayer;
    range.baseMipLevel = subresourceRange->startMipLevel;
    range.layerCount = subresourceRange->layerArrayCount;
    range.levelCount = subresourceRange->mipLevelCount;

    BarrierInfo old = barrierToVk(srcUsageState);
    VkImageMemoryBarrier2KHR releaseBarrier = {0};
    releaseBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2_KHR;
    releaseBarrier.subresourceRange = range;
    releaseBarrier.image = imageImpl->handle;

    releaseBarrier.srcStageMask = pipelineStagesToVk(srcPipelineStages);
    releaseBarrier.srcAccessMask = old.access;
    releaseBarrier.oldLayout = old.layout;
    releaseBarrier.srcQueueFamilyIndex = srcQueueFamily;

    releaseBarrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
    releaseBarrier.dstAccessMask = VK_ACCESS_2_NONE;
    releaseBarrier.newLayout = old.layout;
    releaseBarrier.dstQueueFamilyIndex = dstQueueFamily;

    VkImageMemoryBarrier2KHR acquireBarrier = {0};
    acquireBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2_KHR;
    acquireBarrier.subresourceRange = range;
    acquireBarrier.image = imageImpl->handle;

    acquireBarrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
    acquireBarrier.srcAccessMask = VK_ACCESS_2_NONE;
    acquireBarrier.oldLayout = old.layout;
    acquireBarrier.srcQueueFamilyIndex = srcQueueFamily;

    acquireBarrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
    acquireBarrier.dstAccessMask = VK_ACCESS_2_NONE;
    acquireBarrier.newLayout = old.layout;
    acquireBarrier.dstQueueFamilyIndex = dstQueueFamily;

    VkDependencyInfo dependencyInfo = {0};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.imageMemoryBarrierCount = 1;
    dependencyInfo.pImageMemoryBarriers = &releaseBarrier;
    srcCmdBufferVk->device->cmdPipelineBarrier(srcCmdBufferVk->handle, &dependencyInfo);

    dependencyInfo.pImageMemoryBarriers = &acquireBarrier;
    dstCmdBufferVk->device->cmdPipelineBarrier(dstCmdBufferVk->handle, &dependencyInfo);
}

void PAL_CALL cmdBufferBarrierVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    BufferVk* bufferVk = (BufferVk*)buffer;
    VkBufferMemoryBarrier2KHR barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2_KHR;

    BarrierInfo old = barrierToVk(info->oldState);
    BarrierInfo new = barrierToVk(info->newState);

    barrier.srcStageMask = pipelineStagesToVk(info->srcStages);
    barrier.srcAccessMask = old.access;
    barrier.dstStageMask = pipelineStagesToVk(info->dstStages);
    barrier.dstAccessMask = new.access;

    barrier.buffer = bufferVk->handle;
    barrier.offset = 0;
    barrier.size = VK_WHOLE_SIZE;

    VkDependencyInfo dependencyInfo = {0};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.bufferMemoryBarrierCount = 1;
    dependencyInfo.pBufferMemoryBarriers = &barrier;
    cmdBufferVk->device->cmdPipelineBarrier(cmdBufferVk->handle, &dependencyInfo);
}

void PAL_CALL cmdBufferOwnershipTransferVk(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    BufferVk* bufferVk = (BufferVk*)buffer;
    CommandBufferVk* srcCmdBufferVk = (CommandBufferVk*)srcCmdBuffer;
    CommandBufferVk* dstCmdBufferVk = (CommandBufferVk*)dstCmdBuffer;
    uint32_t srcQueueFamily = (uint32_t)srcCmdBufferVk->pool->queue->phyQueue->familyIndex;
    uint32_t dstQueueFamily = (uint32_t)dstCmdBufferVk->pool->queue->phyQueue->familyIndex;

    if (srcQueueFamily == dstQueueFamily) {
        PalBarrierInfo info = {0};
        info.oldState = srcUsageState;
        info.newState = srcUsageState;
        info.srcStages = srcPipelineStages;
        info.dstStages = srcPipelineStages;
        cmdBufferBarrierVk(srcCmdBuffer, buffer, &info);
        return;
    }

    BarrierInfo old = barrierToVk(srcUsageState);
    VkBufferMemoryBarrier2KHR releaseBarrier = {0};
    releaseBarrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2_KHR;
    releaseBarrier.buffer = bufferVk->handle;
    releaseBarrier.offset = 0;
    releaseBarrier.size = VK_WHOLE_SIZE;
    releaseBarrier.srcStageMask = pipelineStagesToVk(srcPipelineStages);
    releaseBarrier.srcAccessMask = old.access;
    releaseBarrier.srcQueueFamilyIndex = srcQueueFamily;

    releaseBarrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
    releaseBarrier.dstAccessMask = VK_ACCESS_2_NONE;
    releaseBarrier.dstQueueFamilyIndex = dstQueueFamily;

    VkBufferMemoryBarrier2KHR acquireBarrier = {0};
    acquireBarrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2_KHR;
    acquireBarrier.buffer = bufferVk->handle;
    acquireBarrier.offset = 0;
    acquireBarrier.size = VK_WHOLE_SIZE;
    acquireBarrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
    acquireBarrier.srcAccessMask = VK_ACCESS_2_NONE;
    acquireBarrier.srcQueueFamilyIndex = srcQueueFamily;

    acquireBarrier.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
    acquireBarrier.dstAccessMask = VK_ACCESS_2_NONE;
    acquireBarrier.dstQueueFamilyIndex = dstQueueFamily;

    VkDependencyInfo dependencyInfo = {0};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.bufferMemoryBarrierCount = 1;
    dependencyInfo.pBufferMemoryBarriers = &releaseBarrier;
    srcCmdBufferVk->device->cmdPipelineBarrier(srcCmdBufferVk->handle, &dependencyInfo);

    dependencyInfo.pBufferMemoryBarriers = &acquireBarrier;
    dstCmdBufferVk->device->cmdPipelineBarrier(dstCmdBufferVk->handle, &dependencyInfo);
}

void PAL_CALL cmdDispatchVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    g_Vk.cmdDispatch(cmdBufferVk->handle, groupCountX, groupCountY, groupCountZ);
}

void PAL_CALL cmdDispatchBaseVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t baseGroupX,
    uint32_t baseGroupY,
    uint32_t baseGroupZ,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;

    device->cmdDispatchBase(
        cmdBufferVk->handle,
        baseGroupX,
        baseGroupY,
        baseGroupZ,
        groupCountX,
        groupCountY,
        groupCountZ);
}

void PAL_CALL cmdDispatchIndirectVk(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    BufferVk* bufferVk = (BufferVk*)buffer;
    g_Vk.cmdDispatchIndirect(cmdBufferVk->handle, bufferVk->handle, 0);
}

void PAL_CALL cmdTraceRaysVk(
    PalCommandBuffer* cmdBuffer,
    PalShaderBindingTable* sbt,
    uint32_t raygenIndex,
    uint32_t width,
    uint32_t height,
    uint32_t depth)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    ShaderBindingTableVk* sbtVk = (ShaderBindingTableVk*)sbt;

    VkStridedDeviceAddressRegionKHR raygenAddress = {0};
    raygenAddress.size = sbtVk->raygen.region.size;
    raygenAddress.stride = sbtVk->raygen.region.stride;
    raygenAddress.deviceAddress = sbtVk->baseAddress + raygenIndex * sbtVk->raygen.region.stride;

    commitShaderbindingTableUpdate(cmdBufferVk, sbtVk);

    cmdBufferVk->device->cmdTraceRays(
        cmdBufferVk->handle,
        &raygenAddress,
        &sbtVk->miss.region,
        &sbtVk->hit.region,
        &sbtVk->callable.region,
        width,
        height,
        depth);
}

void PAL_CALL cmdTraceRaysIndirectVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t raygenIndex,
    PalShaderBindingTable* sbt,
    PalBuffer* buffer)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    ShaderBindingTableVk* sbtVk = (ShaderBindingTableVk*)sbt;
    BufferVk* bufferVk = (BufferVk*)buffer;

    PalDeviceAddress address = sbtVk->baseAddress + raygenIndex * sbtVk->raygen.region.stride;
    sbtVk->raygen.region.deviceAddress = address;

    commitShaderbindingTableUpdate(cmdBufferVk, sbtVk);

    VkBufferCopy copyRegion = {0};
    copyRegion.size = sizeof(VkTraceRaysIndirectCommandKHR);
    g_Vk.cmdCopyBuffer(cmdBufferVk->handle, bufferVk->handle, cmdBufferVk->buffer, 1, &copyRegion);

    VkBufferMemoryBarrier2KHR barrier = {0};
    barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2_KHR;
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT_KHR;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT_KHR;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
    barrier.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT_KHR;

    barrier.buffer = cmdBufferVk->buffer;
    barrier.offset = 0;
    barrier.size = VK_WHOLE_SIZE;

    VkDependencyInfo dependencyInfo = {0};
    dependencyInfo.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependencyInfo.bufferMemoryBarrierCount = 1;
    dependencyInfo.pBufferMemoryBarriers = &barrier;
    cmdBufferVk->device->cmdPipelineBarrier(cmdBufferVk->handle, &dependencyInfo);

    VkDeviceAddress bufAddress = 0;
    VkBufferDeviceAddressInfoKHR bufferInfo = {0};
    bufferInfo.buffer = cmdBufferVk->buffer;
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO_KHR;
    bufAddress = cmdBufferVk->device->getBufferAddress(cmdBufferVk->device->handle, &bufferInfo);

    cmdBufferVk->device->cmdTraceRaysIndirect(
        cmdBufferVk->handle,
        &sbtVk->raygen.region,
        &sbtVk->miss.region,
        &sbtVk->hit.region,
        &sbtVk->callable.region,
        bufAddress);
}

void PAL_CALL cmdBindDescriptorSetVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    PipelineVk* pipeline = cmdBufferVk->pipeline;
    DescriptorSetVk* setImpl = (DescriptorSetVk*)set;

    g_Vk.cmdBindDescriptorSets(
        cmdBufferVk->handle,
        pipeline->bindPoint,
        pipeline->layout,
        setIndex,
        1,
        &setImpl->handle,
        0,
        nullptr);
}

void PAL_CALL cmdPushConstantsVk(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    PipelineVk* pipeline = cmdBufferVk->pipeline;

    g_Vk.cmdPushConstants(
        cmdBufferVk->handle,
        pipeline->layout,
        cmdBufferVk->device->shaderStages,
        offset,
        size,
        value);
}

void PAL_CALL cmdSetCullModeVk(
    PalCommandBuffer* cmdBuffer,
    PalCullMode cullMode)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;

    VkCullModeFlags cullModeVk = 0;
    switch (cullMode) {
    case PAL_CULL_MODE_BACK:
        cullModeVk = VK_CULL_MODE_BACK_BIT;
        break;

    case PAL_CULL_MODE_FRONT:
        cullModeVk = VK_CULL_MODE_FRONT_BIT;
        break;

    case PAL_CULL_MODE_NONE:
        cullModeVk = VK_CULL_MODE_NONE;
        break;
    }

    device->cmdSetCullMode(cmdBufferVk->handle, cullModeVk);
}

void PAL_CALL cmdSetFrontFaceVk(
    PalCommandBuffer* cmdBuffer,
    PalFrontFace frontFace)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;
    VkFrontFace frontFaceVk = 0;

    switch (frontFace) {
    case PAL_FRONT_FACE_CLOCKWISE:
        frontFaceVk = VK_FRONT_FACE_CLOCKWISE;
        break;

    case PAL_FRONT_FACE_COUNTER_CLOCKWISE:
        frontFaceVk = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        break;
    }

    device->cmdSetFrontFace(cmdBufferVk->handle, frontFaceVk);
}

void PAL_CALL cmdSetPrimitiveTopologyVk(
    PalCommandBuffer* cmdBuffer,
    PalPrimitiveTopology topology)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;
    VkPrimitiveTopology topologyVk = 0;

    switch (topology) {
    case PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST: {
        topologyVk = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP: {
        topologyVk = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_LINE_LIST: {
        topologyVk = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_LINE_STRIP: {
        topologyVk = VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_POINT_LIST: {
        topologyVk = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
        break;
    }
    }

    device->cmdSetPrimitiveTopology(cmdBufferVk->handle, topologyVk);
}

void PAL_CALL cmdSetDepthTestEnableVk(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;
    device->cmdSetDepthTestEnable(cmdBufferVk->handle, enable);
}

void PAL_CALL cmdSetDepthWriteEnableVk(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;
    device->cmdSetDepthWriteEnable(cmdBufferVk->handle, enable);
}

void PAL_CALL cmdSetStencilOpVk(
    PalCommandBuffer* cmdBuffer,
    PalStencilFaceFlags faceMask,
    PalStencilOp failOp,
    PalStencilOp passOp,
    PalStencilOp depthFailOp,
    PalCompareOp compareOp)
{
    CommandBufferVk* cmdBufferVk = (CommandBufferVk*)cmdBuffer;
    DeviceVk* device = cmdBufferVk->device;
    VkStencilFaceFlags faceFlags = 0;

    if (faceMask & PAL_STENCIL_FACE_FLAG_BACK) {
        faceFlags |= VK_STENCIL_FACE_BACK_BIT;
    }

    if (faceMask & PAL_STENCIL_FACE_FLAG_FRONT) {
        faceFlags |= VK_STENCIL_FACE_FRONT_BIT;
    }

    VkStencilOp failOpImpl = stencilOpToVk(failOp);
    VkStencilOp passOpImpl = stencilOpToVk(passOp);
    VkStencilOp depthFailOpImpl = stencilOpToVk(depthFailOp);
    VkCompareOp compareOpImpl = compareOpToVk(compareOp);

    device->cmdSetStencilOp(cmdBufferVk->handle, faceFlags, failOpImpl, passOpImpl, depthFailOpImpl, compareOpImpl);
}

#endif // PAL_HAS_VULKAN_BACKEND