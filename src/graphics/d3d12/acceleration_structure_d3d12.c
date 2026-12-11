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
#include "pal2/graphics/acceleration_structure.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL createAccelerationStructureD3D12(
    PalDevice* device,
    const PalAccelerationStructureCreateInfo* info,
    PalAccelerationStructure** as)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    BufferD3D12* bufferDx = (BufferD3D12*)info->buffer;

    if (!(deviceDx->features & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (!(bufferDx->usages & PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE) || (info->offset % 256) != 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    AccelerationStructureD3D12* asDx = palAllocate(g_D3D12.allocator, sizeof(AccelerationStructureD3D12), 0);
    if (!asDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(asDx, 0, sizeof(AccelerationStructureD3D12));
    asDx->type = info->type;
    asDx->handle = bufferDx->handle;
    asDx->address = asDx->handle->lpVtbl->GetGPUVirtualAddress(asDx->handle);
    asDx->address += info->offset;

    *as = (PalAccelerationStructure*)asDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyAccelerationStructureD3D12(PalAccelerationStructure* as)
{
    AccelerationStructureD3D12* asDx = (AccelerationStructureD3D12*)as;
    palFree(g_D3D12.allocator, asDx);
}

void PAL_CALL getAccelerationStructureBuildSizeD3D12(
    PalDevice* device,
    const PalAccelerationStructureBuildInfo* info,
    PalAccelerationStructureBuildSize* size)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC buildInfo = {0};
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO sizeInfo = {0};

    if (info->type == PAL_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL) {
        D3D12_RAYTRACING_GEOMETRY_DESC* geometries = nullptr;
        geometries = palAllocate(g_D3D12.allocator, sizeof(D3D12_RAYTRACING_GEOMETRY_DESC) * info->count, 0);

        if (!geometries) {
            return;
        }

        memset(geometries, 0, sizeof(D3D12_RAYTRACING_GEOMETRY_DESC) * info->count);
        fillBuildInfoD3D12(info, geometries, &buildInfo);

        deviceDx->handle->lpVtbl->GetRaytracingAccelerationStructurePrebuildInfo(
            deviceDx->handle,
            &buildInfo.Inputs,
            &sizeInfo);

        palFree(g_D3D12.allocator, geometries);

    } else {
        fillBuildInfoD3D12(info, nullptr, &buildInfo);

        deviceDx->handle->lpVtbl->GetRaytracingAccelerationStructurePrebuildInfo(
            deviceDx->handle,
            &buildInfo.Inputs,
            &sizeInfo);
    }

    size->accelerationStructureSize = sizeInfo.ResultDataMaxSizeInBytes;
    size->scratchBufferSize = sizeInfo.ScratchDataSizeInBytes;
    size->updateScratchBufferSize = sizeInfo.UpdateScratchDataSizeInBytes;
}

void PAL_CALL computeInstanceStagingSizeD3D12(
    PalDevice* device,
    uint32_t instanceCount,
    size_t* size)
{
    (void)device;

    *size = sizeof(D3D12_RAYTRACING_INSTANCE_DESC) * instanceCount;
}

void PAL_CALL writeInstanceStagingD3D12(
    PalDevice* device,
    uint32_t instanceCount,
    const PalAccelerationStructureInstance* instances,
    void* ptr)
{
    (void)device;

    D3D12_RAYTRACING_INSTANCE_DESC* data = ptr;
    for (uint32_t i = 0; i < instanceCount; i++) {
        const PalAccelerationStructureInstance* src = &instances[i];
        D3D12_RAYTRACING_INSTANCE_DESC* dst = &data[i];
        AccelerationStructureD3D12* as = (AccelerationStructureD3D12*)src->blas;

        dst->InstanceMask = (UINT)(src->mask & 0xFFu);
        dst->InstanceID = (UINT)(src->instanceId & 0x00FFFFFFu);
        dst->AccelerationStructure = as->address;
        dst->InstanceContributionToHitGroupIndex = (UINT)(src->hitGroupOffset & 0x00FFFFFFu);
        dst->Flags = instanceFlagsToD3D12(src->flags);
        memcpy(dst->Transform, src->transform, sizeof(float) * 12);
    }
}

#endif // PAL_HAS_D3D12_BACKEND
