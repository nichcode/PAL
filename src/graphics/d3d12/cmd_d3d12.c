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

/* =========================================================================
 * Helper
 * ========================================================================= */

static D3D12_RENDER_PASS_FLAGS renderingFlagToD3D12(PalRenderingFlags flags)
{
    D3D12_RENDER_PASS_FLAGS renderingFlags = D3D12_RENDER_PASS_FLAG_NONE;
    if (flags & PAL_RENDERING_FLAG_RESUMING) {
        renderingFlags |= D3D12_RENDER_PASS_FLAG_RESUMING_PASS;
    }

    if (flags & PAL_RENDERING_FLAG_SUSPENDING) {
        renderingFlags |= D3D12_RENDER_PASS_FLAG_SUSPENDING_PASS;
    }

    return renderingFlags;
}

static D3D12_RESOURCE_STATES barrierToD3D12(PalUsageState state)
{
    switch (state) {
    case PAL_USAGE_STATE_UNDEFINED: {
        return D3D12_RESOURCE_STATE_COMMON;
    }

    case PAL_USAGE_STATE_PRESENT: {
        return D3D12_RESOURCE_STATE_PRESENT;
    }

    case PAL_USAGE_STATE_COLOR_ATTACHMENT_WRITE: {
        return D3D12_RESOURCE_STATE_RENDER_TARGET;
    }

    case PAL_USAGE_STATE_DEPTH_ATTACHMENT_READ:
    case PAL_USAGE_STATE_STENCIL_ATTACHMENT_READ: {
        return D3D12_RESOURCE_STATE_DEPTH_READ;
    }

    case PAL_USAGE_STATE_DEPTH_ATTACHMENT_WRITE:
    case PAL_USAGE_STATE_STENCIL_ATTACHMENT_WRITE: {
        return D3D12_RESOURCE_STATE_DEPTH_WRITE;
    }

    case PAL_USAGE_STATE_FRAGMENT_SHADING_RATE_ATTACHMENT_READ: {
        return D3D12_RESOURCE_STATE_SHADING_RATE_SOURCE;
    }

    case PAL_USAGE_STATE_TRANSFER_READ: {
        return D3D12_RESOURCE_STATE_COPY_SOURCE;
    }

    case PAL_USAGE_STATE_TRANSFER_WRITE:
    case PAL_USAGE_STATE_HOST_READ: {
        return D3D12_RESOURCE_STATE_COPY_DEST;
    }

    case PAL_USAGE_STATE_VERTEX_READ:
    case PAL_USAGE_STATE_UNIFORM_READ: {
        return D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
    }

    case PAL_USAGE_STATE_INDEX_READ: {
        return D3D12_RESOURCE_STATE_INDEX_BUFFER;
    }

    case PAL_USAGE_STATE_INDIRECT_READ: {
        return D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT;
    }

    case PAL_USAGE_STATE_SHADER_READ: {
        return D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
    }

    case PAL_USAGE_STATE_STORAGE_READ:
    case PAL_USAGE_STATE_SHADER_WRITE:
    case PAL_USAGE_STATE_STORAGE_WRITE: {
        return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    }

    case PAL_USAGE_STATE_HOST_WRITE: {
        return D3D12_RESOURCE_STATE_GENERIC_READ;
    }

    case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_READ:
    case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_WRITE: {
        return D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE;
    }
    }

    return D3D12_RESOURCE_STATE_COMMON;
}

static D3D12_RESOLVE_MODE resolveModeToD3D12(PalResolveMode mode)
{
    switch (mode) {
    case PAL_RESOLVE_MODE_AVERAGE:
        return D3D12_RESOLVE_MODE_AVERAGE;

    case PAL_RESOLVE_MODE_MIN:
        return D3D12_RESOLVE_MODE_MIN;

    case PAL_RESOLVE_MODE_MAX:
        return D3D12_RESOLVE_MODE_MAX;
    }

    return D3D12_RESOLVE_MODE_DECOMPRESS;
}

static void commitShaderBindingTable(
    CommandBufferD3D12* cmdBuffer,
    ShaderBindingTableD3D12* sbt)
{
    if (!sbt->isDirty) {
        return;
    }

    cmdBuffer->handle->lpVtbl->CopyBufferRegion(
        cmdBuffer->handle,
        sbt->buffer,
        0,
        sbt->stagingBuffer,
        0,
        sbt->stagingBufferSize);

    D3D12_RESOURCE_BARRIER barrier = {0};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.pResource = sbt->buffer;

    cmdBuffer->handle->lpVtbl->ResourceBarrier(cmdBuffer->handle, 1, &barrier);
    sbt->isDirty = PAL_FALSE;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL cmdBeginD3D12(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingLayoutInfo* info)
{
    (void)info;

    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    HRESULT result = cmdBufferDx->allocatorDx->lpVtbl->Reset(cmdBufferDx->allocatorDx);
    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    result = cmdBufferDx->handle->lpVtbl->Reset(cmdBufferDx->handle, cmdBufferDx->allocatorDx, nullptr);

    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    pollMessagesD3D12(cmdBufferDx->device);
    palLinearReset(&cmdBufferDx->allocator);
    cmdBufferDx->pipeline = nullptr;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL cmdEndD3D12(PalCommandBuffer* cmdBuffer)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    HRESULT result = cmdBufferDx->handle->lpVtbl->Close(cmdBufferDx->handle);
    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    pollMessagesD3D12(cmdBufferDx->device);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL cmdExecuteCommandBufferD3D12(
    PalCommandBuffer* primaryCmdBuffer,
    PalCommandBuffer* secondaryCmdBuffer)
{
    CommandBufferD3D12* primaryCmdBufferImpl = (CommandBufferD3D12*)primaryCmdBuffer;
    CommandBufferD3D12* secondaryCmdBufferImpl = (CommandBufferD3D12*)secondaryCmdBuffer;

    primaryCmdBufferImpl->handle->lpVtbl->ExecuteBundle(
        primaryCmdBufferImpl->handle,
        (ID3D12GraphicsCommandList*)secondaryCmdBufferImpl->handle);
}

void PAL_CALL cmdSetFragmentShadingRateD3D12(
    PalCommandBuffer* cmdBuffer,
    const PalFragmentShadingRateState* state)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    D3D12_SHADING_RATE shadingRate = shadingRateToD3D12(state->rate);
    D3D12_SHADING_RATE_COMBINER combinerOps[2];
    for (int i = 0; i < 2; i++) {
        combinerOps[i] = combinerOpsToD3D12(state->combinerOps[i]);
    }

    cmdBufferDx->handle->lpVtbl->RSSetShadingRate(cmdBufferDx->handle, shadingRate, combinerOps);
}

void PAL_CALL cmdDrawMeshTasksD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    cmdBufferDx->handle->lpVtbl->DispatchMesh(cmdBufferDx->handle, groupCountX, groupCountY, groupCountZ);
}

void PAL_CALL cmdDrawMeshTasksIndirectD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t drawCount)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    DeviceD3D12* device = cmdBufferDx->device;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;

    cmdBufferDx->handle->lpVtbl->ExecuteIndirect(
        cmdBufferDx->handle,
        device->meshSignature,
        drawCount,
        bufferDx->handle,
        0,
        nullptr,
        0);
}

void PAL_CALL cmdDrawMeshTasksIndirectCountD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    DeviceD3D12* device = cmdBufferDx->device;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    BufferD3D12* countBufferDx = (BufferD3D12*)countBuffer;

    cmdBufferDx->handle->lpVtbl->ExecuteIndirect(
        cmdBufferDx->handle,
        device->meshSignature,
        maxDrawCount,
        bufferDx->handle,
        0,
        countBufferDx->handle,
        0);
}

void PAL_CALL cmdBuildAccelerationStructureD3D12(
    PalCommandBuffer* cmdBuffer,
    const PalAccelerationStructureBuildInfo* info)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC buildInfo = {0};

    if (info->type == PAL_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL) {
        D3D12_RAYTRACING_GEOMETRY_DESC* geometries = palLinearAlloc(
            &cmdBufferDx->allocator,
            sizeof(D3D12_RAYTRACING_GEOMETRY_DESC) * info->count,
            0);

        memset(geometries, 0, sizeof(D3D12_RAYTRACING_GEOMETRY_DESC) * info->count);
        fillBuildInfoD3D12(info, geometries, &buildInfo);
        cmdBufferDx->handle->lpVtbl->BuildRaytracingAccelerationStructure(cmdBufferDx->handle, &buildInfo, 0, nullptr);

    } else {
        fillBuildInfoD3D12(info, nullptr, &buildInfo);
        cmdBufferDx->handle->lpVtbl->BuildRaytracingAccelerationStructure(cmdBufferDx->handle, &buildInfo, 0, nullptr);
    }
}

void PAL_CALL cmdBeginRenderingD3D12(
    PalCommandBuffer* cmdBuffer,
    const PalRenderingInfo* info)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    D3D12_RENDER_PASS_RENDER_TARGET_DESC colorAttachments[MAX_ATTACHMENTS];
    D3D12_RENDER_PASS_DEPTH_STENCIL_DESC depthStencilAttachment = {0};
    D3D12_CPU_DESCRIPTOR_HANDLE colorCpuHandles[MAX_ATTACHMENTS];
    D3D12_CPU_DESCRIPTOR_HANDLE depthStencilCpuHandle = {0};
    memset(colorAttachments, 0, sizeof(D3D12_RENDER_PASS_RENDER_TARGET_DESC) * MAX_ATTACHMENTS);

    for (uint32_t i = 0; i < info->colorAttachentCount; i++) {
        D3D12_RENDER_PASS_RENDER_TARGET_DESC* attachment = &colorAttachments[i];
        const PalAttachmentDesc* desc = &info->colorAttachments[i];
        ImageViewD3D12* imageView = (ImageViewD3D12*)desc->imageView;
        ImageViewD3D12* resolveImageView = (ImageViewD3D12*)desc->resolveImageView;
        RTVHeapAllocator* allocator = &imageView->device->rtvAllocator;

        colorCpuHandles[i].ptr = getDescriptorHandleD3D12(
            imageView->heapIndex,
            allocator->incrementSize,
            allocator->baseOffset);

        attachment->BeginningAccess.Clear.ClearValue.Color[0] = desc->clearValue.color[0];
        attachment->BeginningAccess.Clear.ClearValue.Color[1] = desc->clearValue.color[1];
        attachment->BeginningAccess.Clear.ClearValue.Color[2] = desc->clearValue.color[2];
        attachment->BeginningAccess.Clear.ClearValue.Color[3] = desc->clearValue.color[3];

        if (desc->loadOp == PAL_LOAD_OP_CLEAR) {
            attachment->BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
        } else if (desc->loadOp == PAL_LOAD_OP_LOAD) {
            attachment->BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
        } else if (desc->loadOp == PAL_LOAD_OP_DONT_CARE) {
            attachment->BeginningAccess.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_DISCARD;
        }

        if (desc->storeOp == PAL_STORE_OP_STORE) {
            attachment->EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
        } else if (desc->storeOp == PAL_STORE_OP_DONT_CARE) {
            attachment->EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_DISCARD;
        }

        attachment->cpuDescriptor = colorCpuHandles[i];
        if (resolveImageView) {
            attachment->EndingAccess.Resolve.pDstResource = resolveImageView->image->handle;
            attachment->EndingAccess.Resolve.Format = resolveImageView->format;
            attachment->EndingAccess.Resolve.ResolveMode = resolveModeToD3D12(desc->resolveMode);
            attachment->EndingAccess.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_RESOLVE;
        }
    }

    if (info->depthStencilAttachment) {
        const PalAttachmentDesc* desc = info->depthStencilAttachment;
        ImageViewD3D12* imageView = (ImageViewD3D12*)desc->imageView;
        ImageViewD3D12* resolveImageView = (ImageViewD3D12*)desc->resolveImageView;
        DSVHeapAllocator* allocator = &imageView->device->dsvAllocator;

        depthStencilCpuHandle.ptr = getDescriptorHandleD3D12(
            imageView->heapIndex,
            allocator->incrementSize,
            allocator->baseOffset);

        D3D12_RENDER_PASS_BEGINNING_ACCESS* depthBegin = &depthStencilAttachment.DepthBeginningAccess;
        D3D12_RENDER_PASS_BEGINNING_ACCESS* stencilBegin = &depthStencilAttachment.StencilBeginningAccess;
        D3D12_RENDER_PASS_ENDING_ACCESS* depthEnd = &depthStencilAttachment.DepthEndingAccess;
        D3D12_RENDER_PASS_ENDING_ACCESS* stencilEnd = &depthStencilAttachment.StencilEndingAccess;

        depthBegin->Clear.ClearValue.DepthStencil.Depth = desc->clearValue.depth;
        depthBegin->Clear.ClearValue.DepthStencil.Stencil = (UINT8)desc->clearValue.stencil;
        stencilBegin->Clear.ClearValue.DepthStencil.Depth = desc->clearValue.depth;
        stencilBegin->Clear.ClearValue.DepthStencil.Stencil = (UINT8)desc->clearValue.stencil;

        if (desc->loadOp == PAL_LOAD_OP_CLEAR) {
            depthBegin->Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
        } else if (desc->loadOp == PAL_LOAD_OP_LOAD) {
            depthBegin->Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
        } else if (desc->loadOp == PAL_LOAD_OP_DONT_CARE) {
            depthBegin->Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_DISCARD;
        }

        if (desc->storeOp == PAL_STORE_OP_STORE) {
            depthEnd->Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
        } else if (desc->storeOp == PAL_STORE_OP_DONT_CARE) {
            depthEnd->Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_DISCARD;
        }

        if (desc->stencilLoadOp == PAL_LOAD_OP_CLEAR) {
            stencilBegin->Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
        } else if (desc->stencilLoadOp == PAL_LOAD_OP_LOAD) {
            stencilBegin->Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
        } else if (desc->stencilLoadOp == PAL_LOAD_OP_DONT_CARE) {
            stencilBegin->Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_DISCARD;
        }

        if (desc->stencilStoreOp == PAL_STORE_OP_STORE) {
            stencilEnd->Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
        } else if (desc->stencilStoreOp == PAL_STORE_OP_DONT_CARE) {
            stencilEnd->Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_DISCARD;
        }

        depthStencilAttachment.cpuDescriptor = depthStencilCpuHandle;
        if (resolveImageView) {
            depthEnd->Resolve.pDstResource = resolveImageView->image->handle;
            depthEnd->Resolve.Format = resolveImageView->format;
            depthEnd->Resolve.ResolveMode = resolveModeToD3D12(desc->resolveMode);

            depthEnd->Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_RESOLVE;
            stencilEnd->Resolve.pDstResource = depthEnd->Resolve.pDstResource;
            stencilEnd->Resolve.Format = depthEnd->Resolve.Format;
            stencilEnd->Resolve.ResolveMode = depthEnd->Resolve.ResolveMode;
            stencilEnd->Type = depthEnd->Type;
        }

        PalBool hasStencil = (imageView->format == DXGI_FORMAT_D24_UNORM_S8_UINT ||
                              imageView->format == DXGI_FORMAT_D32_FLOAT_S8X24_UINT);

        if (!hasStencil) {
            stencilBegin->Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS;
            stencilEnd->Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS;
        }
    }

    D3D12_CPU_DESCRIPTOR_HANDLE* tmpCpuHandle = nullptr;
    D3D12_RENDER_PASS_DEPTH_STENCIL_DESC* tmpDesc = nullptr;
    if (info->depthStencilAttachment) {
        tmpCpuHandle = &depthStencilCpuHandle;
        tmpDesc = &depthStencilAttachment;
    }

    cmdBufferDx->handle->lpVtbl->OMSetRenderTargets(
        cmdBufferDx->handle,
        info->colorAttachentCount,
        colorCpuHandles,
        FALSE,
        tmpCpuHandle);

    D3D12_RENDER_PASS_FLAGS flags = renderingFlagToD3D12(info->flags);
    cmdBufferDx->handle->lpVtbl->BeginRenderPass(
        cmdBufferDx->handle,
        info->colorAttachentCount,
        colorAttachments,
        tmpDesc,
        flags);
}

void PAL_CALL cmdEndRenderingD3D12(PalCommandBuffer* cmdBuffer)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    cmdBufferDx->handle->lpVtbl->EndRenderPass(cmdBufferDx->handle);
}

void PAL_CALL cmdCopyBufferD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dst,
    PalBuffer* src,
    const PalBufferCopyInfo* copyInfo)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    BufferD3D12* dstBuffer = (BufferD3D12*)dst;
    BufferD3D12* srcBuffer = (BufferD3D12*)src;

    cmdBufferDx->handle->lpVtbl->CopyBufferRegion(
        cmdBufferDx->handle,
        dstBuffer->handle,
        copyInfo->dstOffset,
        srcBuffer->handle,
        copyInfo->srcOffset,
        copyInfo->size);
}

void PAL_CALL cmdCopyBufferToImageD3D12(
    PalCommandBuffer* cmdBuffer,
    PalImage* dstImage,
    PalBuffer* srcBuffer,
    const PalBufferImageCopyInfo* copyInfo)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    ImageD3D12* dst = (ImageD3D12*)dstImage;
    BufferD3D12* src = (BufferD3D12*)srcBuffer;

    D3D12_TEXTURE_COPY_LOCATION dstLocation = {0};
    dstLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dstLocation.pResource = dst->handle;

    D3D12_TEXTURE_COPY_LOCATION srcLocation = {0};
    srcLocation.pResource = src->handle;
    srcLocation.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;

    D3D12_PLACED_SUBRESOURCE_FOOTPRINT* footPrint = &srcLocation.PlacedFootprint;
    footPrint->Offset = copyInfo->bufferOffset;
    footPrint->Footprint.Width = copyInfo->imageWidth;
    footPrint->Footprint.Height = copyInfo->imageHeight;
    footPrint->Footprint.Depth = copyInfo->imageDepth;

    footPrint->Footprint.Format = formatToD3D12(dst->info.format);
    uint32_t imageFormatSize = getFormatSizeD3D12(dst->info.format);
    uint64_t rowPitch = alignUp((uint64_t)copyInfo->imageWidth * imageFormatSize, TEXTURE_PITCH);
    footPrint->Footprint.RowPitch = (UINT)rowPitch;

    uint32_t planeCount = 1;
    if (copyInfo->imageAspect == PAL_IMAGE_ASPECT_DEPTH_STENCIL) {
        planeCount = 2;
    }

    D3D12_BOX box = {0};
    box.right = copyInfo->imageWidth;
    box.bottom = copyInfo->imageHeight;
    box.back = copyInfo->imageDepth;

    uint32_t level = copyInfo->ImageMipLevel;
    uint32_t startLayer = copyInfo->ImageStartArrayLayer;
    uint32_t layerCount = copyInfo->ImageArrayLayerCount;
    uint32_t maxLayers = dst->info.arrayLayerCount;
    uint32_t maxLevels = dst->info.mipLevelCount;

    for (uint32_t plane = 0; plane < planeCount; plane++) {
        for (uint32_t layer = startLayer; layer < startLayer + layerCount; layer++) {
            uint32_t index = level + (layer * maxLevels) + (plane * maxLevels * maxLayers);
            dstLocation.SubresourceIndex = index;

            cmdBufferDx->handle->lpVtbl->CopyTextureRegion(
                cmdBufferDx->handle,
                &dstLocation,
                (UINT)copyInfo->imageOffsetX,
                (UINT)copyInfo->imageOffsetY,
                (UINT)copyInfo->imageOffsetZ,
                &srcLocation,
                &box);
        }
    }
}

void PAL_CALL cmdCopyImageD3D12(
    PalCommandBuffer* cmdBuffer,
    PalImage* dst,
    PalImage* src,
    const PalImageCopyInfo* copyInfo)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    ImageD3D12* dstImage = (ImageD3D12*)dst;
    ImageD3D12* srcImage = (ImageD3D12*)src;

    D3D12_TEXTURE_COPY_LOCATION dstLocation = {0};
    dstLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dstLocation.pResource = dstImage->handle;

    D3D12_TEXTURE_COPY_LOCATION srcLocation = {0};
    srcLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    srcLocation.pResource = srcImage->handle;

    D3D12_BOX box = {0};
    box.left = (UINT)copyInfo->srcOffsetX;
    box.top = (UINT)copyInfo->srcOffsetY;
    box.front = (UINT)copyInfo->srcOffsetZ;
    box.right = (UINT)copyInfo->srcOffsetX + copyInfo->width;
    box.bottom = (UINT)copyInfo->srcOffsetY + copyInfo->height;
    box.back = (UINT)copyInfo->srcOffsetZ + copyInfo->depth;

    uint32_t planeCount = 1;
    uint32_t layerCount = copyInfo->arrayLayerCount;
    if (copyInfo->aspect == PAL_IMAGE_ASPECT_DEPTH_STENCIL) {
        planeCount = 2;
    }

    uint32_t dstLevel = copyInfo->dstMipLevel;
    uint32_t dstStartLayer = copyInfo->dstStartArrayLayer;
    uint32_t dstMaxLayers = dstImage->info.arrayLayerCount;
    uint32_t dstMaxLevels = dstImage->info.mipLevelCount;

    uint32_t srcLevel = copyInfo->srcMipLevel;
    uint32_t srcStartLayer = copyInfo->srcStartArrayLayer;
    uint32_t srcMaxLayers = srcImage->info.arrayLayerCount;
    uint32_t srcMaxLevels = srcImage->info.mipLevelCount;

    for (uint32_t plane = 0; plane < planeCount; plane++) {
        for (uint32_t layer = 0; layer < layerCount; layer++) {
            uint32_t dstIndex = dstLevel + ((dstStartLayer + layer) * dstMaxLevels) +
                                (plane * dstMaxLevels * dstMaxLayers);
            uint32_t srcIndex = srcLevel + ((srcStartLayer + layer) * srcMaxLevels) +
                                (plane * srcMaxLevels * srcMaxLayers);

            dstLocation.SubresourceIndex = dstIndex;
            srcLocation.SubresourceIndex = srcIndex;

            cmdBufferDx->handle->lpVtbl->CopyTextureRegion(
                cmdBufferDx->handle,
                &dstLocation,
                (UINT)copyInfo->dstOffsetX,
                (UINT)copyInfo->dstOffsetY,
                (UINT)copyInfo->dstOffsetZ,
                &srcLocation,
                &box);
        }
    }
}

void PAL_CALL cmdCopyImageToBufferD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* dstBuffer,
    PalImage* srcImage,
    const PalBufferImageCopyInfo* copyInfo)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    BufferD3D12* dst = (BufferD3D12*)dstBuffer;
    ImageD3D12* src = (ImageD3D12*)srcImage;
    D3D12_TEXTURE_COPY_LOCATION dstLocation = {0};
    dstLocation.pResource = dst->handle;
    dstLocation.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;

    D3D12_PLACED_SUBRESOURCE_FOOTPRINT* footPrint = &dstLocation.PlacedFootprint;
    footPrint->Offset = copyInfo->bufferOffset;
    footPrint->Footprint.Width = copyInfo->imageWidth;
    footPrint->Footprint.Height = copyInfo->imageHeight;
    footPrint->Footprint.Depth = copyInfo->imageDepth;
    footPrint->Footprint.Format = formatToD3D12(src->info.format);

    D3D12_TEXTURE_COPY_LOCATION srcLocation = {0};
    srcLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    srcLocation.pResource = src->handle;
    uint32_t imageFormatSize = getFormatSizeD3D12(src->info.format);
    uint64_t rowPitch = alignUp((uint64_t)copyInfo->imageWidth * imageFormatSize, TEXTURE_PITCH);
    footPrint->Footprint.RowPitch = (UINT)rowPitch;

    D3D12_BOX box = {0};
    box.left = (UINT)copyInfo->imageOffsetX;
    box.top = (UINT)copyInfo->imageOffsetY;
    box.front = (UINT)copyInfo->imageOffsetZ;
    box.right = (UINT)copyInfo->imageOffsetX + copyInfo->imageWidth;
    box.bottom = (UINT)copyInfo->imageOffsetY + copyInfo->imageHeight;
    box.back = (UINT)copyInfo->imageOffsetZ + copyInfo->imageDepth;

    uint32_t planeCount = 1;
    if (copyInfo->imageAspect == PAL_IMAGE_ASPECT_DEPTH_STENCIL) {
        planeCount = 2;
    }

    uint32_t level = copyInfo->ImageMipLevel;
    uint32_t startLayer = copyInfo->ImageStartArrayLayer;
    uint32_t layerCount = copyInfo->ImageArrayLayerCount;
    uint32_t maxLayers = src->info.arrayLayerCount;
    uint32_t maxLevels = src->info.mipLevelCount;

    for (uint32_t plane = 0; plane < planeCount; plane++) {
        for (uint32_t layer = startLayer; layer < startLayer + layerCount; layer++) {
            uint32_t index = level + (layer * maxLevels) + (plane * maxLevels * maxLayers);
            srcLocation.SubresourceIndex = index;

            cmdBufferDx->handle->lpVtbl->CopyTextureRegion(
                cmdBufferDx->handle,
                &dstLocation,
                0,
                0,
                0,
                &srcLocation,
                &box);
        }
    }
}

void PAL_CALL cmdBindPipelineD3D12(
    PalCommandBuffer* cmdBuffer,
    PalPipeline* pipeline)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    PipelineD3D12* pipelineDx = (PipelineD3D12*)pipeline;

    if (pipelineDx->type == RAY_TRACING_PIPELINE) {
        cmdBufferDx->handle->lpVtbl->SetPipelineState1(cmdBufferDx->handle, pipelineDx->handle);
        cmdBufferDx->handle->lpVtbl->SetComputeRootSignature(cmdBufferDx->handle, pipelineDx->layout->handle);
    } else {

        cmdBufferDx->handle->lpVtbl->SetPipelineState(cmdBufferDx->handle, pipelineDx->handle);
        if (pipelineDx->type == GRAPHICS_PIPELINE) {
            cmdBufferDx->handle->lpVtbl->IASetPrimitiveTopology(cmdBufferDx->handle, pipelineDx->topology);
            cmdBufferDx->handle->lpVtbl->SetGraphicsRootSignature(cmdBufferDx->handle, pipelineDx->layout->handle);

            if (pipelineDx->hasFsr) {
                cmdBufferDx->handle->lpVtbl->RSSetShadingRate(
                    cmdBufferDx->handle,
                    pipelineDx->shadingRate,
                    pipelineDx->combinerOps);
            }

        } else {
            cmdBufferDx->handle->lpVtbl->SetComputeRootSignature(cmdBufferDx->handle, pipelineDx->layout->handle);
        }
    }
    cmdBufferDx->pipeline = pipelineDx;
}

void PAL_CALL cmdSetViewportD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalViewport* viewports)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    D3D12_VIEWPORT viewportsDx[D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    for (uint32_t i = 0; i < count; i++) {
        D3D12_VIEWPORT* tmp = &viewportsDx[i];
        tmp->TopLeftX = viewports[i].x;
        tmp->TopLeftY = viewports[i].y;
        tmp->Width = viewports[i].width;
        tmp->Height = viewports[i].height;
        tmp->MinDepth = viewports[i].minDepth;
        tmp->MaxDepth = viewports[i].maxDepth;
    }
    cmdBufferDx->handle->lpVtbl->RSSetViewports(cmdBufferDx->handle, count, viewportsDx);
}

void PAL_CALL cmdSetScissorsD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t count,
    const PalRect2D* scissors)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    D3D12_RECT scissorsDx[D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];

    for (uint32_t i = 0; i < count; i++) {
        D3D12_RECT* tmp = &scissorsDx[i];
        tmp->left = scissors[i].x;
        tmp->top = scissors[i].y;
        tmp->right = scissors[i].x + (LONG)scissors[i].width;
        tmp->bottom = scissors[i].y + (LONG)scissors[i].height;
    }
    cmdBufferDx->handle->lpVtbl->RSSetScissorRects(cmdBufferDx->handle, count, scissorsDx);
}

void PAL_CALL cmdBindVertexBuffersD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t firstSlot,
    uint32_t count,
    PalBuffer* const* buffers,
    const uint64_t* offsets)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    PipelineD3D12* pipeline = cmdBufferDx->pipeline;
    D3D12_VERTEX_BUFFER_VIEW* views = palLinearAlloc(
        &cmdBufferDx->allocator,
        sizeof(D3D12_VERTEX_BUFFER_VIEW) * count,
        0);

    for (uint32_t i = 0; i < count; i++) {
        BufferD3D12* tmp = (BufferD3D12*)buffers[i];
        views[i].BufferLocation = tmp->handle->lpVtbl->GetGPUVirtualAddress(tmp->handle) + offsets[i];
        views[i].SizeInBytes = (UINT)(tmp->size - offsets[i]);
        views[i].StrideInBytes = pipeline->strides[firstSlot + i];
    }

    cmdBufferDx->handle->lpVtbl->IASetVertexBuffers(cmdBufferDx->handle, firstSlot, count, views);
}

void PAL_CALL cmdBindIndexBufferD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint64_t offset,
    PalIndexType type)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    D3D12_INDEX_BUFFER_VIEW view = {0};
    BufferD3D12* indexBuffer = (BufferD3D12*)buffer;
    view.BufferLocation = indexBuffer->handle->lpVtbl->GetGPUVirtualAddress(indexBuffer->handle) + offset;
    view.SizeInBytes = (UINT)(indexBuffer->size - offset);

    if (type == PAL_INDEX_TYPE_UINT16) {
        view.Format = DXGI_FORMAT_R16_UINT;
    } else {
        view.Format = DXGI_FORMAT_R32_UINT;
    }

    cmdBufferDx->handle->lpVtbl->IASetIndexBuffer(cmdBufferDx->handle, &view);
}

void PAL_CALL cmdDrawD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t vertexCount,
    uint32_t instanceCount,
    uint32_t firstVertex,
    uint32_t firstInstance)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    cmdBufferDx->handle->lpVtbl->DrawInstanced(
        cmdBufferDx->handle,
        vertexCount,
        instanceCount,
        firstVertex,
        firstInstance);
}

void PAL_CALL cmdDrawIndirectD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    DeviceD3D12* device = cmdBufferDx->device;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;

    cmdBufferDx->handle->lpVtbl->ExecuteIndirect(
        cmdBufferDx->handle,
        device->drawSignature,
        count,
        bufferDx->handle,
        0,
        nullptr,
        0);
}

void PAL_CALL cmdDrawIndirectCountD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    DeviceD3D12* device = cmdBufferDx->device;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    BufferD3D12* countBufferDx = (BufferD3D12*)countBuffer;

    cmdBufferDx->handle->lpVtbl->ExecuteIndirect(
        cmdBufferDx->handle,
        device->drawSignature,
        maxDrawCount,
        bufferDx->handle,
        0,
        countBufferDx->handle,
        0);
}

void PAL_CALL cmdDrawIndexedD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t indexCount,
    uint32_t instanceCount,
    uint32_t firstIndex,
    int32_t vertexOffset,
    uint32_t firstInstance)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    cmdBufferDx->handle->lpVtbl->DrawIndexedInstanced(
        cmdBufferDx->handle,
        indexCount,
        instanceCount,
        firstIndex,
        vertexOffset,
        firstInstance);
}

void PAL_CALL cmdDrawIndexedIndirectD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    uint32_t count)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    DeviceD3D12* device = cmdBufferDx->device;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;

    cmdBufferDx->handle->lpVtbl->ExecuteIndirect(
        cmdBufferDx->handle,
        device->drawIndexedSignature,
        count,
        bufferDx->handle,
        0,
        nullptr,
        0);
}

void PAL_CALL cmdDrawIndexedIndirectCountD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    PalBuffer* countBuffer,
    uint32_t maxDrawCount)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    DeviceD3D12* device = cmdBufferDx->device;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    BufferD3D12* countBufferDx = (BufferD3D12*)countBuffer;

    cmdBufferDx->handle->lpVtbl->ExecuteIndirect(
        cmdBufferDx->handle,
        device->drawIndexedSignature,
        maxDrawCount,
        bufferDx->handle,
        0,
        countBufferDx->handle,
        0);
}

void PAL_CALL cmdAccelerationStructureBarrierD3D12(
    PalCommandBuffer* cmdBuffer,
    PalAccelerationStructure* as,
    const PalBarrierInfo* info)
{
    (void)info;

    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    AccelerationStructureD3D12* asImpl = (AccelerationStructureD3D12*)as;
    D3D12_RESOURCE_BARRIER barrier = {0};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
    barrier.UAV.pResource = asImpl->handle;
    cmdBufferDx->handle->lpVtbl->ResourceBarrier(cmdBufferDx->handle, 1, &barrier);
}

void PAL_CALL cmdImageBarrierD3D12(
    PalCommandBuffer* cmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    const PalBarrierInfo* info)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    ImageD3D12* imageImpl = (ImageD3D12*)image;
    D3D12_RESOURCE_STATES oldState = barrierToD3D12(info->oldState);
    D3D12_RESOURCE_STATES newState = barrierToD3D12(info->newState);
    D3D12_RESOURCE_BARRIER barrier = {0};

    if (oldState == newState) {
        if (oldState == D3D12_RESOURCE_STATE_UNORDERED_ACCESS) {
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
            barrier.UAV.pResource = imageImpl->handle;
            cmdBufferDx->handle->lpVtbl->ResourceBarrier(cmdBufferDx->handle, 1, &barrier);
        }
        return;
    }

    uint32_t planeCount = 1;
    if (subresourceRange->aspect == PAL_IMAGE_ASPECT_DEPTH_STENCIL) {
        planeCount = 2;
    }

    uint32_t levelCount = subresourceRange->mipLevelCount;
    uint32_t layerCount = subresourceRange->layerArrayCount;
    uint32_t startLevel = subresourceRange->startMipLevel;
    uint32_t startLayer = subresourceRange->startArrayLayer;
    uint32_t maxLevels = imageImpl->info.mipLevelCount;
    uint32_t maxLayers = imageImpl->info.arrayLayerCount;
    uint32_t barrierCount = layerCount * levelCount * planeCount;

    if (startLevel == 0 && levelCount == maxLevels && startLayer == 0 && layerCount == maxLayers) {
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = imageImpl->handle;
        barrier.Transition.StateBefore = oldState;
        barrier.Transition.StateAfter = newState;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        cmdBufferDx->handle->lpVtbl->ResourceBarrier(cmdBufferDx->handle, 1, &barrier);
        return;
    }

    if (levelCount == 1 && layerCount == 1 && planeCount == 1) {
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = imageImpl->handle;
        barrier.Transition.StateBefore = oldState;
        barrier.Transition.StateAfter = newState;
        barrier.Transition.Subresource = startLevel + startLayer * maxLevels;
        cmdBufferDx->handle->lpVtbl->ResourceBarrier(cmdBufferDx->handle, 1, &barrier);
        return;
    }

    D3D12_RESOURCE_BARRIER* barriers = palLinearAlloc(
        &cmdBufferDx->allocator,
        sizeof(D3D12_RESOURCE_BARRIER) * barrierCount,
        0);

    uint32_t count = 0;
    for (uint32_t plane = 0; plane < planeCount; plane++) {
        for (uint32_t layer = startLayer; layer < startLayer + layerCount; layer++) {
            for (uint32_t level = startLevel; level < startLevel + levelCount; level++) {
                uint32_t index = level + (layer * maxLevels) + (plane * maxLevels * maxLayers);
                D3D12_RESOURCE_BARRIER* tmp = &barriers[count++];
                tmp->Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
                tmp->Transition.pResource = imageImpl->handle;
                tmp->Transition.StateBefore = oldState;
                tmp->Transition.StateAfter = newState;
                tmp->Transition.Subresource = index;
            }
        }
    }

    cmdBufferDx->handle->lpVtbl->ResourceBarrier(cmdBufferDx->handle, barrierCount, barriers);
}

void PAL_CALL cmdImageOwnershipTransferD3D12(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalImage* image,
    const PalImageSubresourceRange* subresourceRange,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    (void)dstCmdBuffer;

    PalBarrierInfo info = {0};
    info.oldState = srcUsageState;
    info.newState = PAL_USAGE_STATE_UNDEFINED;
    info.srcStages = srcPipelineStages;
    cmdImageBarrierD3D12(srcCmdBuffer, image, subresourceRange, &info);
}

void PAL_CALL cmdBufferBarrierD3D12(
    PalCommandBuffer* cmdBuffer,
    PalBuffer* buffer,
    const PalBarrierInfo* info)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    if (!bufferDx->canStateChange) {
        return;
    }

    D3D12_RESOURCE_STATES oldState = barrierToD3D12(info->oldState);
    D3D12_RESOURCE_STATES newState = barrierToD3D12(info->newState);

    if (oldState == newState) {
        if (oldState == D3D12_RESOURCE_STATE_UNORDERED_ACCESS) {
            D3D12_RESOURCE_BARRIER barrier = {0};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
            barrier.UAV.pResource = bufferDx->handle;
            cmdBufferDx->handle->lpVtbl->ResourceBarrier(cmdBufferDx->handle, 1, &barrier);
        }
        return;
    }

    D3D12_RESOURCE_BARRIER barrier = {0};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = bufferDx->handle;
    barrier.Transition.StateBefore = oldState;
    barrier.Transition.StateAfter = newState;
    cmdBufferDx->handle->lpVtbl->ResourceBarrier(cmdBufferDx->handle, 1, &barrier);
}

void PAL_CALL cmdBufferOwnershipTransferD3D12(
    PalCommandBuffer* srcCmdBuffer,
    PalCommandBuffer* dstCmdBuffer,
    PalBuffer* buffer,
    PalUsageState srcUsageState,
    PalPipelineStages srcPipelineStages)
{
    (void)dstCmdBuffer;
    PalBarrierInfo info = {0};
    info.oldState = srcUsageState;
    info.newState = PAL_USAGE_STATE_UNDEFINED;
    info.srcStages = srcPipelineStages;
    cmdBufferBarrierD3D12(srcCmdBuffer, buffer, &info);
}

void PAL_CALL cmdDispatchD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t groupCountX,
    uint32_t groupCountY,
    uint32_t groupCountZ)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    cmdBufferDx->handle->lpVtbl->Dispatch(cmdBufferDx->handle, groupCountX, groupCountY, groupCountZ);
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
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    DeviceD3D12* device = cmdBufferDx->device;

    cmdBufferDx->handle->lpVtbl->ExecuteIndirect(
        cmdBufferDx->handle,
        device->dispatchSignature,
        1,
        bufferDx->handle,
        0,
        nullptr,
        0);
}

void PAL_CALL cmdTraceRaysD3D12(
    PalCommandBuffer* cmdBuffer,
    PalShaderBindingTable* sbt,
    uint32_t raygenIndex,
    uint32_t width,
    uint32_t height,
    uint32_t depth)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    ShaderBindingTableD3D12* sbtDx = (ShaderBindingTableD3D12*)sbt;
    uint64_t stride = sbtDx->raygen.region.StrideInBytes;

    D3D12_GPU_VIRTUAL_ADDRESS_RANGE raygenAddress = {0};
    raygenAddress.SizeInBytes = stride;
    raygenAddress.StartAddress = sbtDx->raygen.region.StartAddress + (raygenIndex * stride);
    commitShaderBindingTable(cmdBufferDx, sbtDx);

    D3D12_DISPATCH_RAYS_DESC desc = {0};
    desc.Width = width;
    desc.Height = height;
    desc.Depth = depth;
    desc.RayGenerationShaderRecord = raygenAddress;
    desc.HitGroupTable = sbtDx->hit.region;
    desc.MissShaderTable = sbtDx->miss.region;
    desc.CallableShaderTable = sbtDx->callable.region;

    cmdBufferDx->handle->lpVtbl->DispatchRays(cmdBufferDx->handle, &desc);
}

void PAL_CALL cmdTraceRaysIndirectD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t raygenIndex,
    PalShaderBindingTable* sbt,
    PalBuffer* buffer)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    DeviceD3D12* device = cmdBufferDx->device;
    ShaderBindingTableD3D12* sbtDx = (ShaderBindingTableD3D12*)sbt;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    D3D12_DISPATCH_RAYS_DESC desc = {0};

    commitShaderBindingTable(cmdBufferDx, sbtDx);

    void* ptr = nullptr;
    HRESULT result = bufferDx->handle->lpVtbl->Map(bufferDx->handle, 0, nullptr, &ptr);
    if (FAILED(result)) {
        return;
    }

    PalDispatchIndirectData data = {0};
    memcpy(&data, ptr, sizeof(PalDispatchIndirectData));
    bufferDx->handle->lpVtbl->Unmap(bufferDx->handle, 0, nullptr);

    desc.Width = data.groupCountXOrWidth;
    desc.Height = data.groupCountXOrHeight;
    desc.Depth = data.groupCountXOrDepth;
    uint64_t stride = sbtDx->raygen.region.StrideInBytes;

    D3D12_GPU_VIRTUAL_ADDRESS_RANGE raygenAddress = {0};
    raygenAddress.SizeInBytes = stride;
    raygenAddress.StartAddress = sbtDx->raygen.region.StartAddress + (raygenIndex * stride);
    desc.RayGenerationShaderRecord = raygenAddress;
    desc.HitGroupTable = sbtDx->hit.region;
    desc.MissShaderTable = sbtDx->miss.region;
    desc.CallableShaderTable = sbtDx->callable.region;

    ptr = nullptr;
    result = cmdBufferDx->stagingBuffer->lpVtbl->Map(cmdBufferDx->stagingBuffer, 0, nullptr, &ptr);
    if (FAILED(result)) {
        return;
    }

    memcpy(ptr, &desc, sizeof(D3D12_DISPATCH_RAYS_DESC));
    cmdBufferDx->stagingBuffer->lpVtbl->Unmap(cmdBufferDx->stagingBuffer, 0, nullptr);

    D3D12_RESOURCE_BARRIER barrier = {0};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.pResource = cmdBufferDx->buffer;

    if (cmdBufferDx->bufferInIndirectState) {
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
        cmdBufferDx->handle->lpVtbl->ResourceBarrier(cmdBufferDx->handle, 1, &barrier);
    }

    cmdBufferDx->handle->lpVtbl->CopyBufferRegion(
        cmdBufferDx->handle,
        cmdBufferDx->buffer,
        0,
        cmdBufferDx->stagingBuffer,
        0,
        sizeof(D3D12_DISPATCH_RAYS_DESC));

    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT;
    cmdBufferDx->handle->lpVtbl->ResourceBarrier(cmdBufferDx->handle, 1, &barrier);
    cmdBufferDx->bufferInIndirectState = PAL_TRUE;

    cmdBufferDx->handle->lpVtbl->ExecuteIndirect(
        cmdBufferDx->handle,
        device->raySignature,
        1,
        cmdBufferDx->buffer,
        0,
        nullptr,
        0);
}

void PAL_CALL cmdBindDescriptorSetD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t setIndex,
    PalDescriptorSet* set)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    PipelineD3D12* pipeline = cmdBufferDx->pipeline;
    DescriptorSetD3D12* setDx = (DescriptorSetD3D12*)set;
    DescriptorPoolD3D12* pool = setDx->pool;
    uint32_t heapCount = 0;
    ID3D12DescriptorHeap* heaps[2] = {0};

    if (pool->hasResourceHeap) {
        heaps[heapCount++] = pool->resourceHeap.handle;
    }

    if (pool->hasSamplerHeap) {
        heaps[heapCount++] = pool->samplerHeap.handle;
    }

    if (heapCount > 0) {
        cmdBufferDx->handle->lpVtbl->SetDescriptorHeaps(cmdBufferDx->handle, heapCount, heaps);
    }

    uint32_t resourceCount = setDx->layout->bindingCount - setDx->layout->samplerCount;
    uint32_t baseIndex = pipeline->layout->setRootIndices[setIndex];

    if (resourceCount) {
        D3D12_GPU_DESCRIPTOR_HANDLE base;
        base.ptr = getDescriptorHandleD3D12(
            setDx->resourceOffset,
            pool->resourceHeap.incrementSize,
            pool->resourceHeap.gpuBase);

        if (pipeline->type == GRAPHICS_PIPELINE) {
            cmdBufferDx->handle->lpVtbl->SetGraphicsRootDescriptorTable(cmdBufferDx->handle, baseIndex, base);
        } else {
            cmdBufferDx->handle->lpVtbl->SetComputeRootDescriptorTable(cmdBufferDx->handle, baseIndex, base);
        }
        baseIndex++;
    }

    if (setDx->layout->samplerCount) {
        D3D12_GPU_DESCRIPTOR_HANDLE base;
        base.ptr = getDescriptorHandleD3D12(
            setDx->samplerOffset,
            pool->samplerHeap.incrementSize,
            pool->samplerHeap.gpuBase);

        if (pipeline->type == GRAPHICS_PIPELINE) {
            cmdBufferDx->handle->lpVtbl->SetGraphicsRootDescriptorTable(cmdBufferDx->handle, baseIndex, base);
        } else {
            cmdBufferDx->handle->lpVtbl->SetComputeRootDescriptorTable(cmdBufferDx->handle, baseIndex, base);
        }
    }
}

void PAL_CALL cmdPushConstantsD3D12(
    PalCommandBuffer* cmdBuffer,
    uint32_t offset,
    uint32_t size,
    const void* value)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    PipelineD3D12* pipeline = cmdBufferDx->pipeline;

    if (pipeline->layout->constantIndex != UINT32_MAX) {
        if (pipeline->type == GRAPHICS_PIPELINE) {
            cmdBufferDx->handle->lpVtbl->SetGraphicsRoot32BitConstants(
                cmdBufferDx->handle,
                pipeline->layout->constantIndex,
                size / 4,
                value,
                offset / 4);

        } else {
            cmdBufferDx->handle->lpVtbl->SetComputeRoot32BitConstants(
                cmdBufferDx->handle,
                pipeline->layout->constantIndex,
                size / 4,
                value,
                offset / 4);
        }
    }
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
