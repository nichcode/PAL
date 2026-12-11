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
#include "pal2/graphics/buffer.h"

#if PAL_HAS_D3D12_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static uint32_t getSupportedMemoryTypes(PalBufferUsages usages)
{
    uint32_t masks = 0;
    uint32_t gpuBit = (1u << PAL_MEMORY_TYPE_GPU_ONLY);
    uint32_t uploadBit = (1u << PAL_MEMORY_TYPE_CPU_UPLOAD);
    uint32_t readBackBit = (1u << PAL_MEMORY_TYPE_CPU_READBACK);

    masks |= gpuBit;
    masks |= uploadBit;
    masks |= readBackBit;

    if (usages & PAL_BUFFER_USAGE_STORAGE) {
        masks &= ~uploadBit;
        masks &= ~readBackBit;
    }

    if (usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE) {
        masks &= ~uploadBit;
        masks &= ~readBackBit;
    }

    if (usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH) {
        masks &= ~uploadBit;
        masks &= ~readBackBit;
    }

    if (usages & PAL_BUFFER_USAGE_TRANSFER_DST) {
        masks &= ~uploadBit;
    }

    if (usages & PAL_BUFFER_USAGE_TRANSFER_SRC) {
        masks &= ~readBackBit;
    }

    return masks;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createBufferD3D12(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** buffer)
{
    HRESULT result = S_OK;
    BufferD3D12* bufferDx = nullptr;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;

    bufferDx = palAllocate(g_D3D12.allocator, sizeof(BufferD3D12), 0);
    if (!bufferDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(bufferDx, 0, sizeof(BufferD3D12));
    bufferDx->desc.Width = info->size;
    bufferDx->desc.Height = 1;
    bufferDx->desc.DepthOrArraySize = 1;
    bufferDx->desc.MipLevels = 1;
    bufferDx->desc.SampleDesc.Count = 1;
    bufferDx->desc.SampleDesc.Quality = 0;
    bufferDx->desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bufferDx->desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    if (info->usages & PAL_BUFFER_USAGE_STORAGE) {
        bufferDx->desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    }

    if (info->usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE) {
        bufferDx->desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    }

    if (info->usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH) {
        bufferDx->desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    }

    bufferDx->isMemoryManaged = PAL_FALSE;
    if (info->memoryUsage != PAL_BUFFER_MEMORY_USAGE_MANUAL) {
        D3D12_HEAP_PROPERTIES heapProps = {0};
        heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON;
        bufferDx->canStateChange = PAL_TRUE;

        uint32_t masks = getSupportedMemoryTypes(info->usages);
        if (info->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY) {
            if (!(masks & (1u << PAL_MEMORY_TYPE_GPU_ONLY))) {
                palFree(g_D3D12.allocator, bufferDx);
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
            }

            if (info->usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE) {
                state = D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE;
                bufferDx->canStateChange = PAL_FALSE;
            } else if (info->usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH) {
                state = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
            }

        } else if (info->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD) {
            heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;
            state = D3D12_RESOURCE_STATE_GENERIC_READ;
            bufferDx->canStateChange = PAL_FALSE;
            bufferDx->isMappable = PAL_TRUE;

            if (!(masks & (1u << PAL_MEMORY_TYPE_CPU_UPLOAD))) {
                palFree(g_D3D12.allocator, bufferDx);
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
            }

        } else if (info->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_READBACK) {
            heapProps.Type = D3D12_HEAP_TYPE_READBACK;
            state = D3D12_RESOURCE_STATE_COPY_DEST;
            bufferDx->canStateChange = PAL_FALSE;
            bufferDx->isMappable = PAL_TRUE;

            if (!(masks & (1u << PAL_MEMORY_TYPE_CPU_READBACK))) {
                palFree(g_D3D12.allocator, bufferDx);
                return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
            }
        }

        result = deviceDx->handle->lpVtbl->CreateCommittedResource(
            deviceDx->handle,
            &heapProps,
            0,
            &bufferDx->desc,
            state,
            nullptr,
            &g_IID_Resource,
            (void**)&bufferDx->handle);

        if (FAILED(result)) {
            palFree(g_D3D12.allocator, bufferDx);
            return makeResultD3D12(result);
        }

        pollMessagesD3D12(deviceDx);
        bufferDx->isMemoryManaged = PAL_TRUE;
    }

    bufferDx->device = deviceDx;
    bufferDx->usages = info->usages;
    bufferDx->size = info->size;

    *buffer = (PalBuffer*)bufferDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyBufferD3D12(PalBuffer* buffer)
{
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    if (bufferDx->handle) {
        bufferDx->handle->lpVtbl->Release(bufferDx->handle);
    }

    palFree(g_D3D12.allocator, bufferDx);
}

void PAL_CALL getBufferMemoryRequirementsD3D12(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements)
{
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    ID3D12Device5* device = bufferDx->device->handle;

    D3D12_RESOURCE_ALLOCATION_INFO allocationInfo = {0};
    D3D12_RESOURCE_ALLOCATION_INFO __ret = {0};
    allocationInfo = *device->lpVtbl->GetResourceAllocationInfo(device, &__ret, 0, 1, &bufferDx->desc);

    requirements->supportedMemoryTypes = getSupportedMemoryTypes(bufferDx->usages);
    requirements->memoryMask = PAL_D3D12_HEAP_MASK_ALLOW_ONLY_BUFFERS;
    requirements->alignment = allocationInfo.Alignment;
    requirements->size = allocationInfo.SizeInBytes;
}

PalResult PAL_CALL bindBufferMemoryD3D12(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset)
{
    HRESULT result = S_OK;
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    DeviceD3D12* device = bufferDx->device;
    MemoryD3D12* memoryImpl = (MemoryD3D12*)memory;

    if (bufferDx->isMemoryManaged) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (!(getSupportedMemoryTypes(bufferDx->usages) & (1u << memoryImpl->type))) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COMMON;
    bufferDx->canStateChange = PAL_TRUE;
    bufferDx->isMappable = PAL_FALSE;
    if (memoryImpl->type == PAL_MEMORY_TYPE_CPU_UPLOAD) {
        state = D3D12_RESOURCE_STATE_GENERIC_READ;
        bufferDx->canStateChange = PAL_FALSE;
        bufferDx->isMappable = PAL_TRUE;

    } else if (memoryImpl->type == PAL_MEMORY_TYPE_CPU_READBACK) {
        state = D3D12_RESOURCE_STATE_COPY_DEST;
        bufferDx->canStateChange = PAL_FALSE;
        bufferDx->isMappable = PAL_TRUE;
    }

    if (bufferDx->usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE) {
        state = D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE;
        bufferDx->canStateChange = PAL_FALSE;
    }

    if (bufferDx->usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH) {
        state = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    }

    result = device->handle->lpVtbl->CreatePlacedResource(
        device->handle,
        memoryImpl->handle,
        offset,
        &bufferDx->desc,
        state,
        nullptr,
        &g_IID_Resource,
        (void**)&bufferDx->handle);

    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    pollMessagesD3D12(device);
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL mapBufferD3D12(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr)
{
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    if (!bufferDx->handle || !bufferDx->isMappable) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_D3D12, 0);
    }

    void* memoryPtr = nullptr;
    D3D12_RANGE readRange = {0};
    if (bufferDx->usages & PAL_BUFFER_USAGE_TRANSFER_DST) {
        readRange.Begin = (SIZE_T)offset;
        readRange.End = (SIZE_T)(offset + size);
    }

    HRESULT result = bufferDx->handle->lpVtbl->Map(bufferDx->handle, 0, &readRange, &memoryPtr);
    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    *ptr = (uint8_t*)memoryPtr + offset;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL unmapBufferD3D12(PalBuffer* buffer)
{
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    if (!bufferDx->handle || !bufferDx->isMappable) {
        return;
    }

    bufferDx->handle->lpVtbl->Unmap(bufferDx->handle, 0, nullptr);
}

PalDeviceAddress PAL_CALL getBufferDeviceAddressD3D12(PalBuffer* buffer)
{
    BufferD3D12* bufferDx = (BufferD3D12*)buffer;
    if (bufferDx->usages & PAL_BUFFER_USAGE_DEVICE_ADDRESS) {
        return bufferDx->handle->lpVtbl->GetGPUVirtualAddress(bufferDx->handle);
    }
    return 0;
}

#endif // PAL_HAS_D3D12_BACKEND
