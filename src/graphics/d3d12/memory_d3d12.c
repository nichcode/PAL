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
#include "pal2/graphics/memory.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL allocateMemoryD3D12(
    PalDevice* device,
    PalMemoryType type,
    uint64_t memoryMask,
    uint64_t size,
    PalMemory** outMemory)
{
    HRESULT result = S_OK;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    MemoryD3D12* memoryDx = nullptr;

    memoryDx = palAllocate(g_D3D12.allocator, sizeof(MemoryD3D12), 0);
    if (!memoryDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(memoryDx, 0, sizeof(MemoryD3D12));
    D3D12_HEAP_DESC desc = {0};
    desc.SizeInBytes = size;
    desc.Properties.Type = D3D12_HEAP_TYPE_DEFAULT;

    if (type == PAL_MEMORY_TYPE_CPU_READBACK) {
        desc.Properties.Type = D3D12_HEAP_TYPE_READBACK;
    } else if (type == PAL_MEMORY_TYPE_CPU_UPLOAD) {
        desc.Properties.Type = D3D12_HEAP_TYPE_UPLOAD;
    }

    uint64_t categoryMask = memoryMask & PAL_D3D12_HEAP_MASK_CATEGORY_BITS;
    if (categoryMask == PAL_D3D12_HEAP_MASK_ALLOW_ONLY_BUFFERS) {
        desc.Flags |= D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS;
    } else if (categoryMask == PAL_D3D12_HEAP_MASK_ALLOW_ONLY_NON_RT_DS_TEXTURES) {
        desc.Flags |= D3D12_HEAP_FLAG_ALLOW_ONLY_NON_RT_DS_TEXTURES;
    } else if (categoryMask == PAL_D3D12_HEAP_MASK_ALLOW_ONLY_RT_DS_TEXTURES) {
        desc.Flags |= D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES;
    }

    if (memoryMask & PAL_D3D12_HEAP_MASK_MSAA_ALIGNMENT) {
        desc.Alignment = D3D12_DEFAULT_MSAA_RESOURCE_PLACEMENT_ALIGNMENT;
    }

    result = deviceDx->handle->lpVtbl->CreateHeap(deviceDx->handle, &desc, &g_IID_Heap, (void**)&memoryDx->handle);
    if (FAILED(result)) {
        palFree(g_D3D12.allocator, memoryDx);
        return makeResultD3D12(result);
    }
    pollMessagesD3D12(deviceDx);

    memoryDx->type = type;
    *outMemory = (PalMemory*)memoryDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL freeMemoryD3D12(PalMemory* memory)
{
    MemoryD3D12* memoryDx = (MemoryD3D12*)memory;
    memoryDx->handle->lpVtbl->Release(memoryDx->handle);
    palFree(g_D3D12.allocator, memoryDx);
}

#endif // PAL_HAS_D3D12_BACKEND