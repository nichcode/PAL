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
#include "pal2/graphics/cmd.h"

PalResult PAL_CALL cmdBeginDebug(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info)
{
    (void)cmdBuffer;
    (void)info;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL cmdEndDebug(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL cmdExecuteCommandBufferDebug(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer)
{
    (void)primaryCmdBuffer;
    (void)secondaryCmdBuffer;
}

void PAL_CALL cmdSetFragmentShadingRateDebug(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state)
{
    (void)cmdBuffer;
    (void)state;
}

void PAL_CALL cmdDrawMeshTasksDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    (void)cmdBuffer;
    (void)groupCountX;
    (void)groupCountY;
    (void)groupCountZ;
}

void PAL_CALL cmdDrawMeshTasksIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)drawCount;
}

void PAL_CALL cmdDrawMeshTasksIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)countBuffer;
    (void)maxDrawCount;
}

void PAL_CALL cmdBuildAccelerationStructureDebug(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info)
{
    (void)cmdBuffer;
    (void)info;
}

void PAL_CALL cmdBeginRenderingDebug(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info)
{
    (void)cmdBuffer;
    (void)info;
}

void PAL_CALL cmdEndRenderingDebug(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
}

void PAL_CALL cmdCopyBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo)
{
    (void)cmdBuffer;
    (void)dst;
    (void)src;
    (void)copyInfo;
}

void PAL_CALL cmdCopyBufferToImageDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo)
{
    (void)cmdBuffer;
    (void)dstImage;
    (void)srcBuffer;
    (void)copyInfo;
}

void PAL_CALL cmdCopyImageDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo)
{
    (void)cmdBuffer;
    (void)dst;
    (void)src;
    (void)copyInfo;
}

void PAL_CALL cmdCopyImageToBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo)
{
    (void)cmdBuffer;
    (void)dstBuffer;
    (void)srcImage;
    (void)copyInfo;
}

void PAL_CALL cmdBindPipelineDebug(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline)
{
    (void)cmdBuffer;
    (void)pipeline;
}

void PAL_CALL cmdSetViewportDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports)
{
    (void)cmdBuffer;
    (void)count;
    (void)viewports;
}

void PAL_CALL cmdSetScissorsDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors)
{
    (void)cmdBuffer;
    (void)count;
    (void)scissors;
}

void PAL_CALL cmdBindVertexBuffersDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets)
{
    (void)cmdBuffer;
    (void)firstSlot;
    (void)count;
    (void)buffers;
    (void)offsets;
}

void PAL_CALL cmdBindIndexBufferDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)offset;
    (void)type;
}

void PAL_CALL cmdDrawDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance)
{
    (void)cmdBuffer;
    (void)vertexCount;
    (void)instanceCount;
    (void)firstVertex;
    (void)firstInstance;
}

void PAL_CALL cmdDrawIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)count;
}

void PAL_CALL cmdDrawIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)countBuffer;
    (void)maxDrawCount;
}

void PAL_CALL cmdDrawIndexedDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance)
{
    (void)cmdBuffer;
    (void)indexCount;
    (void)instanceCount;
    (void)firstIndex;
    (void)vertexOffset;
    (void)firstInstance;
}

void PAL_CALL cmdDrawIndexedIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)count;
}

void PAL_CALL cmdDrawIndexedIndirectCountDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)countBuffer;
    (void)maxDrawCount;
}

void PAL_CALL cmdAccelerationStructureBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info)
{
    (void)cmdBuffer;
    (void)as;
    (void)info;
}

void PAL_CALL cmdImageBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info)
{
    (void)cmdBuffer;
    (void)image;
    (void)subresourceRange;
    (void)info;
}

void PAL_CALL cmdImageOwnershipTransferDebug(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    (void)srcCmdBuffer;
    (void)dstCmdBuffer;
    (void)image;
    (void)subresourceRange;
    (void)srcUsageState;
    (void)srcPipelineStages;
}

void PAL_CALL cmdBufferBarrierDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)info;
}

void PAL_CALL cmdBufferOwnershipTransferDebug(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    (void)srcCmdBuffer;
    (void)dstCmdBuffer;
    (void)buffer;
    (void)srcUsageState;
    (void)srcPipelineStages;
}

void PAL_CALL cmdDispatchDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    (void)cmdBuffer;
    (void)groupCountX;
    (void)groupCountY;
    (void)groupCountZ;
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
    (void)cmdBuffer;
    (void)baseGroupX;
    (void)baseGroupY;
    (void)baseGroupZ;
    (void)groupCountX;
    (void)groupCountY;
    (void)groupCountZ;
}

void PAL_CALL cmdDispatchIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer)
{
    (void)cmdBuffer;
    (void)buffer;
}

void PAL_CALL cmdTraceRaysDebug(
    PalCommandBuffer* cmdBuffer,
    PalShaderBindingTable* sbt,
    uint32_t raygenIndex,
    uint32_t width,
    uint32_t height,
    uint32_t depth)
{
    (void)cmdBuffer;
    (void)sbt;
    (void)raygenIndex;
    (void)width;
    (void)height;
    (void)depth;
}

void PAL_CALL cmdTraceRaysIndirectDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t raygenIndex,
    PalShaderBindingTable* sbt,
    PalBuffer* buffer)
{
    (void)cmdBuffer;
    (void)raygenIndex;
    (void)sbt;
    (void)buffer;
}

void PAL_CALL cmdBindDescriptorSetDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set)
{
    (void)cmdBuffer;
    (void)setIndex;
    (void)set;
}

void PAL_CALL cmdPushConstantsDebug(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value)
{
    (void)cmdBuffer;
    (void)offset;
    (void)size;
    (void)value;
}

void PAL_CALL cmdSetCullModeDebug(
    PalCommandBuffer* cmdBuffer,
    PalCullMode cullMode)
{
    (void)cmdBuffer;
    (void)cullMode;
}

void PAL_CALL cmdSetFrontFaceDebug(
    PalCommandBuffer* cmdBuffer,
    PalFrontFace frontFace)
{
    (void)cmdBuffer;
    (void)frontFace;
}

void PAL_CALL cmdSetPrimitiveTopologyDebug(
    PalCommandBuffer* cmdBuffer,
    PalPrimitiveTopology topology)
{
    (void)cmdBuffer;
    (void)topology;
}

void PAL_CALL cmdSetDepthTestEnableDebug(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    (void)cmdBuffer;
    (void)enable;
}

void PAL_CALL cmdSetDepthWriteEnableDebug(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    (void)cmdBuffer;
    (void)enable;
}

void PAL_CALL cmdSetStencilOpDebug(
    PalCommandBuffer* cmdBuffer,
    PalStencilFaceFlags faceMask,
    PalStencilOp failOp,
    PalStencilOp passOp,
    PalStencilOp depthFailOp,
    PalCompareOp compareOp)
{
    (void)cmdBuffer;
    (void)faceMask;
    (void)failOp;
    (void)passOp;
    (void)depthFailOp;
    (void)compareOp;
}