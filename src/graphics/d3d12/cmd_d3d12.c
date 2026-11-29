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

#include "d3d12_helper.h"
#include "pal2/graphics/cmd.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL cmdBeginD3D12(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info)
{
    (void)cmdBuffer;
    (void)info;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

PalResult PAL_CALL cmdEndD3D12(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}

void PAL_CALL cmdExecuteCommandBufferD3D12(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer)
{
    (void)primaryCmdBuffer;
    (void)secondaryCmdBuffer;
}

void PAL_CALL cmdSetFragmentShadingRateD3D12(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state)
{
    (void)cmdBuffer;
    (void)state;
}

void PAL_CALL cmdDrawMeshTasksD3D12(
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

void PAL_CALL cmdDrawMeshTasksIndirectD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)drawCount;
}

void PAL_CALL cmdDrawMeshTasksIndirectCountD3D12(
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

void PAL_CALL cmdBuildAccelerationStructureD3D12(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info)
{
    (void)cmdBuffer;
    (void)info;
}

void PAL_CALL cmdBeginRenderingD3D12(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info)
{
    (void)cmdBuffer;
    (void)info;
}

void PAL_CALL cmdEndRenderingD3D12(PalCommandBuffer* cmdBuffer)
{
    (void)cmdBuffer;
}

void PAL_CALL cmdCopyBufferD3D12(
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

void PAL_CALL cmdCopyBufferToImageD3D12(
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

void PAL_CALL cmdCopyImageD3D12(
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

void PAL_CALL cmdCopyImageToBufferD3D12(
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

void PAL_CALL cmdBindPipelineD3D12(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline)
{
    (void)cmdBuffer;
    (void)pipeline;
}

void PAL_CALL cmdSetViewportD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports)
{
    (void)cmdBuffer;
    (void)count;
    (void)viewports;
}

void PAL_CALL cmdSetScissorsD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors)
{
    (void)cmdBuffer;
    (void)count;
    (void)scissors;
}

void PAL_CALL cmdBindVertexBuffersD3D12(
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

void PAL_CALL cmdBindIndexBufferD3D12(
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

void PAL_CALL cmdDrawD3D12(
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

void PAL_CALL cmdDrawIndirectD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)count;
}

void PAL_CALL cmdDrawIndirectCountD3D12(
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

void PAL_CALL cmdDrawIndexedD3D12(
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

void PAL_CALL cmdDrawIndexedIndirectD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)count;
}

void PAL_CALL cmdDrawIndexedIndirectCountD3D12(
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

void PAL_CALL cmdAccelerationStructureBarrierD3D12(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info)
{
    (void)cmdBuffer;
    (void)as;
    (void)info;
}

void PAL_CALL cmdImageBarrierD3D12(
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

void PAL_CALL cmdImageOwnershipTransferD3D12(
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

void PAL_CALL cmdBufferBarrierD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info)
{
    (void)cmdBuffer;
    (void)buffer;
    (void)info;
}

void PAL_CALL cmdBufferOwnershipTransferD3D12(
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

void PAL_CALL cmdDispatchD3D12(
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

void PAL_CALL cmdDispatchBaseD3D12(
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

void PAL_CALL cmdDispatchIndirectD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer)
{
    (void)cmdBuffer;
    (void)buffer;
}

void PAL_CALL cmdTraceRaysD3D12(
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

void PAL_CALL cmdTraceRaysIndirectD3D12(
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

void PAL_CALL cmdBindDescriptorSetD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set)
{
    (void)cmdBuffer;
    (void)setIndex;
    (void)set;
}

void PAL_CALL cmdPushConstantsD3D12(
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

void PAL_CALL cmdSetCullModeD3D12(
    PalCommandBuffer* cmdBuffer,
    PalCullMode cullMode)
{
    (void)cmdBuffer;
    (void)cullMode;
}

void PAL_CALL cmdSetFrontFaceD3D12(
    PalCommandBuffer* cmdBuffer,
    PalFrontFace frontFace)
{
    (void)cmdBuffer;
    (void)frontFace;
}

void PAL_CALL cmdSetPrimitiveTopologyD3D12(
    PalCommandBuffer* cmdBuffer,
    PalPrimitiveTopology topology)
{
    (void)cmdBuffer;
    (void)topology;
}

void PAL_CALL cmdSetDepthTestEnableD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    (void)cmdBuffer;
    (void)enable;
}

void PAL_CALL cmdSetDepthWriteEnableD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBool enable)
{
    (void)cmdBuffer;
    (void)enable;
}

void PAL_CALL cmdSetStencilOpD3D12(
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

#endif // PAL_HAS_D3D12_BACKEND