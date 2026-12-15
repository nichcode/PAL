#include "debug_helper.h"
#include "pal2/graphics/cmd.h"
#include <string.h>

static PalBool checkRecordingState(CommandBufferDebug* cmdDebug)
{
    if (cmdDebug->state != CMD_BUFFER_STATE_RECORDING) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_NOT_IN_RECORDING_STATE, (void*)cmdDebug);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool checkPrimaryOnly(CommandBufferDebug* cmdDebug)
{
    if (!checkRecordingState(cmdDebug)) {
        return PAL_FALSE;
    }

    if (cmdDebug->type == PAL_COMMAND_BUFFER_TYPE_SECONDARY) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_SECONDARY_FORBIDDEN_COMMAND, (void*)cmdDebug);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool checkSecondaryAllowed(CommandBufferDebug* cmdDebug)
{
    return checkRecordingState(cmdDebug);
}

static PalBool isRenderingLayoutCompatible(
    const PalRenderingLayoutInfo* a,
    const PalRenderingLayoutInfo* b)
{
    if (a->colorAttachentCount != b->colorAttachentCount || a->viewCount != b->viewCount ||
        a->sampleCount != b->sampleCount || a->flags != b->flags ||
        a->depthStencilAttachmentFormat != b->depthStencilAttachmentFormat ||
        a->fragmentShadingRateAttachmentFormat != b->fragmentShadingRateAttachmentFormat) {
        return PAL_FALSE;
    }

    for (uint32_t i = 0; i < a->colorAttachentCount; i++) {
        if (a->colorAttachmentsFormat[i] != b->colorAttachmentsFormat[i]) {
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

PalResult PAL_CALL cmdBeginDebug(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;

    if (cmdDebug->state != CMD_BUFFER_STATE_INITIAL) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BEGIN_INVALID_STATE, (void*)cmdBuffer);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    palFree(g_Debug.allocator, cmdDebug->inheritedColorFormats);
    cmdDebug->inheritedColorFormats = nullptr;
    cmdDebug->hasRenderPassInheritance = PAL_FALSE;
    cmdDebug->inheritedLayout = (PalRenderingLayoutInfo){0};

    if (cmdDebug->type == PAL_COMMAND_BUFFER_TYPE_SECONDARY && info != nullptr) {
        PalFormat* formatsCopy = nullptr;
        if (info->colorAttachentCount > 0) {
            size_t bytes = sizeof(PalFormat) * info->colorAttachentCount;
            formatsCopy = palAllocate(g_Debug.allocator, bytes, 0);
            if (!formatsCopy) {
                return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
            }
            memcpy(formatsCopy, info->colorAttachmentsFormat, bytes);
        }

        cmdDebug->hasRenderPassInheritance = PAL_TRUE;
        cmdDebug->inheritedLayout = *info;
        cmdDebug->inheritedColorFormats = formatsCopy;
        cmdDebug->inheritedLayout.colorAttachmentsFormat = formatsCopy;
    }

    PalResult result = cmdDebug->device->base->backend->vtbl1->cmdBegin(cmdDebug->base, info);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, cmdDebug->inheritedColorFormats);
        cmdDebug->inheritedColorFormats = nullptr;
        cmdDebug->hasRenderPassInheritance = PAL_FALSE;
        cmdDebug->inheritedLayout = (PalRenderingLayoutInfo){0};
        return result;
    }

    cmdDebug->state = CMD_BUFFER_STATE_RECORDING;
    cmdDebug->inRenderPass = PAL_FALSE;
    cmdDebug->boundPipeline = nullptr;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL cmdEndDebug(PalCommandBuffer* cmdBuffer)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;

    if (cmdDebug->state != CMD_BUFFER_STATE_RECORDING) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_END_NOT_RECORDING, (void*)cmdBuffer);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = cmdDebug->device->base->backend->vtbl1->cmdEnd(cmdDebug->base);
    if (result == PAL_RESULT_SUCCESS) {
        cmdDebug->state = CMD_BUFFER_STATE_EXECUTABLE;
    }

    return result;
}

void PAL_CALL cmdExecuteCommandBufferDebug(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer)
{
    CommandBufferDebug* primaryDebug = (CommandBufferDebug*)primaryCmdBuffer;
    CommandBufferDebug* secondaryDebug = (CommandBufferDebug*)secondaryCmdBuffer;

    if (primaryDebug->type != PAL_COMMAND_BUFFER_TYPE_PRIMARY || primaryDebug->state != CMD_BUFFER_STATE_RECORDING) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_EXECUTE_PRIMARY_INVALID, (void*)primaryCmdBuffer);
        return;
    }

    if (secondaryDebug->type != PAL_COMMAND_BUFFER_TYPE_SECONDARY ||
        secondaryDebug->state != CMD_BUFFER_STATE_EXECUTABLE) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_EXECUTE_SECONDARY_INVALID, (void*)secondaryCmdBuffer);
        return;
    }

    if (secondaryDebug->hasRenderPassInheritance) {
        if (!primaryDebug->inRenderPass ||
            !isRenderingLayoutCompatible(&secondaryDebug->inheritedLayout, &primaryDebug->activeRenderPassLayout)) {
            LOG_VALIDATION_ERROR(
                DEBUG_VUID_CMD_EXECUTE_SECONDARY_RENDER_PASS_MISMATCH,
                (void*)secondaryCmdBuffer,
                (void*)primaryCmdBuffer);
            return;
        }
    } else {
        if (primaryDebug->inRenderPass) {
            LOG_VALIDATION_ERROR(
                DEBUG_VUID_CMD_EXECUTE_SECONDARY_OUTSIDE_RENDER_PASS_REQUIRED,
                (void*)secondaryCmdBuffer);
            return;
        }
    }

    primaryDebug->device->base->backend->vtbl1->cmdExecuteCommandBuffer(primaryDebug->base, secondaryDebug->base);
    primaryDebug->boundPipeline = nullptr;
}

void PAL_CALL cmdSetFragmentShadingRateDebug(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_SET_FSR_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdSetFragmentShadingRate(cmdDebug->base, state);
}

void PAL_CALL cmdDrawMeshTasksDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_MESH_SHADER)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_MESH_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (!cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDrawMeshTasks(cmdDebug->base, groupCountX, groupCountY, groupCountZ);
}

void PAL_CALL cmdDrawMeshTasksIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufDebug = (BufferDebug*)buffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    PalAdapterFeatures required = PAL_ADAPTER_FEATURE_MESH_SHADER | PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH;
    if ((cmdDebug->device->enabledFeatures & required) != required) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_MESH_INDIRECT_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (!cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    if (!(bufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)buffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDrawMeshTasksIndirect(cmdDebug->base, bufDebug->base, drawCount);
}

void PAL_CALL cmdDrawMeshTasksIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufDebug = (BufferDebug*)buffer;
    BufferDebug* countBufDebug = (BufferDebug*)countBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    PalAdapterFeatures required = PAL_ADAPTER_FEATURE_MESH_SHADER | PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH_COUNT;
    if ((cmdDebug->device->enabledFeatures & required) != required) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_MESH_INDIRECT_COUNT_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (!cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    if (!(bufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)buffer);
        return;
    }

    if (!(countBufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)countBuffer);
        return;
    }
    
    cmdDebug->device->base->backend->vtbl1->cmdDrawMeshTasksIndirectCount(
        cmdDebug->base,
        bufDebug->base,
        countBufDebug->base,
        maxDrawCount);
}

void PAL_CALL cmdBuildAccelerationStructureDebug(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUILD_AS_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    AccelerationStructureDebug* dstDebug = (AccelerationStructureDebug*)info->dst;
    AccelerationStructureDebug* srcDebug = (AccelerationStructureDebug*)info->src;
    PalAccelerationStructureBuildInfo unwrappedInfo = *info;
    unwrappedInfo.dst = dstDebug ? dstDebug->base : nullptr;
    unwrappedInfo.src = srcDebug ? srcDebug->base : nullptr;
    cmdDebug->device->base->backend->vtbl1->cmdBuildAccelerationStructure(cmdDebug->base, &unwrappedInfo);
}

void PAL_CALL cmdBeginRenderingDebug(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkRecordingState(cmdDebug)) {
        return;
    }

    if (cmdDebug->type == PAL_COMMAND_BUFFER_TYPE_SECONDARY) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BEGIN_SECONDARY_RENDER_PASS_FORBIDDEN, (void*)cmdBuffer);
        return;
    }

    palFree(g_Debug.allocator, cmdDebug->activeRenderPassColorFormats);
    cmdDebug->activeRenderPassColorFormats = nullptr;
    cmdDebug->activeRenderPassLayout = (PalRenderingLayoutInfo){0};

    PalFormat* colorFormats = nullptr;
    if (info->colorAttachentCount > 0) {
        colorFormats = palAllocate(g_Debug.allocator, sizeof(PalFormat) * info->colorAttachentCount, 0);
    }

    PalAttachmentDesc* unwrappedColor = nullptr;
    if (info->colorAttachentCount > 0 && info->colorAttachments) {
        unwrappedColor = palAllocate(g_Debug.allocator, sizeof(PalAttachmentDesc) * info->colorAttachentCount, 0);

        for (uint32_t i = 0; i < info->colorAttachentCount; i++) {
            unwrappedColor[i] = info->colorAttachments[i];
            ImageViewDebug* viewDebug = (ImageViewDebug*)info->colorAttachments[i].imageView;
            ImageViewDebug* resolveDebug = (ImageViewDebug*)info->colorAttachments[i].resolveImageView;
            unwrappedColor[i].imageView = viewDebug ? viewDebug->base : nullptr;
            unwrappedColor[i].resolveImageView = resolveDebug ? resolveDebug->base : nullptr;
            
            if (colorFormats) {
                colorFormats[i] = viewDebug ? viewDebug->format : PAL_FORMAT_UNDEFINED;
            }
        }
    }

    PalAttachmentDesc unwrappedDepthStencil = {0};
    PalFormat dsFormat = PAL_FORMAT_UNDEFINED;

    if (info->depthStencilAttachment) {
        unwrappedDepthStencil = info->depthStencilAttachment;
        ImageViewDebug dsViewDebug = (ImageViewDebug*)info->depthStencilAttachment->imageView;
        ImageViewDebug* dsResolveDebug = (ImageViewDebug*)info->depthStencilAttachment->resolveImageView;
        unwrappedDepthStencil.imageView = dsViewDebug ? dsViewDebug->base : nullptr;
        unwrappedDepthStencil.resolveImageView = dsResolveDebug ? dsResolveDebug->base : nullptr;
        dsFormat = dsViewDebug ? dsViewDebug->format : PAL_FORMAT_UNDEFINED;
    }

    ImageViewDebug* fsrViewDebug = (ImageViewDebug*)info->fragmentShadingRateImageView;
    PalFormat fsrFormat = fsrViewDebug ? fsrViewDebug->format : PAL_FORMAT_UNDEFINED;
    PalSampleCount sampleCount = PAL_SAMPLE_COUNT_1;

    if (info->colorAttachentCount > 0 && info->colorAttachments && info->colorAttachments[0].imageView) {
        ImageViewDebug* firstView = (ImageViewDebug*)info->colorAttachments[0].imageView;
        sampleCount = firstView->image->info.sampleCount;

    } else if (info->depthStencilAttachment && info->depthStencilAttachment->imageView) {
        ImageViewDebug* dsView = (ImageViewDebug*)info->depthStencilAttachment->imageView;
        sampleCount = dsView->image->info.sampleCount;
    }

    cmdDebug->activeRenderPassColorFormats = colorFormats;
    cmdDebug->activeRenderPassLayout.colorAttachmentsFormat = colorFormats;
    cmdDebug->activeRenderPassLayout.colorAttachentCount = info->colorAttachentCount;
    cmdDebug->activeRenderPassLayout.viewCount = info->viewCount;
    cmdDebug->activeRenderPassLayout.sampleCount = sampleCount;
    cmdDebug->activeRenderPassLayout.flags = info->flags;
    cmdDebug->activeRenderPassLayout.depthStencilAttachmentFormat = dsFormat;
    cmdDebug->activeRenderPassLayout.fragmentShadingRateAttachmentFormat = fsrFormat;

    PalRenderingInfo unwrappedInfo = *info;
    unwrappedInfo.colorAttachments = unwrappedColor;
    unwrappedInfo.depthStencilAttachment = info->depthStencilAttachment ? &unwrappedDepthStencil : nullptr;
    unwrappedInfo.fragmentShadingRateImageView = fsrViewDebug ? fsrViewDebug->base : nullptr;
    cmdDebug->device->base->backend->vtbl1->cmdBeginRendering(cmdDebug->base, &unwrappedInfo);
    cmdDebug->inRenderPass = PAL_TRUE;
    palFree(g_Debug.allocator, unwrappedColor);
}

void PAL_CALL cmdEndRenderingDebug(PalCommandBuffer* cmdBuffer)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkRecordingState(cmdDebug)) {
        return;
    }

    if (cmdDebug->type == PAL_COMMAND_BUFFER_TYPE_SECONDARY) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BEGIN_SECONDARY_RENDER_PASS_FORBIDDEN, (void*)cmdBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdEndRendering(cmdDebug->base);
    cmdDebug->inRenderPass = PAL_FALSE;
    palFree(g_Debug.allocator, cmdDebug->activeRenderPassColorFormats);
    cmdDebug->activeRenderPassColorFormats = nullptr;
    cmdDebug->activeRenderPassLayout = (PalRenderingLayoutInfo){0};
}

void PAL_CALL cmdCopyBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* dstDebug = (BufferDebug*)dst;
    BufferDebug* srcDebug = (BufferDebug*)src;

    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(srcDebug->usages & PAL_BUFFER_USAGE_TRANSFER_SRC) || !(dstDebug->usages & PAL_BUFFER_USAGE_TRANSFER_DST)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_COPY_MISSING_USAGE_FLAGS, (void*)src, (void*)dst);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdCopyBuffer(cmdDebug->base, dstDebug->base, srcDebug->base, copyInfo);
}

void PAL_CALL cmdCopyBufferToImageDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    ImageDebug* dstDebug = (ImageDebug*)dstImage;
    BufferDebug* srcDebug = (BufferDebug*)srcBuffer;

    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(srcDebug->usages & PAL_BUFFER_USAGE_TRANSFER_SRC) ||
        !(dstDebug->info.usages & PAL_IMAGE_USAGE_TRANSFER_DST)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_COPY_MISSING_USAGE_FLAGS, (void*)srcBuffer, (void*)dstImage);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdCopyBufferToImage(
        cmdDebug->base,
        dstDebug->base,
        srcDebug->base,
        copyInfo);
}

void PAL_CALL cmdCopyImageDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    ImageDebug* dstDebug = (ImageDebug*)dst;
    ImageDebug* srcDebug = (ImageDebug*)src;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(srcDebug->info.usages & PAL_IMAGE_USAGE_TRANSFER_SRC) ||
        !(dstDebug->info.usages & PAL_IMAGE_USAGE_TRANSFER_DST)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_COPY_MISSING_USAGE_FLAGS, (void*)src, (void*)dst);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdCopyImage(cmdDebug->base, dstDebug->base, srcDebug->base, copyInfo);
}

void PAL_CALL cmdCopyImageToBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* dstDebug = (BufferDebug*)dstBuffer;
    ImageDebug* srcDebug = (ImageDebug*)srcImage;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(srcDebug->info.usages & PAL_IMAGE_USAGE_TRANSFER_SRC) ||
        !(dstDebug->usages & PAL_BUFFER_USAGE_TRANSFER_DST)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_COPY_MISSING_USAGE_FLAGS, (void*)srcImage, (void*)dstBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdCopyImageToBuffer(
        cmdDebug->base,
        dstDebug->base,
        srcDebug->base,
        copyInfo);
}

void PAL_CALL cmdBindPipelineDebug(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    PipelineDebug* pipelineDebug = (PipelineDebug*)pipeline;
    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdBindPipeline(cmdDebug->base, pipelineDebug->base);
    cmdDebug->boundPipeline = pipelineDebug;
}

void PAL_CALL cmdSetViewportDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdSetViewport(cmdDebug->base, count, viewports);
}

void PAL_CALL cmdSetScissorsDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }
    cmdDebug->device->base->backend->vtbl1->cmdSetScissors(cmdDebug->base, count, scissors);
}

void PAL_CALL cmdBindVertexBuffersDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (!cmdDebug->boundPipeline) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    PalBuffer** baseBuffers = palAllocate(g_Debug.allocator, sizeof(PalBuffer*) * count, 0);
    if (!baseBuffers) {
        return;
    }

    for (uint32_t i = 0; i < count; i++) {
        BufferDebug* bufDebug = (BufferDebug*)buffers[i];
        baseBuffers[i] = bufDebug ? bufDebug->base : nullptr;
    }

    cmdDebug->device->base->backend->vtbl1->cmdBindVertexBuffers(
        cmdDebug->base,
        firstSlot,
        count,
        baseBuffers,
        offsets);

    palFree(g_Debug.allocator, baseBuffers);
}

void PAL_CALL cmdBindIndexBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufDebug = (BufferDebug*)buffer;
    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (!cmdDebug->boundPipeline) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdBindIndexBuffer(cmdDebug->base, bufDebug->base, offset, type);
}

void PAL_CALL cmdDrawDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (cmdDebug->type == PAL_COMMAND_BUFFER_TYPE_PRIMARY && !cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDraw(
        cmdDebug->base,
        vertexCount,
        instanceCount,
        firstVertex,
        firstInstance);
}

void PAL_CALL cmdDrawIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufDebug = (BufferDebug*)buffer;

    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_INDIRECT_DRAW)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_INDIRECT_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (cmdDebug->type == PAL_COMMAND_BUFFER_TYPE_PRIMARY && !cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    if (!(bufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)buffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDrawIndirect(cmdDebug->base, bufDebug->base, count);
}

void PAL_CALL cmdDrawIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufDebug = (BufferDebug*)buffer;
    BufferDebug* countBufDebug = (BufferDebug*)countBuffer;

    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }
    
    if (!cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    if (!(bufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)buffer);
        return;
    }

    if (!(countBufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)countBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDrawIndirectCount(
        cmdDebug->base,
        bufDebug->base,
        countBufDebug->base,
        maxDrawCount);
}

void PAL_CALL cmdDrawIndexedDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (cmdDebug->type == PAL_COMMAND_BUFFER_TYPE_PRIMARY && !cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDrawIndexed(
        cmdDebug->base,
        indexCount,
        instanceCount,
        firstIndex,
        vertexOffset,
        firstInstance);
}

void PAL_CALL cmdDrawIndexedIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufDebug = (BufferDebug*)buffer;
    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_INDIRECT_DRAW)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_INDIRECT_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (cmdDebug->type == PAL_COMMAND_BUFFER_TYPE_PRIMARY && !cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    if (!(bufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)buffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDrawIndexedIndirect(cmdDebug->base, bufDebug->base, count);
}

void PAL_CALL cmdDrawIndexedIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufDebug = (BufferDebug*)buffer;
    BufferDebug* countBufDebug = (BufferDebug*)countBuffer;
    
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_INDIRECT_COUNT_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (!cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DRAW_OUTSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_GRAPHICS) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    if (!(bufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)buffer);
        return;
    }

    if (!(countBufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)countBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDrawIndexedIndirectCount(
        cmdDebug->base,
        bufDebug->base,
        countBufDebug->base,
        maxDrawCount);
}

void PAL_CALL cmdAccelerationStructureBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    AccelerationStructureDebug* asDebug = (AccelerationStructureDebug*)as;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_AS_BARRIER_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdAccelerationStructureBarrier(cmdDebug->base, asDebug->base, info);
}

void PAL_CALL cmdImageBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    ImageDebug* imageDebug = (ImageDebug*)image;

    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }
    cmdDebug->device->base->backend->vtbl1->cmdImageBarrier(cmdDebug->base, imageDebug->base, subresourceRange, info);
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
    ImageDebug* imageDebug = (ImageDebug*)image;

    if (!checkPrimaryOnly(srcDebug) || !checkPrimaryOnly(dstDebug)) {
        return;
    }

    const GraphicsBackend* realBackend = srcDebug->device->base->backend;
    if (!realBackend->vtbl2) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_OWNERSHIP_TRANSFER_VTABLE2_REQUIRED, (void*)srcCmdBuffer);
        return;
    }

    realBackend->vtbl2->cmdImageOwnershipTransfer(
        srcDebug->base,
        dstDebug->base,
        imageDebug->base,
        subresourceRange,
        srcUsageState,
        srcPipelineStages);
}

void PAL_CALL cmdBufferBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufDebug = (BufferDebug*)buffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdBufferBarrier(cmdDebug->base, bufDebug->base, info);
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
    BufferDebug* bufDebug = (BufferDebug*)buffer;

    if (!checkPrimaryOnly(srcDebug) || !checkPrimaryOnly(dstDebug)) {
        return;
    }

    const GraphicsBackend* realBackend = srcDebug->device->base->backend;
    if (!realBackend->vtbl2) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_OWNERSHIP_TRANSFER_VTABLE2_REQUIRED, (void*)srcCmdBuffer);
        return;
    }

    realBackend->vtbl2->cmdBufferOwnershipTransfer(
        srcDebug->base,
        dstDebug->base,
        bufDebug->base,
        srcUsageState,
        srcPipelineStages);
}

void PAL_CALL cmdDispatchDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DISPATCH_INSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_COMPUTE) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDispatch(cmdDebug->base, groupCountX, groupCountY, groupCountZ);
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
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_DISPATCH_BASE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DISPATCH_BASE_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DISPATCH_INSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_COMPUTE) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDispatchBase(
        cmdDebug->base,
        baseGroupX,
        baseGroupY,
        baseGroupZ,
        groupCountX,
        groupCountY,
        groupCountZ);
}

void PAL_CALL cmdDispatchIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    BufferDebug* bufDebug = (BufferDebug*)buffer;

    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DISPATCH_INDIRECT_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (cmdDebug->inRenderPass) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_DISPATCH_INSIDE_RENDER_PASS, (void*)cmdBuffer);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_COMPUTE) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    if (!(bufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)buffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdDispatchIndirect(cmdDebug->base, bufDebug->base);
}

void PAL_CALL cmdTraceRaysDebug(
    PalCommandBuffer* cmdBuffer,
    PalShaderBindingTable* sbt,
    uint32_t raygenIndex,
    uint32_t width,
    uint32_t height,
    uint32_t depth)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    ShaderBindingTableDebug* sbtDebug = (ShaderBindingTableDebug*)sbt;

    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_TRACE_RAYS_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_RAY_TRACING) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdTraceRays(
        cmdDebug->base,
        sbtDebug->base,
        raygenIndex,
        width,
        height,
        depth);
}

void PAL_CALL cmdTraceRaysIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t raygenIndex,
    PalShaderBindingTable* sbt,
    PalBuffer* buffer)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    ShaderBindingTableDebug* sbtDebug = (ShaderBindingTableDebug*)sbt;
    BufferDebug* bufDebug = (BufferDebug*)buffer;

    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    PalAdapterFeatures required = PAL_ADAPTER_FEATURE_RAY_TRACING | PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING;
    if ((cmdDebug->device->enabledFeatures & required) != required) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    if (!cmdDebug->boundPipeline || cmdDebug->boundPipeline->bindPoint != PIPELINE_BIND_POINT_RAY_TRACING) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    if (!(bufDebug->usages & PAL_BUFFER_USAGE_INDIRECT)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_BUFFER_MISSING_INDIRECT_USAGE, (void*)buffer);
        return;
    }

    PalBool isCpuUpload = (bufDebug->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD) ||
                          (bufDebug->memoryUsage == PAL_BUFFER_MEMORY_USAGE_MANUAL && bufDebug->boundMemory &&
                           bufDebug->boundMemory->type == PAL_MEMORY_TYPE_CPU_UPLOAD);
    if (isCpuUpload) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_TRACE_RAYS_INDIRECT_CPU_UPLOAD_FORBIDDEN, (void*)buffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdTraceRaysIndirect(
        cmdDebug->base,
        raygenIndex,
        sbtDebug->base,
        bufDebug->base);
}

void PAL_CALL cmdBindDescriptorSetDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    DescriptorSetDebug* setDebug = (DescriptorSetDebug*)set;

    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (!cmdDebug->boundPipeline) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    PipelineLayoutDebug* pipeLayout = cmdDebug->boundPipeline->layout;
    if (setIndex >= pipeLayout->setLayoutCount || pipeLayout->setLayouts[setIndex] != setDebug->layout) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_CMD_BIND_DESCRIPTOR_SET_INCOMPATIBLE_LAYOUT,
            (void*)set,
            (void*)pipeLayout,
            setIndex);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdBindDescriptorSet(cmdDebug->base, setIndex, setDebug->base);
}

void PAL_CALL cmdPushConstantsDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (!cmdDebug->boundPipeline) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_PIPELINE_NOT_BOUND, (void*)cmdBuffer);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdPushConstants(cmdDebug->base, offset, size, value);
}

void PAL_CALL cmdSetCullModeDebug(
    PalCommandBuffer* cmdBuffer,
    PalCullMode cullMode)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_DYNAMIC_CULL_MODE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_SET_CULL_MODE_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdSetCullMode(cmdDebug->base, cullMode);
}

void PAL_CALL cmdSetFrontFaceDebug(
    PalCommandBuffer* cmdBuffer,
    PalFrontFace frontFace)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_DYNAMIC_FRONT_FACE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_SET_FRONT_FACE_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdSetFrontFace(cmdDebug->base, frontFace);
}

void PAL_CALL cmdSetPrimitiveTopologyDebug(
    PalCommandBuffer* cmdBuffer,
    PalPrimitiveTopology topology)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkSecondaryAllowed(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_DYNAMIC_PRIMITIVE_TOPOLOGY)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_SET_PRIMITIVE_TOPOLOGY_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdSetPrimitiveTopology(cmdDebug->base, topology);
}

void PAL_CALL cmdSetDepthTestEnableDebug(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_TEST_ENABLE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_SET_DEPTH_TEST_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdSetDepthTestEnable(cmdDebug->base, enable);
}

void PAL_CALL cmdSetDepthWriteEnableDebug(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_DYNAMIC_DEPTH_WRITE_ENABLE)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_SET_DEPTH_WRITE_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdSetDepthWriteEnable(cmdDebug->base, enable);
}

void PAL_CALL cmdSetStencilOpDebug(
    PalCommandBuffer* cmdBuffer,
    PalStencilFaceFlags faceMask,
    PalStencilOp failOp,
    PalStencilOp passOp,
    PalStencilOp depthFailOp,
    PalCompareOp compareOp)
{
    CommandBufferDebug* cmdDebug = (CommandBufferDebug*)cmdBuffer;
    if (!checkPrimaryOnly(cmdDebug)) {
        return;
    }

    if (!(cmdDebug->device->enabledFeatures & PAL_ADAPTER_FEATURE_DYNAMIC_STENCIL_OP)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CMD_SET_STENCIL_OP_FEATURE_REQUIRED, (void*)cmdDebug->device);
        return;
    }

    cmdDebug->device->base->backend->vtbl1->cmdSetStencilOp(
        cmdDebug->base,
        faceMask,
        failOp,
        passOp,
        depthFailOp,
        compareOp);
}