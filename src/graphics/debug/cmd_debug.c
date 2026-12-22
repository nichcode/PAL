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
#include "pal2/core/log.h"
#include "pal2/graphics/cmd.h"
#include <string.h>

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalBool checkPrimaryAndRecording(
    CommandBufferDebug* cmdBuffer,
    DebugVuid notPrimaryVuid,
    DebugVuid notRecordingVuid)
{
    if (cmdBuffer->type != PAL_COMMAND_BUFFER_TYPE_PRIMARY) {
        DEBUG_LOG_ERROR(notPrimaryVuid, "\n  [cmdBuffer=%p]\n  [type=%u]", (const void*)cmdBuffer, cmdBuffer->type);
        return PAL_FALSE;
    }

    if (cmdBuffer->state != COMMAND_BUFFER_STATE_RECORDING) {
        DEBUG_LOG_ERROR(notRecordingVuid, "\n  [cmdBuffer=%p]\n  [state=%u]", (const void*)cmdBuffer, cmdBuffer->state);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool checkRecording(
    CommandBufferDebug* cmdBuffer,
    DebugVuid notRecordingVuid)
{
    if (cmdBuffer->state != COMMAND_BUFFER_STATE_RECORDING) {
        DEBUG_LOG_ERROR(notRecordingVuid, "\n  [cmdBuffer=%p]\n  [state=%u]", (const void*)cmdBuffer, cmdBuffer->state);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool checkBoundPipeline(
    CommandBufferDebug* cmdBuffer,
    PipelineBindPoint bindPoint,
    DebugVuid notBoundVuid)
{
    PipelineDebug* pipeline = nullptr;
    if (bindPoint == PIPELINE_BIND_POINT_GRAPHICS) {
        pipeline = cmdBuffer->boundGraphicsPipeline;
    } else if (bindPoint == PIPELINE_BIND_POINT_COMPUTE) {
        pipeline = cmdBuffer->boundComputePipeline;
    } else if (bindPoint == PIPELINE_BIND_POINT_RAY_TRACING) {
        pipeline = cmdBuffer->boundRayTracingPipeline;
    }

    if (!pipeline) {
        DEBUG_LOG_ERROR(notBoundVuid, "\n  [cmdBuffer=%p]", (const void*)cmdBuffer);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool checkFeatureEnabled(
    CommandBufferDebug* cmdBuffer,
    PalAdapterFeatures feature,
    DebugVuid notEnabledVuid)
{
    DeviceDebug* deviceDebug = cmdBuffer->base.device;
    if ((deviceDebug->enabledFeatures & feature) == 0) {
        DEBUG_LOG_ERROR(
            notEnabledVuid,
            "\n  [cmdBuffer=%p]\n  [device=%p]",
            (const void*)cmdBuffer,
            (const void*)deviceDebug);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool checkIndirectBuffer(
    PalBuffer* buffer,
    DebugVuid missingUsageVuid)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    if ((bufferDebug->usages & PAL_BUFFER_USAGE_INDIRECT) == 0) {
        DEBUG_LOG_ERROR(missingUsageVuid, "\n  [buffer=%p]\n  [usages=0x%x]", (const void*)buffer, bufferDebug->usages);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool isRenderingLayoutCompatible(
    const PalRenderingLayoutInfo* a,
    const PalRenderingLayoutInfo* b)
{
    // clang-format off
    if (a->colorAttachmentCount != b->colorAttachmentCount                 || 
        a->viewCount != b->viewCount                                       ||
        a->sampleCount != b->sampleCount                                   || 
        a->depthStencilAttachmentFormat != b->depthStencilAttachmentFormat ||
        a->fragmentShadingRateAttachmentFormat != b->fragmentShadingRateAttachmentFormat) {
        return PAL_FALSE;
    }
    // clang-format on

    for (uint32_t i = 0; i < a->colorAttachmentCount; i++) {
        if (a->colorAttachmentsFormat[i] != b->colorAttachmentsFormat[i]) {
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL cmdBeginDebug(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_BEGIN_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;

    if (cmdBufferDebug->state != COMMAND_BUFFER_STATE_INITIAL && cmdBufferDebug->state != COMMAND_BUFFER_STATE_RESET) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_BEGIN_CMDBUFFER_NOT_INITIAL_OR_RESET,
            "\n  [cmdBuffer=%p]\n  [state=%u]",
            (const void*)cmdBuffer,
            cmdBufferDebug->state);
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (cmdBufferDebug->secondaryRenderingInfo.colorAttachmentsFormat) {
        palFree(g_Debug.allocator, cmdBufferDebug->secondaryRenderingInfo.colorAttachmentsFormat);
    }
    memset(&cmdBufferDebug->secondaryRenderingInfo, 0, sizeof(PalRenderingLayoutInfo));

    if (cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat) {
        palFree(g_Debug.allocator, cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat);
    }
    memset(&cmdBufferDebug->activeRenderingInfo, 0, sizeof(PalRenderingLayoutInfo));

    cmdBufferDebug->hasSecondaryRenderingInfo = PAL_FALSE;
    if (cmdBufferDebug->type == PAL_COMMAND_BUFFER_TYPE_SECONDARY && info != nullptr) {
        cmdBufferDebug->hasSecondaryRenderingInfo = PAL_TRUE;
        cmdBufferDebug->secondaryRenderingInfo = *info;
        cmdBufferDebug->secondaryRenderingInfo.colorAttachmentsFormat = nullptr;

        if (info->colorAttachmentCount > 0 && info->colorAttachmentsFormat) {
            size_t formatsSize = sizeof(PalFormat) * (size_t)info->colorAttachmentCount;
            PalFormat* formats = palAllocate(g_Debug.allocator, formatsSize, 0);
            if (!formats) {
                LEAVE_DEBUG_OBJECT(cmdBufferDebug);
                return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
            }

            memcpy(formats, info->colorAttachmentsFormat, formatsSize);
            cmdBufferDebug->secondaryRenderingInfo.colorAttachmentsFormat = formats;
        }
    }

    PalResult result = inner->backend->vtbl1->cmdBegin(inner, info);
    if (result == PAL_RESULT_SUCCESS) {
        cmdBufferDebug->state = COMMAND_BUFFER_STATE_RECORDING;
        cmdBufferDebug->boundGraphicsPipeline = nullptr;
        cmdBufferDebug->boundComputePipeline = nullptr;
        cmdBufferDebug->boundRayTracingPipeline = nullptr;
        cmdBufferDebug->isInsideRenderingPass = PAL_FALSE;
    }

    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
    return result;
}

PalResult PAL_CALL cmdEndDebug(PalCommandBuffer* cmdBuffer)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_END_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_END_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = inner->backend->vtbl1->cmdEnd(inner);
    if (result == PAL_RESULT_SUCCESS) {
        cmdBufferDebug->state = COMMAND_BUFFER_STATE_EXECUTABLE;
    }

    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
    return result;
}

void PAL_CALL cmdExecuteCommandBufferDebug(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer)
{
    CommandBufferDebug* primaryDebug = (CommandBufferDebug*)primaryCmdBuffer;
    CommandBufferDebug* secondaryDebug = (CommandBufferDebug*)secondaryCmdBuffer;

    ENTER_DEBUG_OBJECT(
        primaryDebug,
        DEBUG_VUID_CMD_EXECUTE_COMMAND_BUFFER_PRIMARY_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [primaryCmdBuffer=%p]",
        (const void*)primaryCmdBuffer);

    if (!checkPrimaryAndRecording(
            primaryDebug,
            DEBUG_VUID_CMD_EXECUTE_COMMAND_BUFFER_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_EXECUTE_COMMAND_BUFFER_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(primaryDebug);
        return;
    }

    if (secondaryDebug->type != PAL_COMMAND_BUFFER_TYPE_SECONDARY) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_EXECUTE_COMMAND_BUFFER_CMDBUFFER_NOT_SECONDARY,
            "\n  [secondaryCmdBuffer=%p]\n  [type=%u]",
            (const void*)secondaryCmdBuffer,
            secondaryDebug->type);
        LEAVE_DEBUG_OBJECT(primaryDebug);
        return;
    }

    if (secondaryDebug->state != COMMAND_BUFFER_STATE_EXECUTABLE) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_EXECUTE_COMMAND_BUFFER_CMDBUFFER_NOT_EXECUTABLE,
            "\n  [secondaryCmdBuffer=%p]\n  [state=%u]",
            (const void*)secondaryCmdBuffer,
            secondaryDebug->state);
        LEAVE_DEBUG_OBJECT(primaryDebug);
        return;
    }

    if (secondaryDebug->hasSecondaryRenderingInfo) {
        if (!primaryDebug->isInsideRenderingPass ||
            !isRenderingLayoutCompatible(&primaryDebug->activeRenderingInfo, &secondaryDebug->secondaryRenderingInfo)) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_CMD_EXECUTE_COMMAND_BUFFER_SECONDARY_CMDBUFFER_RENDER_PASS_MISMATCH,
                "\n  [primaryCmdBuffer=%p]\n  [secondaryCmdBuffer=%p]",
                (const void*)primaryCmdBuffer,
                (const void*)secondaryCmdBuffer);
            LEAVE_DEBUG_OBJECT(primaryDebug);
            return;
        }

    } else if (primaryDebug->isInsideRenderingPass) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_EXECUTE_COMMAND_BUFFER_SECONDARY_CMDBUFFER_OUTSIDE_RENDER_PASS,
            "\n  [primaryCmdBuffer=%p]\n  [secondaryCmdBuffer=%p]",
            (const void*)primaryCmdBuffer,
            (const void*)secondaryCmdBuffer);
        LEAVE_DEBUG_OBJECT(primaryDebug);
        return;
    }

    PalCommandBuffer* primaryInner = primaryDebug->base.inner;
    PalCommandBuffer* secondaryInner = secondaryDebug->base.inner;
    primaryInner->backend->vtbl1->cmdExecuteCommandBuffer(primaryInner, secondaryInner);
    LEAVE_DEBUG_OBJECT(primaryDebug);
}

void PAL_CALL cmdSetFragmentShadingRateDebug(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_SET_FRAGMENT_SHADING_RATE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_SET_FRAGMENT_SHADING_RATE_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_SET_FRAGMENT_SHADING_RATE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE,
            DEBUG_VUID_CMD_SET_FRAGMENT_SHADING_RATE_FRAGMENT_SHADING_RATE_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdSetFragmentShadingRate(inner, state);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDrawMeshTasksDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DRAW_MESH_TASKS_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_MESH_SHADER,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_MESH_SHADER_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDrawMeshTasks(inner, groupCountX, groupCountY, groupCountZ);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDrawMeshTasksIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_MESH_SHADER,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_MESH_SHADER_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_INDIRECT_DRAW_MESH_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(buffer, DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDrawMeshTasksIndirect(inner, bufferDebug->base.inner, drawCount);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDrawMeshTasksIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    BufferDebug* countBufferDebug = (BufferDebug*)countBuffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_COUNT_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_COUNT_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_COUNT_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_MESH_SHADER,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_COUNT_MESH_SHADER_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH_COUNT,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_COUNT_INDIRECT_DRAW_MESH_COUNT_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_COUNT_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(buffer, DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_COUNT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(
            countBuffer,
            DEBUG_VUID_CMD_DRAW_MESH_TASKS_INDIRECT_COUNT_COUNT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDrawMeshTasksIndirectCount(
        inner,
        bufferDebug->base.inner,
        countBufferDebug->base.inner,
        maxDrawCount);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdBuildAccelerationStructureDebug(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_BUILD_ACCELERATION_STRUCTURE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    PalAccelerationStructure* innerDstAs = nullptr;
    PalAccelerationStructure* innerSrcAs = nullptr;

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_BUILD_ACCELERATION_STRUCTURE_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_BUILD_ACCELERATION_STRUCTURE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_RAY_TRACING,
            DEBUG_VUID_CMD_BUILD_ACCELERATION_STRUCTURE_RAY_TRACING_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalAccelerationStructureBuildInfo innerCreateInfo = {0};
    innerCreateInfo.buildHints = info->buildHints;
    innerCreateInfo.buildMode = info->buildMode;
    innerCreateInfo.count = info->count;
    innerCreateInfo.instanceBufferAddress = info->instanceBufferAddress;
    innerCreateInfo.scratchBufferAddress = info->scratchBufferAddress;
    innerCreateInfo.type = info->type;
    innerCreateInfo.geometries = info->geometries;

    if (info->dst) {
        AccelerationStructureDebug* tmp = (AccelerationStructureDebug*)info->dst;
        innerDstAs = tmp->base.inner;
    }

    if (info->src) {
        AccelerationStructureDebug* tmp = (AccelerationStructureDebug*)info->src;
        innerSrcAs = tmp->base.inner;
    }

    innerCreateInfo.src = innerSrcAs;
    innerCreateInfo.dst = innerDstAs;
    inner->backend->vtbl1->cmdBuildAccelerationStructure(inner, &innerCreateInfo);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdBeginRenderingDebug(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_BEGIN_RENDERING_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_BEGIN_RENDERING_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_BEGIN_RENDERING_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    PalRenderingInfo innerInfo = *info;

    PalAttachmentDesc* innerColorAttachments = nullptr;
    PalAttachmentDesc innerDepthStencil = {0};

    if (info->colorAttachmentCount > 0 && info->colorAttachments) {
        size_t size = sizeof(PalAttachmentDesc) * (size_t)info->colorAttachmentCount;
        innerColorAttachments = palAllocate(g_Debug.allocator, size, 0);
        if (!innerColorAttachments) {
#ifndef NDEBUG
            palLog(nullptr, "Failed to allocate temporary PalAttachmentDesc array for debug layer");
#endif // NDEBUG
            LEAVE_DEBUG_OBJECT(cmdBufferDebug);
            return;
        }

        for (uint32_t i = 0; i < info->colorAttachmentCount; i++) {
            innerColorAttachments[i] = info->colorAttachments[i];
            if (info->colorAttachments[i].imageView) {
                ImageViewDebug* viewDebug = (ImageViewDebug*)info->colorAttachments[i].imageView;
                innerColorAttachments[i].imageView = viewDebug->base.inner;
            }
            if (info->colorAttachments[i].resolveImageView) {
                ImageViewDebug* resolveDebug = (ImageViewDebug*)info->colorAttachments[i].resolveImageView;
                innerColorAttachments[i].resolveImageView = resolveDebug->base.inner;
            }
        }
        innerInfo.colorAttachments = innerColorAttachments;
    }

    if (info->depthStencilAttachment) {
        innerDepthStencil = *info->depthStencilAttachment;
        if (info->depthStencilAttachment->imageView) {
            ImageViewDebug* viewDebug = (ImageViewDebug*)info->depthStencilAttachment->imageView;
            innerDepthStencil.imageView = viewDebug->base.inner;
        }
        if (info->depthStencilAttachment->resolveImageView) {
            ImageViewDebug* resolveDebug = (ImageViewDebug*)info->depthStencilAttachment->resolveImageView;
            innerDepthStencil.resolveImageView = resolveDebug->base.inner;
        }
        innerInfo.depthStencilAttachment = &innerDepthStencil;
    }

    if (info->fragmentShadingRateImageView) {
        ImageViewDebug* fsrViewDebug = (ImageViewDebug*)info->fragmentShadingRateImageView;
        innerInfo.fragmentShadingRateImageView = fsrViewDebug->base.inner;
    }

    inner->backend->vtbl1->cmdBeginRendering(inner, &innerInfo);

    if (innerColorAttachments) {
        palFree(g_Debug.allocator, innerColorAttachments);
    }

    if (cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat) {
        palFree(g_Debug.allocator, cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat);
        memset(&cmdBufferDebug->activeRenderingInfo, 0, sizeof(PalRenderingLayoutInfo));
    }

    cmdBufferDebug->isInsideRenderingPass = PAL_TRUE;
    cmdBufferDebug->activeRenderingInfo.colorAttachmentCount = info->colorAttachmentCount;
    cmdBufferDebug->activeRenderingInfo.viewCount = info->viewCount;
    cmdBufferDebug->activeRenderingInfo.flags = info->flags;
    cmdBufferDebug->activeRenderingInfo.sampleCount = PAL_SAMPLE_COUNT_1;

    if (info->colorAttachmentCount > 0 && info->colorAttachments) {
        size_t formatsSize = sizeof(PalFormat) * (size_t)info->colorAttachmentCount;
        PalFormat* formats = palAllocate(g_Debug.allocator, formatsSize, 0);

        if (formats) {
            for (uint32_t i = 0; i < info->colorAttachmentCount; i++) {
                if (info->colorAttachments[i].imageView) {
                    ImageViewDebug* viewDebug = (ImageViewDebug*)info->colorAttachments[i].imageView;
                    formats[i] = viewDebug->format;
                    if (i == 0) {
                        cmdBufferDebug->activeRenderingInfo.sampleCount = viewDebug->sampleCount;
                    }
                } else {
                    formats[i] = PAL_FORMAT_UNDEFINED;
                }
            }
            cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat = formats;
        }
    }

    if (info->depthStencilAttachment && info->depthStencilAttachment->imageView) {
        ImageViewDebug* dsViewDebug = (ImageViewDebug*)info->depthStencilAttachment->imageView;
        cmdBufferDebug->activeRenderingInfo.depthStencilAttachmentFormat = dsViewDebug->format;
        if (info->colorAttachmentCount == 0) {
            cmdBufferDebug->activeRenderingInfo.sampleCount = dsViewDebug->sampleCount;
        }
    }

    if (info->fragmentShadingRateImageView) {
        ImageViewDebug* fsrViewDebug = (ImageViewDebug*)info->fragmentShadingRateImageView;
        cmdBufferDebug->activeRenderingInfo.fragmentShadingRateAttachmentFormat = fsrViewDebug->format;
    }

    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdEndRenderingDebug(PalCommandBuffer* cmdBuffer)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_END_RENDERING_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_END_RENDERING_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_END_RENDERING_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdEndRendering(inner);
    cmdBufferDebug->isInsideRenderingPass = PAL_FALSE;

    if (cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat) {
        palFree(g_Debug.allocator, cmdBufferDebug->activeRenderingInfo.colorAttachmentsFormat);
        memset(&cmdBufferDebug->activeRenderingInfo, 0, sizeof(PalRenderingLayoutInfo));
    }

    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdCopyBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* dstDebug = (BufferDebug*)dst;
    BufferDebug* srcDebug = (BufferDebug*)src;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_COPY_BUFFER_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_COPY_BUFFER_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_COPY_BUFFER_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdCopyBuffer(inner, dstDebug->base.inner, srcDebug->base.inner, copyInfo);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdCopyBufferToImageDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ImageDebug* dstImageDebug = (ImageDebug*)dstImage;
    BufferDebug* srcBufferDebug = (BufferDebug*)srcBuffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_COPY_BUFFER_TO_IMAGE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_COPY_BUFFER_TO_IMAGE_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_COPY_BUFFER_TO_IMAGE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdCopyBufferToImage(inner, dstImageDebug->base.inner, srcBufferDebug->base.inner, copyInfo);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdCopyImageDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ImageDebug* dstDebug = (ImageDebug*)dst;
    ImageDebug* srcDebug = (ImageDebug*)src;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_COPY_IMAGE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_COPY_IMAGE_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_COPY_IMAGE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdCopyImage(inner, dstDebug->base.inner, srcDebug->base.inner, copyInfo);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdCopyImageToBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* dstBufferDebug = (BufferDebug*)dstBuffer;
    ImageDebug* srcImageDebug = (ImageDebug*)srcImage;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_COPY_IMAGE_TO_BUFFER_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_COPY_IMAGE_TO_BUFFER_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_COPY_IMAGE_TO_BUFFER_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdCopyImageToBuffer(inner, dstBufferDebug->base.inner, srcImageDebug->base.inner, copyInfo);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdBindPipelineDebug(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    PipelineDebug* pipelineDebug = (PipelineDebug*)pipeline;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_BIND_PIPELINE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_BIND_PIPELINE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (pipelineDebug->bindPoint == PIPELINE_BIND_POINT_GRAPHICS) {
        cmdBufferDebug->boundGraphicsPipeline = pipelineDebug;
    } else if (pipelineDebug->bindPoint == PIPELINE_BIND_POINT_COMPUTE) {
        cmdBufferDebug->boundComputePipeline = pipelineDebug;
    } else if (pipelineDebug->bindPoint == PIPELINE_BIND_POINT_RAY_TRACING) {
        cmdBufferDebug->boundRayTracingPipeline = pipelineDebug;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdBindPipeline(inner, pipelineDebug->base.inner);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdSetViewportDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_SET_VIEWPORT_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_SET_VIEWPORT_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_SET_VIEWPORT_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdSetViewport(inner, count, viewports);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdSetScissorsDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_SET_SCISSORS_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_SET_SCISSORS_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_SET_SCISSORS_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdSetScissors(inner, count, scissors);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdBindVertexBuffersDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_BIND_VERTEX_BUFFERS_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_BIND_VERTEX_BUFFERS_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_BIND_VERTEX_BUFFERS_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    if (count == 0 || !buffers) {
        inner->backend->vtbl1->cmdBindVertexBuffers(inner, firstSlot, count, nullptr, offsets);
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalBuffer* stackBuffers[16];
    PalBuffer** innerBuffers = stackBuffers;
    PalBool heapAllocated = PAL_FALSE;

    if (count > 16) {
        innerBuffers = palAllocate(g_Debug.allocator, sizeof(PalBuffer*) * (size_t)count, 0);
        if (!innerBuffers) {
#ifndef NDEBUG
            palLog(nullptr, "Failed to allocate temporary PalBuffer* array for debug layer");
#endif // NDEBUG
            LEAVE_DEBUG_OBJECT(cmdBufferDebug);
            return;
        }
        heapAllocated = PAL_TRUE;
    }

    for (uint32_t i = 0; i < count; i++) {
        BufferDebug* bufDebug = (BufferDebug*)buffers[i];
        innerBuffers[i] = bufDebug ? bufDebug->base.inner : nullptr;
    }

    inner->backend->vtbl1->cmdBindVertexBuffers(inner, firstSlot, count, innerBuffers, offsets);

    if (heapAllocated) {
        palFree(g_Debug.allocator, innerBuffers);
    }

    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdBindIndexBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_BIND_INDEX_BUFFER_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_BIND_INDEX_BUFFER_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_BIND_INDEX_BUFFER_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdBindIndexBuffer(inner, bufferDebug->base.inner, offset, type);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDrawDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DRAW_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_DRAW_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(cmdBufferDebug, PIPELINE_BIND_POINT_GRAPHICS, DEBUG_VUID_CMD_DRAW_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDraw(inner, vertexCount, instanceCount, firstVertex, firstInstance);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDrawIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DRAW_INDIRECT_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_DRAW_INDIRECT_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_INDIRECT_DRAW,
            DEBUG_VUID_CMD_DRAW_INDIRECT_INDIRECT_DRAW_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_DRAW_INDIRECT_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(buffer, DEBUG_VUID_CMD_DRAW_INDIRECT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDrawIndirect(inner, bufferDebug->base.inner, count);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDrawIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    BufferDebug* countBufferDebug = (BufferDebug*)countBuffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT,
            DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_INDIRECT_DRAW_COUNT_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(buffer, DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(countBuffer, DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_COUNT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDrawIndirectCount(
        inner,
        bufferDebug->base.inner,
        countBufferDebug->base.inner,
        maxDrawCount);

    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDrawIndexedDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DRAW_INDEXED_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_DRAW_INDEXED_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_DRAW_INDEXED_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDrawIndexed(inner, indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDrawIndexedIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_INDIRECT_DRAW,
            DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_INDIRECT_DRAW_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(buffer, DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDrawIndexedIndirect(inner, bufferDebug->base.inner, count);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDrawIndexedIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    BufferDebug* countBufferDebug = (BufferDebug*)countBuffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_COUNT_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_COUNT_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_COUNT_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT,
            DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_COUNT_INDIRECT_DRAW_COUNT_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_GRAPHICS,
            DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_COUNT_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(buffer, DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_COUNT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(
            countBuffer,
            DEBUG_VUID_CMD_DRAW_INDEXED_INDIRECT_COUNT_COUNT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDrawIndexedIndirectCount(
        inner,
        bufferDebug->base.inner,
        countBufferDebug->base.inner,
        maxDrawCount);

    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdAccelerationStructureBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    AccelerationStructureDebug* asDebug = (AccelerationStructureDebug*)as;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_ACCELERATION_STRUCTURE_BARRIER_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_ACCELERATION_STRUCTURE_BARRIER_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_ACCELERATION_STRUCTURE_BARRIER_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_RAY_TRACING,
            DEBUG_VUID_CMD_ACCELERATION_STRUCTURE_BARRIER_RAY_TRACING_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdAccelerationStructureBarrier(inner, asDebug->base.inner, info);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdImageBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ImageDebug* imageDebug = (ImageDebug*)image;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_IMAGE_BARRIER_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_IMAGE_BARRIER_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_IMAGE_BARRIER_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdImageBarrier(inner, imageDebug->base.inner, subresourceRange, info);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdImageOwnershipTransferDebug(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    CommandBufferDebug* srcDebug = (CommandBufferDebug*)srcCmdBuffer;
    CommandBufferDebug* dstDebug = (CommandBufferDebug*)dstCmdBuffer;

    ENTER_DEBUG_OBJECT(
        srcDebug,
        DEBUG_VUID_CMD_IMAGE_OWNERSHIP_TRANSFER_SRC_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [srcCmdBuffer=%p]",
        (const void*)srcCmdBuffer);

    ENTER_DEBUG_OBJECT(
        dstDebug,
        DEBUG_VUID_CMD_IMAGE_OWNERSHIP_TRANSFER_DST_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [dstCmdBuffer=%p]",
        (const void*)dstCmdBuffer);

    ImageDebug* imageDebug = (ImageDebug*)image;
    AdapterDebug* adapterDebug = srcDebug->base.device->adapter;

    if (adapterDebug->info.vtableVersion < PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_IMAGE_OWNERSHIP_TRANSFER_VTABLE_VERSION_UNSUPPORTED,
            "\n  [srcCmdBuffer=%p]\n  [vtableVersion=%u]",
            (const void*)srcCmdBuffer,
            adapterDebug->info.vtableVersion);

        LEAVE_DEBUG_OBJECT(dstDebug);
        LEAVE_DEBUG_OBJECT(srcDebug);
        return;
    }

    if (srcDebug->type != PAL_COMMAND_BUFFER_TYPE_PRIMARY || dstDebug->type != PAL_COMMAND_BUFFER_TYPE_PRIMARY) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_IMAGE_OWNERSHIP_TRANSFER_CMDBUFFER_NOT_PRIMARY,
            "\n  [srcCmdBuffer=%p]\n  [dstCmdBuffer=%p]",
            (const void*)srcCmdBuffer,
            (const void*)dstCmdBuffer);

        LEAVE_DEBUG_OBJECT(dstDebug);
        LEAVE_DEBUG_OBJECT(srcDebug);
        return;
    }

    if (srcDebug->state != COMMAND_BUFFER_STATE_RECORDING || dstDebug->state != COMMAND_BUFFER_STATE_RECORDING) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_IMAGE_OWNERSHIP_TRANSFER_CMDBUFFER_NOT_RECORDING,
            "\n  [srcCmdBuffer=%p]\n  [dstCmdBuffer=%p]",
            (const void*)srcCmdBuffer,
            (const void*)dstCmdBuffer);

        LEAVE_DEBUG_OBJECT(dstDebug);
        LEAVE_DEBUG_OBJECT(srcDebug);
        return;
    }

    PalCommandBuffer* srcInner = srcDebug->base.inner;
    PalCommandBuffer* dstInner = dstDebug->base.inner;
    srcInner->backend->vtbl2->cmdImageOwnershipTransfer(
        srcInner,
        dstInner,
        imageDebug->base.inner,
        subresourceRange,
        srcUsageState,
        srcPipelineStages);

    LEAVE_DEBUG_OBJECT(dstDebug);
    LEAVE_DEBUG_OBJECT(srcDebug);
}

void PAL_CALL cmdBufferBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_BUFFER_BARRIER_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_BUFFER_BARRIER_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_BUFFER_BARRIER_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdBufferBarrier(inner, bufferDebug->base.inner, info);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdBufferOwnershipTransferDebug(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    CommandBufferDebug* srcDebug = (CommandBufferDebug*)srcCmdBuffer;
    CommandBufferDebug* dstDebug = (CommandBufferDebug*)dstCmdBuffer;

    ENTER_DEBUG_OBJECT(
        srcDebug,
        DEBUG_VUID_CMD_BUFFER_OWNERSHIP_TRANSFER_SRC_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [srcCmdBuffer=%p]",
        (const void*)srcCmdBuffer);

    ENTER_DEBUG_OBJECT(
        dstDebug,
        DEBUG_VUID_CMD_BUFFER_OWNERSHIP_TRANSFER_DST_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [dstCmdBuffer=%p]",
        (const void*)dstCmdBuffer);

    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    AdapterDebug* adapterDebug = srcDebug->base.device->adapter;

    if (adapterDebug->info.vtableVersion < PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_BUFFER_OWNERSHIP_TRANSFER_VTABLE_VERSION_UNSUPPORTED,
            "\n  [srcCmdBuffer=%p]\n  [vtableVersion=%u]",
            (const void*)srcCmdBuffer,
            adapterDebug->info.vtableVersion);

        LEAVE_DEBUG_OBJECT(dstDebug);
        LEAVE_DEBUG_OBJECT(srcDebug);
        return;
    }

    if (srcDebug->type != PAL_COMMAND_BUFFER_TYPE_PRIMARY || dstDebug->type != PAL_COMMAND_BUFFER_TYPE_PRIMARY) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_BUFFER_OWNERSHIP_TRANSFER_CMDBUFFER_NOT_PRIMARY,
            "\n  [srcCmdBuffer=%p]\n  [dstCmdBuffer=%p]",
            (const void*)srcCmdBuffer,
            (const void*)dstCmdBuffer);

        LEAVE_DEBUG_OBJECT(dstDebug);
        LEAVE_DEBUG_OBJECT(srcDebug);
        return;
    }

    if (srcDebug->state != COMMAND_BUFFER_STATE_RECORDING || dstDebug->state != COMMAND_BUFFER_STATE_RECORDING) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_BUFFER_OWNERSHIP_TRANSFER_CMDBUFFER_NOT_RECORDING,
            "\n  [srcCmdBuffer=%p]\n  [dstCmdBuffer=%p]",
            (const void*)srcCmdBuffer,
            (const void*)dstCmdBuffer);

        LEAVE_DEBUG_OBJECT(dstDebug);
        LEAVE_DEBUG_OBJECT(srcDebug);
        return;
    }

    PalCommandBuffer* srcInner = srcDebug->base.inner;
    PalCommandBuffer* dstInner = dstDebug->base.inner;
    srcInner->backend->vtbl2->cmdBufferOwnershipTransfer(
        srcInner,
        dstInner,
        bufferDebug->base.inner,
        srcUsageState,
        srcPipelineStages);

    LEAVE_DEBUG_OBJECT(dstDebug);
    LEAVE_DEBUG_OBJECT(srcDebug);
}

void PAL_CALL cmdDispatchDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DISPATCH_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_DISPATCH_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(cmdBufferDebug, PIPELINE_BIND_POINT_COMPUTE, DEBUG_VUID_CMD_DISPATCH_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDispatch(inner, groupCountX, groupCountY, groupCountZ);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDispatchBaseDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t baseGroupX,
    uint32_t baseGroupY,
    uint32_t baseGroupZ,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DISPATCH_BASE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_DISPATCH_BASE_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_DISPATCH_BASE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_DISPATCH_BASE,
            DEBUG_VUID_CMD_DISPATCH_BASE_DISPATCH_BASE_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_COMPUTE,
            DEBUG_VUID_CMD_DISPATCH_BASE_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDispatchBase(
        inner,
        baseGroupX,
        baseGroupY,
        baseGroupZ,
        groupCountX,
        groupCountY,
        groupCountZ);

    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdDispatchIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_DISPATCH_INDIRECT_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_DISPATCH_INDIRECT_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH,
            DEBUG_VUID_CMD_DISPATCH_INDIRECT_INDIRECT_DISPATCH_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_COMPUTE,
            DEBUG_VUID_CMD_DISPATCH_INDIRECT_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(buffer, DEBUG_VUID_CMD_DISPATCH_INDIRECT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdDispatchIndirect(inner, bufferDebug->base.inner);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdTraceRaysDebug(
    PalCommandBuffer* cmdBuffer,
    PalShaderBindingTable* sbt,
    uint32_t raygenIndex,
    uint32_t width,
    uint32_t height,
    uint32_t depth)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ShaderBindingTableDebug* sbtDebug = (ShaderBindingTableDebug*)sbt;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_TRACE_RAYS_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_TRACE_RAYS_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_TRACE_RAYS_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_RAY_TRACING,
            DEBUG_VUID_CMD_TRACE_RAYS_RAY_TRACING_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_RAY_TRACING,
            DEBUG_VUID_CMD_TRACE_RAYS_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdTraceRays(inner, sbtDebug->base.inner, raygenIndex, width, height, depth);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdTraceRaysIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t raygenIndex,
    PalShaderBindingTable* sbt,
    PalBuffer* buffer)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ShaderBindingTableDebug* sbtDebug = (ShaderBindingTableDebug*)sbt;
    BufferDebug* bufferDebug = (BufferDebug*)buffer;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING,
            DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_INDIRECT_RAY_TRACING_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkBoundPipeline(
            cmdBufferDebug,
            PIPELINE_BIND_POINT_RAY_TRACING,
            DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_PIPELINE_NOT_BOUND)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkIndirectBuffer(buffer, DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_BUFFER_MISSING_INDIRECT_USAGE)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (bufferDebug->memoryType == PAL_MEMORY_TYPE_CPU_UPLOAD) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_INDIRECT_TRACE_RAYS_CPU_UPLOAD_MEMORY,
            "\n  [buffer=%p]\n  [memoryType=%u]",
            (const void*)buffer,
            bufferDebug->memoryType);
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdTraceRaysIndirect(inner, raygenIndex, sbtDebug->base.inner, bufferDebug->base.inner);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdBindDescriptorSetDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    DescriptorSetDebug* setDebug = (DescriptorSetDebug*)set;

    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_BIND_DESCRIPTOR_SET_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_BIND_DESCRIPTOR_SET_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PipelineDebug* activePipeline = cmdBufferDebug->boundGraphicsPipeline;
    if (!activePipeline) {
        activePipeline = cmdBufferDebug->boundComputePipeline;
    }

    if (!activePipeline) {
        activePipeline = cmdBufferDebug->boundRayTracingPipeline;
    }

    if (!activePipeline) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_BIND_DESCRIPTOR_SET_PIPELINE_NOT_BOUND,
            "\n  [cmdBuffer=%p]",
            (const void*)cmdBuffer);
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PipelineLayoutDebug* pipelineLayout = activePipeline->layout;
    if (!pipelineLayout || setIndex >= pipelineLayout->setLayoutCount ||
        pipelineLayout->setLayouts[setIndex] != setDebug->layout) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CMD_BIND_DESCRIPTOR_SET_DESCRIPTOR_SET_LAYOUT_MISMATCH,
            "\n  [cmdBuffer=%p]\n  [setIndex=%u]\n  [set=%p]",
            (const void*)cmdBuffer,
            setIndex,
            (const void*)set);
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdBindDescriptorSet(inner, setIndex, setDebug->base.inner);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdPushConstantsDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_PUSH_CONSTANTS_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_PUSH_CONSTANTS_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PipelineDebug* activePipeline = cmdBufferDebug->boundGraphicsPipeline;
    if (!activePipeline) {
        activePipeline = cmdBufferDebug->boundComputePipeline;
    }

    if (!activePipeline) {
        activePipeline = cmdBufferDebug->boundRayTracingPipeline;
    }

    if (!activePipeline) {
        DEBUG_LOG_ERROR(DEBUG_VUID_CMD_PUSH_CONSTANTS_PIPELINE_NOT_BOUND, "\n  [cmdBuffer=%p]", (const void*)cmdBuffer);
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdPushConstants(inner, offset, size, value);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdSetCullModeDebug(
    PalCommandBuffer* cmdBuffer,
    PalCullMode cullMode)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_SET_CULL_MODE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_SET_CULL_MODE_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_SET_CULL_MODE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE,
            DEBUG_VUID_CMD_SET_CULL_MODE_DYNAMIC_CULL_MODE_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdSetCullMode(inner, cullMode);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdSetFrontFaceDebug(
    PalCommandBuffer* cmdBuffer,
    PalFrontFace frontFace)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_SET_FRONT_FACE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_SET_FRONT_FACE_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_SET_FRONT_FACE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE,
            DEBUG_VUID_CMD_SET_FRONT_FACE_DYNAMIC_FRONT_FACE_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdSetFrontFace(inner, frontFace);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdSetPrimitiveTopologyDebug(
    PalCommandBuffer* cmdBuffer,
    PalPrimitiveTopology topology)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_SET_PRIMITIVE_TOPOLOGY_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkRecording(cmdBufferDebug, DEBUG_VUID_CMD_SET_PRIMITIVE_TOPOLOGY_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY,
            DEBUG_VUID_CMD_SET_PRIMITIVE_TOPOLOGY_DYNAMIC_PRIMITIVE_TOPOLOGY_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdSetPrimitiveTopology(inner, topology);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdSetDepthTestEnableDebug(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_SET_DEPTH_TEST_ENABLE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_SET_DEPTH_TEST_ENABLE_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_SET_DEPTH_TEST_ENABLE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE,
            DEBUG_VUID_CMD_SET_DEPTH_TEST_ENABLE_DYNAMIC_DEPTH_TEST_ENABLE_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdSetDepthTestEnable(inner, enable);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdSetDepthWriteEnableDebug(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_SET_DEPTH_WRITE_ENABLE_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_SET_DEPTH_WRITE_ENABLE_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_SET_DEPTH_WRITE_ENABLE_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE,
            DEBUG_VUID_CMD_SET_DEPTH_WRITE_ENABLE_DYNAMIC_DEPTH_WRITE_ENABLE_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdSetDepthWriteEnable(inner, enable);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}

void PAL_CALL cmdSetStencilOpDebug(
    PalCommandBuffer* cmdBuffer,
    PalStencilFaceFlags faceMask,
    PalStencilOp failOp,
    PalStencilOp passOp,
    PalStencilOp depthFailOp,
    PalCompareOp compareOp)
{
    CommandBufferDebug* cmdBufferDebug = (CommandBufferDebug*)cmdBuffer;
    ENTER_DEBUG_OBJECT(
        cmdBufferDebug,
        DEBUG_VUID_CMD_SET_STENCIL_OP_CMDBUFFER_CONCURRENT_ACCESS,
        "\n  [cmdBuffer=%p]",
        (const void*)cmdBuffer);

    if (!checkPrimaryAndRecording(
            cmdBufferDebug,
            DEBUG_VUID_CMD_SET_STENCIL_OP_CMDBUFFER_NOT_PRIMARY,
            DEBUG_VUID_CMD_SET_STENCIL_OP_CMDBUFFER_NOT_RECORDING)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    if (!checkFeatureEnabled(
            cmdBufferDebug,
            PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP,
            DEBUG_VUID_CMD_SET_STENCIL_OP_DYNAMIC_STENCIL_OP_NOT_ENABLED)) {
        LEAVE_DEBUG_OBJECT(cmdBufferDebug);
        return;
    }

    PalCommandBuffer* inner = cmdBufferDebug->base.inner;
    inner->backend->vtbl1->cmdSetStencilOp(inner, faceMask, failOp, passOp, depthFailOp, compareOp);
    LEAVE_DEBUG_OBJECT(cmdBufferDebug);
}