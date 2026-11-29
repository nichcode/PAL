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
#include "platform.h"

#define DIV_CEIL(a, b) (((a) + (b) - 1) / (b))
#define MIN_VAL(a, b) (((a) < (b)) ? (a) : (b))

PalResult PAL_CALL palCmdBegin(
    PalCommandBuffer* cmdBuffer,
    PalRenderingLayoutInfo* info)
{
    if (!cmdBuffer || !info) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return cmdBuffer->backend->vtbl1->cmdBegin(cmdBuffer, info);
}

PalResult PAL_CALL palCmdEnd(PalCommandBuffer* cmdBuffer)
{
    if (!cmdBuffer) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return cmdBuffer->backend->vtbl1->cmdEnd(cmdBuffer);
}

#define DIV_CEIL(a, b) (((a) + (b) - 1) / (b))
#define MIN_VAL(a, b) (((a) < (b)) ? (a) : (b))

PalResult PAL_CALL palCmdBegin(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info)
{
    if (!cmdBuffer || !info) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return cmdBuffer->backend->vtbl1->cmdBegin(cmdBuffer, info);
}

PalResult PAL_CALL palCmdEnd(PalCommandBuffer* cmdBuffer)
{
    if (!cmdBuffer) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return cmdBuffer->backend->vtbl1->cmdEnd(cmdBuffer);
}

void PAL_CALL palCmdExecuteCommandBuffer(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer)
{
    ASSERT(primaryCmdBuffer != nullptr, "primaryCmdBuffer parameter is nullptr");
    ASSERT(secondaryCmdBuffer != nullptr, "secondaryCmdBuffer parameter is nullptr");

    primaryCmdBuffer->backend->vtbl1->cmdExecuteCommandBuffer(primaryCmdBuffer, secondaryCmdBuffer);
}

void PAL_CALL palCmdSetFragmentShadingRate(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(state != nullptr, "state parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdSetFragmentShadingRate(cmdBuffer, state);
}

void PAL_CALL palCmdDrawMeshTasks(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDrawMeshTasks(cmdBuffer, groupCountX, groupCountY, groupCountZ);
}

void PAL_CALL palCmdDrawMeshTasksIndirect(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDrawMeshTasksIndirect(cmdBuffer, buffer, drawCount);
}

void PAL_CALL palCmdDrawMeshTasksIndirectCount(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");
    ASSERT(countBuffer != nullptr, "countBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDrawMeshTasksIndirectCount(cmdBuffer, buffer, countBuffer, maxDrawCount);
}

void PAL_CALL palCmdBuildAccelerationStructure(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(info != nullptr, "info parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdBuildAccelerationStructure(cmdBuffer, info);
}

void PAL_CALL palCmdBeginRendering(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(info != nullptr, "info parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdBeginRendering(cmdBuffer, info);
}

void PAL_CALL palCmdEndRendering(PalCommandBuffer* cmdBuffer)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdEndRendering(cmdBuffer);
}

void PAL_CALL palCmdCopyBuffer(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(dst != nullptr, "dst parameter is nullptr");
    ASSERT(src != nullptr, "src parameter is nullptr");
    ASSERT(copyInfo != nullptr, "copyInfo parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdCopyBuffer(cmdBuffer, dst, src, copyInfo);
}

void PAL_CALL palCmdCopyBufferToImage(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(dstImage != nullptr, "dstImage parameter is nullptr");
    ASSERT(srcBuffer != nullptr, "srcBuffer parameter is nullptr");
    ASSERT(copyInfo != nullptr, "copyInfo parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdCopyBufferToImage(cmdBuffer, dstImage, srcBuffer, copyInfo);
}

void PAL_CALL palCmdCopyImage(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(dst != nullptr, "dst parameter is nullptr");
    ASSERT(src != nullptr, "src parameter is nullptr");
    ASSERT(copyInfo != nullptr, "copyInfo parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdCopyImage(cmdBuffer, dst, src, copyInfo);
}

void PAL_CALL palCmdCopyImageToBuffer(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(dstBuffer != nullptr, "dstBuffer parameter is nullptr");
    ASSERT(srcImage != nullptr, "srcImage parameter is nullptr");
    ASSERT(copyInfo != nullptr, "copyInfo parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdCopyImageToBuffer(cmdBuffer, dstBuffer, srcImage, copyInfo);
}

void PAL_CALL palCmdBindPipeline(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(pipeline != nullptr, "pipeline parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdBindPipeline(cmdBuffer, pipeline);
}

void PAL_CALL palCmdSetViewport(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(count == 0 || viewports != nullptr, "viewports parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdSetViewport(cmdBuffer, count, viewports);
}

void PAL_CALL palCmdSetScissors(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(count == 0 || scissors != nullptr, "scissors parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdSetScissors(cmdBuffer, count, scissors);
}

void PAL_CALL palCmdBindVertexBuffers(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(count == 0 || (buffers != nullptr && offsets != nullptr), "buffers or offsets parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdBindVertexBuffers(cmdBuffer, firstSlot, count, buffers, offsets);
}

void PAL_CALL palCmdBindIndexBuffer(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdBindIndexBuffer(cmdBuffer, buffer, offset, type);
}

void PAL_CALL palCmdDraw(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDraw(cmdBuffer, vertexCount, instanceCount, firstVertex, firstInstance);
}

void PAL_CALL palCmdDrawIndirect(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDrawIndirect(cmdBuffer, buffer, count);
}

void PAL_CALL palCmdDrawIndirectCount(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");
    ASSERT(countBuffer != nullptr, "countBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDrawIndirectCount(cmdBuffer, buffer, countBuffer, maxDrawCount);
}

void PAL_CALL palCmdDrawIndexed(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDrawIndexed(
        cmdBuffer,
        indexCount,
        instanceCount,
        firstIndex,
        vertexOffset,
        firstInstance);
}

void PAL_CALL palCmdDrawIndexedIndirect(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDrawIndexedIndirect(cmdBuffer, buffer, count);
}

void PAL_CALL palCmdDrawIndexedIndirectCount(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");
    ASSERT(countBuffer != nullptr, "countBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDrawIndexedIndirectCount(cmdBuffer, buffer, countBuffer, maxDrawCount);
}

void PAL_CALL palCmdAccelerationStructureBarrier(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(as != nullptr, "as parameter is nullptr");
    ASSERT(info != nullptr, "info parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdAccelerationStructureBarrier(cmdBuffer, as, info);
}

void PAL_CALL palCmdImageBarrier(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(image != nullptr, "image parameter is nullptr");
    ASSERT(subresourceRange != nullptr, "subresourceRange parameter is nullptr");
    ASSERT(info != nullptr, "info parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdImageBarrier(cmdBuffer, image, subresourceRange, info);
}

void PAL_CALL palCmdImageOwnershipTransfer(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    ASSERT(srcCmdBuffer != nullptr, "srcCmdBuffer parameter is nullptr");
    ASSERT(dstCmdBuffer != nullptr, "dstCmdBuffer parameter is nullptr");
    ASSERT(image != nullptr, "image parameter is nullptr");
    ASSERT(subresourceRange != nullptr, "subresourceRange parameter is nullptr");
    ASSERT(srcCmdBuffer->backend->vtbl2 != nullptr, "PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2 is not supported");

    srcCmdBuffer->backend->vtbl2->cmdImageOwnershipTransfer(
        srcCmdBuffer,
        dstCmdBuffer,
        image,
        subresourceRange,
        srcUsageState,
        srcPipelineStages);
}

void PAL_CALL palCmdBufferBarrier(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");
    ASSERT(info != nullptr, "info parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdBufferBarrier(cmdBuffer, buffer, info);
}

void PAL_CALL palCmdBufferOwnershipTransfer(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    ASSERT(srcCmdBuffer != nullptr, "srcCmdBuffer parameter is nullptr");
    ASSERT(dstCmdBuffer != nullptr, "dstCmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");
    ASSERT(srcCmdBuffer->backend->vtbl2 != nullptr, "PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2 is not supported");

    srcCmdBuffer->backend->vtbl2->cmdBufferOwnershipTransfer(
        srcCmdBuffer,
        dstCmdBuffer,
        buffer,
        srcUsageState,
        srcPipelineStages);
}

void PAL_CALL palCmdDispatch(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDispatch(cmdBuffer, groupCountX, groupCountY, groupCountZ);
}

void PAL_CALL palCmdDispatchBase(
    PalCommandBuffer* cmdBuffer,
    uint32_t baseGroupX,
    uint32_t baseGroupY,
    uint32_t baseGroupZ,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDispatchBase(
        cmdBuffer,
        baseGroupX,
        baseGroupY,
        baseGroupZ,
        groupCountX,
        groupCountY,
        groupCountZ);
}

void PAL_CALL palCmdDispatchIndirect(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdDispatchIndirect(cmdBuffer, buffer);
}

void PAL_CALL palCmdTraceRays(
    PalCommandBuffer* cmdBuffer,
    PalShaderBindingTable* sbt,
    uint32_t raygenIndex,
    uint32_t width,
    uint32_t height,
    uint32_t depth)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(sbt != nullptr, "sbt parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdTraceRays(cmdBuffer, sbt, raygenIndex, width, height, depth);
}

void PAL_CALL palCmdTraceRaysIndirect(
    PalCommandBuffer* cmdBuffer,
    uint32_t raygenIndex,
    PalShaderBindingTable* sbt,
    PalBuffer* buffer)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(sbt != nullptr, "sbt parameter is nullptr");
    ASSERT(buffer != nullptr, "buffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdTraceRaysIndirect(cmdBuffer, raygenIndex, sbt, buffer);
}

void PAL_CALL palCmdBindDescriptorSet(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(set != nullptr, "set parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdBindDescriptorSet(cmdBuffer, setIndex, set);
}

void PAL_CALL palCmdPushConstants(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");
    ASSERT(size == 0 || value != nullptr, "value parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdPushConstants(cmdBuffer, offset, size, value);
}

void PAL_CALL palCmdSetCullMode(
    PalCommandBuffer* cmdBuffer,
    PalCullMode cullMode)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdSetCullMode(cmdBuffer, cullMode);
}

void PAL_CALL palCmdSetFrontFace(
    PalCommandBuffer* cmdBuffer,
    PalFrontFace frontFace)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdSetFrontFace(cmdBuffer, frontFace);
}

void PAL_CALL palCmdSetPrimitiveTopology(
    PalCommandBuffer* cmdBuffer,
    PalPrimitiveTopology topology)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdSetPrimitiveTopology(cmdBuffer, topology);
}

void PAL_CALL palCmdSetDepthTestEnable(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdSetDepthTestEnable(cmdBuffer, enable);
}

void PAL_CALL palCmdSetDepthWriteEnable(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdSetDepthWriteEnable(cmdBuffer, enable);
}

void PAL_CALL palCmdSetStencilOp(
    PalCommandBuffer* cmdBuffer,
    PalStencilFaceFlags faceMask,
    PalStencilOp failOp,
    PalStencilOp passOp,
    PalStencilOp depthFailOp,
    PalCompareOp compareOp)
{
    ASSERT(cmdBuffer != nullptr, "cmdBuffer parameter is nullptr");

    cmdBuffer->backend->vtbl1->cmdSetStencilOp(cmdBuffer, faceMask, failOp, passOp, depthFailOp, compareOp);
}

void PAL_CALL palBuildWorkGroupInfo(
    const PalWorkGroupBuildData* data,
    uint32_t* count,
    PalWorkGroupInfo* infos)
{
    ASSERT(data != nullptr, "data parameter is nullptr");
    ASSERT(count != nullptr, "count parameter is nullptr");
    ASSERT(infos == nullptr || *count > 0, "infos parameter is not nullptr but *count is 0");

    uint32_t workGroupCount[3] = {0};
    uint32_t groupInfoCount[3] = {0};

    for (int i = 0; i < 3; i++) {
        uint32_t tmp = DIV_CEIL(data->workCount[i], data->workGroupSize[i]);
        workGroupCount[i] = tmp;
        groupInfoCount[i] = DIV_CEIL(tmp, data->workGroupCount[i]);
    }

    if (!infos) {
        // total number of group build info on all axis
        *count = groupInfoCount[0] * groupInfoCount[1] * groupInfoCount[2];
        return;
    }

    for (uint32_t i = 0; i < count; i++) {
        PalWorkGroupInfo* buildInfo = &infos[i];
        uint32_t index[3] = {0};
        index[0] = i % groupInfoCount[0];
        index[1] = (i / groupInfoCount[0]) % groupInfoCount[1];
        index[2] = i / (groupInfoCount[0] * groupInfoCount[1]);

        for (int j = 0; j < 3; j++) {
            buildInfo->workGroupBase[j] = index[j] * data->workGroupCount[j];
            uint32_t tmp = workGroupCount[j] - buildInfo->workGroupBase[j];
            buildInfo->workGroupCount[j] = MIN_VAL(data->workGroupCount[j], tmp);
        }
    }
}