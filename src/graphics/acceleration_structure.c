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

#include "pal2/graphics/acceleration_structure.h"
#include "platform.h"

PalResult PAL_CALL palCreateAccelerationstructure(
    PalDevice* device,
    const PalAccelerationStructureCreateInfo* info,
    PalAccelerationStructure** as)
{
    if (!device || !info || !as) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!info->buffer || info->size == 0 || info->type >= PAL_ACCELERATION_STRUCTURE_TYPE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!device->backend->vtbl1->createAccelerationstructure) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalAccelerationStructure* backendAs = nullptr;
    result = device->backend->vtbl1->createAccelerationstructure(device, info, &backendAs);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendAs->backend = device->backend;
    *as = backendAs;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyAccelerationStructure(PalAccelerationStructure* as)
{
    if (!as) {
        return;
    }

    as->backend->vtbl1->destroyAccelerationstructure(as);
}

void PAL_CALL palGetAccelerationStructureBuildSize(
    PalDevice* device,
    const PalAccelerationStructureBuildInfo* info,
    PalAccelerationStructureBuildSize* size)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(info != nullptr, "info parameter is nullptr");
    ASSERT(size != nullptr, "size parameter is nullptr");

    device->backend->vtbl1->getAccelerationStructureBuildSize(device, info, size);
}

void PAL_CALL palComputeInstanceStagingSize(
    PalDevice* device,
    uint32_t instanceCount,
    size_t* size)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(size != nullptr, "size parameter is nullptr");

    if (instanceCount == 0) {
        *size = 0;
        return;
    }

    device->backend->vtbl1->computeInstanceStagingSize(device, instanceCount, size);
}

void PAL_CALL palWriteInstanceStaging(
    PalDevice* device,
    uint32_t instanceCount,
    const PalAccelerationStructureInstance* instances,
    void* ptr)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(instances != nullptr, "instances parameter is nullptr");
    ASSERT(ptr != nullptr, "ptr parameter is nullptr");

    if (instanceCount == 0) {
        return;
    }

    device->backend->vtbl1->writeInstanceStaging(device, instanceCount, instances, ptr);
}