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
#include "pal2/graphics/sbt.h"

#if PAL_HAS_D3D12_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static void writeSbtRecordDataD3D12(
    ShaderBindingTableD3D12* sbtDx,
    const PipelineD3D12* pipelineDx,
    const PalShaderBindingTableRecordInfo* record)
{
    const ShaderBindingTableInfo* sbtInfo = &pipelineDx->sbtInfo;
    uint32_t totalGroups = sbtInfo->raygenCount + sbtInfo->missCount + sbtInfo->hitCount + sbtInfo->callableCount;
    uint32_t index = record->groupIndex;
    if (index >= totalGroups) {
        return;
    }

    uint64_t offset = 0;
    uint64_t stride = 0;
    uint32_t startIndex = 0;
    uint32_t maxDataSize = 0;

    if (index < sbtInfo->raygenCount) {
        offset = sbtDx->raygen.offset;
        stride = sbtDx->raygen.region.StrideInBytes;
        startIndex = sbtDx->raygen.startIndex;
        maxDataSize = sbtInfo->raygenDataSize;

    } else if (index < sbtInfo->raygenCount + sbtInfo->missCount) {
        offset = sbtDx->miss.offset;
        stride = sbtDx->miss.region.StrideInBytes;
        startIndex = sbtDx->miss.startIndex;
        maxDataSize = sbtInfo->missDataSize;

    } else if (index < sbtInfo->raygenCount + sbtInfo->missCount + sbtInfo->hitCount) {
        offset = sbtDx->hit.offset;
        stride = sbtDx->hit.region.StrideInBytes;
        startIndex = sbtDx->hit.startIndex;
        maxDataSize = sbtInfo->hitDataSize;

    } else {
        offset = sbtDx->callable.offset;
        stride = sbtDx->callable.region.StrideInBytes;
        startIndex = sbtDx->callable.startIndex;
        maxDataSize = sbtInfo->callableDataSize;
    }

    if (record->localDataSize > maxDataSize) {
        return;
    }

    uint32_t localIndex = index - startIndex;
    uint8_t* dst = (uint8_t*)sbtDx->stagingPtr + offset + (localIndex * stride);
    if (record->localDataSize > 0 && record->localData) {
        memcpy(dst + sbtDx->handleSize, record->localData, record->localDataSize);
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createShaderBindingTableD3D12(
    PalDevice* device,
    const PalShaderBindingTableCreateInfo* info,
    PalShaderBindingTable** outSbt)
{
    HRESULT result = S_OK;
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    ShaderBindingTableD3D12* sbt = nullptr;
    PipelineD3D12* pipeline = (PipelineD3D12*)info->rayTracingPipeline;
    ShaderBindingTableInfo* sbtInfo = &pipeline->sbtInfo;

    if (!(deviceDx->features & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    uint32_t totalGroups = sbtInfo->raygenCount + sbtInfo->hitCount + sbtInfo->missCount + sbtInfo->callableCount;
    if (totalGroups == 0 || info->recordCount != totalGroups) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    for (uint32_t i = 0; i < info->recordCount; i++) {
        const PalShaderBindingTableRecordInfo* record = &info->records[i];
        uint32_t index = record->groupIndex;

        if (index >= totalGroups) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
        }

        if (index < sbtInfo->raygenCount) {
            if (record->localDataSize > sbtInfo->raygenDataSize) {
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
            }
        } else if (index < sbtInfo->raygenCount + sbtInfo->missCount) {
            if (record->localDataSize > sbtInfo->missDataSize) {
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
            }
        } else if (index < sbtInfo->raygenCount + sbtInfo->missCount + sbtInfo->hitCount) {
            if (record->localDataSize > sbtInfo->hitDataSize) {
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
            }
        } else {
            if (record->localDataSize > sbtInfo->callableDataSize) {
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
            }
        }
    }

    void** raygenHandles = nullptr;
    void** missHandles = nullptr;
    void** hitHandles = nullptr;
    void** callableHandles = nullptr;
    ID3D12StateObjectProperties* props = nullptr;

    sbt = palAllocate(g_D3D12.allocator, sizeof(ShaderBindingTableD3D12), 0);
    if (!sbt) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(sbt, 0, sizeof(ShaderBindingTableD3D12));

    if (sbtInfo->raygenCount) {
        raygenHandles = palAllocate(g_D3D12.allocator, sizeof(void*) * sbtInfo->raygenCount, 0);
        if (!raygenHandles) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
    }

    if (sbtInfo->missCount) {
        missHandles = palAllocate(g_D3D12.allocator, sizeof(void*) * sbtInfo->missCount, 0);
        if (!missHandles) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
    }

    if (sbtInfo->hitCount) {
        hitHandles = palAllocate(g_D3D12.allocator, sizeof(void*) * sbtInfo->hitCount, 0);
        if (!hitHandles) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
    }

    if (sbtInfo->callableCount) {
        callableHandles = palAllocate(g_D3D12.allocator, sizeof(void*) * sbtInfo->callableCount, 0);
        if (!callableHandles) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
    }

    ID3D12StateObject* handle = pipeline->handle;
    result = handle->lpVtbl->QueryInterface(handle, &g_IID_StateObjectProps, (void**)&props);
    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }
    pollMessagesD3D12(deviceDx);

    uint32_t groupHandleSize = D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES;
    uint32_t groupHandleAlignment = D3D12_RAYTRACING_SHADER_RECORD_BYTE_ALIGNMENT;
    uint32_t groupBaseAlignment = D3D12_RAYTRACING_SHADER_TABLE_BYTE_ALIGNMENT;

    uint32_t raygenStride = (uint32_t)alignUp(groupHandleSize + sbtInfo->raygenDataSize, groupHandleAlignment);
    uint32_t missStride = (uint32_t)alignUp(groupHandleSize + sbtInfo->missDataSize, groupHandleAlignment);
    uint32_t hitStride = (uint32_t)alignUp(groupHandleSize + sbtInfo->hitDataSize, groupHandleAlignment);
    uint32_t callableStride = (uint32_t)alignUp(groupHandleSize + sbtInfo->callableDataSize, groupHandleAlignment);

    uint32_t raygenRegionSize = raygenStride * sbtInfo->raygenCount;
    uint32_t missRegionSize = missStride * sbtInfo->missCount;
    uint32_t hitRegionSize = hitStride * sbtInfo->hitCount;
    uint32_t callableRegionSize = callableStride * sbtInfo->callableCount;

    uint32_t offset = 0;
    uint32_t raygenOffset = (uint32_t)alignUp(offset, groupBaseAlignment);
    offset = raygenOffset + raygenRegionSize;

    uint32_t missOffset = (uint32_t)alignUp(offset, groupBaseAlignment);
    offset = missOffset + missRegionSize;

    uint32_t hitOffset = (uint32_t)alignUp(offset, groupBaseAlignment);
    offset = hitOffset + hitRegionSize;

    uint32_t callableOffset = (uint32_t)alignUp(offset, groupBaseAlignment);
    offset = callableOffset + callableRegionSize;

    uint32_t bufferSize = (uint32_t)alignUp(offset, groupBaseAlignment);

    D3D12_HEAP_PROPERTIES heapProps = {0};
    heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

    D3D12_RESOURCE_DESC bufferDesc = {0};
    bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bufferDesc.Width = bufferSize;
    bufferDesc.Height = 1;
    bufferDesc.DepthOrArraySize = 1;
    bufferDesc.MipLevels = 1;
    bufferDesc.SampleDesc.Count = 1;
    bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    result = deviceDx->handle->lpVtbl->CreateCommittedResource(
        deviceDx->handle,
        &heapProps,
        0,
        &bufferDesc,
        D3D12_RESOURCE_STATE_COPY_DEST,
        nullptr,
        &g_IID_Resource,
        (void**)&sbt->buffer);

    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }
    pollMessagesD3D12(deviceDx);

    heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;
    result = deviceDx->handle->lpVtbl->CreateCommittedResource(
        deviceDx->handle,
        &heapProps,
        0,
        &bufferDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        &g_IID_Resource,
        (void**)&sbt->stagingBuffer);

    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }
    pollMessagesD3D12(deviceDx);

    uint32_t raygenIndex = 0;
    uint32_t missIndex = 0;
    uint32_t hitIndex = 0;
    uint32_t callableIndex = 0;

    for (uint32_t i = 0; i < pipeline->shaderExportCount; i++) {
        ShaderExport* tmp = &pipeline->shaderExports[i];
        PalShaderStage stage = tmp->stage;

        PalBool isHitGroup = PAL_FALSE;
        if (stage == PAL_SHADER_STAGE_ANY_HIT || stage == PAL_SHADER_STAGE_CLOSEST_HIT ||
            stage == PAL_SHADER_STAGE_INTERSECTION) {
            if (tmp->isHitGroup) {
                isHitGroup = PAL_TRUE;
            } else {
                continue;
            }
        }

        void* shaderId = props->lpVtbl->GetShaderIdentifier(props, tmp->entryName);
        if (stage == PAL_SHADER_STAGE_RAYGEN && raygenHandles) {
            raygenHandles[raygenIndex++] = shaderId;

        } else if (stage == PAL_SHADER_STAGE_MISS && missHandles) {
            missHandles[missIndex++] = shaderId;

        } else if (isHitGroup && hitHandles) {
            hitHandles[hitIndex++] = shaderId;

        } else if (stage == PAL_SHADER_STAGE_CALLABLE && callableHandles) {
            callableHandles[callableIndex++] = shaderId;
        }
    }

    void* ptr = nullptr;
    result = sbt->stagingBuffer->lpVtbl->Map(sbt->stagingBuffer, 0, nullptr, &ptr);
    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }
    pollMessagesD3D12(deviceDx);

    memset(ptr, 0, bufferSize);
    sbt->stagingPtr = ptr;
    sbt->handleSize = groupHandleSize;
    sbt->baseAddress = sbt->buffer->lpVtbl->GetGPUVirtualAddress(sbt->buffer);

    sbt->raygen.offset = raygenOffset;
    sbt->raygen.startIndex = 0;
    sbt->raygen.region.StartAddress = raygenRegionSize ? (sbt->baseAddress + raygenOffset) : 0;
    sbt->raygen.region.SizeInBytes = raygenRegionSize;
    sbt->raygen.region.StrideInBytes = raygenStride;

    sbt->miss.offset = missOffset;
    sbt->miss.startIndex = sbtInfo->raygenCount;
    sbt->miss.region.StartAddress = missRegionSize ? (sbt->baseAddress + missOffset) : 0;
    sbt->miss.region.SizeInBytes = missRegionSize;
    sbt->miss.region.StrideInBytes = missStride;

    sbt->hit.offset = hitOffset;
    sbt->hit.startIndex = sbtInfo->raygenCount + sbtInfo->missCount;
    sbt->hit.region.StartAddress = hitRegionSize ? (sbt->baseAddress + hitOffset) : 0;
    sbt->hit.region.SizeInBytes = hitRegionSize;
    sbt->hit.region.StrideInBytes = hitStride;

    sbt->callable.offset = callableOffset;
    sbt->callable.startIndex = sbtInfo->raygenCount + sbtInfo->missCount + sbtInfo->hitCount;
    sbt->callable.region.StartAddress = callableRegionSize ? (sbt->baseAddress + callableOffset) : 0;
    sbt->callable.region.SizeInBytes = callableRegionSize;
    sbt->callable.region.StrideInBytes = callableStride;

    for (uint32_t i = 0; i < sbtInfo->raygenCount; i++) {
        uint8_t* dstPtr = (uint8_t*)ptr + raygenOffset + (i * raygenStride);
        memcpy(dstPtr, raygenHandles[i], groupHandleSize);
    }

    for (uint32_t i = 0; i < sbtInfo->missCount; i++) {
        uint8_t* dstPtr = (uint8_t*)ptr + missOffset + (i * missStride);
        memcpy(dstPtr, missHandles[i], groupHandleSize);
    }

    for (uint32_t i = 0; i < sbtInfo->hitCount; i++) {
        uint8_t* dstPtr = (uint8_t*)ptr + hitOffset + (i * hitStride);
        memcpy(dstPtr, hitHandles[i], groupHandleSize);
    }

    for (uint32_t i = 0; i < sbtInfo->callableCount; i++) {
        uint8_t* dstPtr = (uint8_t*)ptr + callableOffset + (i * callableStride);
        memcpy(dstPtr, callableHandles[i], groupHandleSize);
    }

    for (uint32_t i = 0; i < info->recordCount; i++) {
        writeSbtRecordDataD3D12(sbt, pipeline, &info->records[i]);
    }

    if (raygenHandles) {
        palFree(g_D3D12.allocator, raygenHandles);
    }

    if (missHandles) {
        palFree(g_D3D12.allocator, missHandles);
    }

    if (hitHandles) {
        palFree(g_D3D12.allocator, hitHandles);
    }

    if (callableHandles) {
        palFree(g_D3D12.allocator, callableHandles);
    }

    props->lpVtbl->Release(props);
    sbt->stagingBufferSize = bufferSize;
    sbt->pipeline = pipeline;
    sbt->isDirty = PAL_TRUE;

    *outSbt = (PalShaderBindingTable*)sbt;
    return PAL_RESULT_SUCCESS;

cleanup:
    pollMessagesD3D12(deviceDx);

    if (props) {
        props->lpVtbl->Release(props);
    }

    if (raygenHandles) {
        palFree(g_D3D12.allocator, raygenHandles);
    }

    if (missHandles) {
        palFree(g_D3D12.allocator, missHandles);
    }

    if (hitHandles) {
        palFree(g_D3D12.allocator, hitHandles);
    }

    if (callableHandles) {
        palFree(g_D3D12.allocator, callableHandles);
    }

    if (sbt->stagingBuffer) {
        sbt->stagingBuffer->lpVtbl->Release(sbt->stagingBuffer);
    }

    if (sbt->buffer) {
        sbt->buffer->lpVtbl->Release(sbt->buffer);
    }
    palFree(g_D3D12.allocator, sbt);
    return palResult;
}

void PAL_CALL destroyShaderBindingTableD3D12(PalShaderBindingTable* sbt)
{
    ShaderBindingTableD3D12* sbtDx = (ShaderBindingTableD3D12*)sbt;
    sbtDx->buffer->lpVtbl->Release(sbtDx->buffer);
    sbtDx->stagingBuffer->lpVtbl->Unmap(sbtDx->stagingBuffer, 0, nullptr);
    sbtDx->stagingBuffer->lpVtbl->Release(sbtDx->stagingBuffer);
    palFree(g_D3D12.allocator, sbtDx);
}

void PAL_CALL updateShaderBindingTableD3D12(
    PalShaderBindingTable* sbt,
    uint32_t count,
    const PalShaderBindingTableRecordInfo* infos)
{
    ShaderBindingTableD3D12* sbtDx = (ShaderBindingTableD3D12*)sbt;
    PipelineD3D12* pipeline = sbtDx->pipeline;
    for (uint32_t i = 0; i < count; i++) {
        writeSbtRecordDataD3D12(sbtDx, pipeline, &infos[i]);
    }

    sbtDx->isDirty = PAL_TRUE;
}

#endif // PAL_HAS_D3D12_BACKEND
