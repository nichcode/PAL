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
#include "pal2/graphics/acceleration_structure.h"

PalResult PAL_CALL createAccelerationStructureDebug(
    PalDevice* device,
    const PalAccelerationStructureCreateInfo* info,
    PalAccelerationStructure** as)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_AS_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    AccelerationStructureDebug* asDebug = palAllocate(g_Debug.allocator, sizeof(AccelerationStructureDebug), 0);
    if (!asDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    BufferDebug* bufferDebug = (BufferDebug*)info->buffer;
    PalAccelerationStructureCreateInfo unwrappedInfo = *info;
    unwrappedInfo.buffer = bufferDebug->base;

    PalAccelerationStructure* baseAs = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createAccelerationstructure(
        deviceDebug->base,
        &unwrappedInfo,
        &baseAs);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, asDebug);
        return result;
    }

    asDebug->backend = &g_DebugBackend;
    asDebug->adapter = deviceDebug->adapter;
    asDebug->base = baseAs;
    asDebug->device = deviceDebug;
    asDebug->type = info->type;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *as = (PalAccelerationStructure*)asDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyAccelerationStructureDebug(PalAccelerationStructure* as)
{
    AccelerationStructureDebug* asDebug = (AccelerationStructureDebug*)as;
    DeviceDebug* deviceDebug = asDebug->device;

    deviceDebug->base->backend->vtbl1->destroyAccelerationstructure(asDebug->base);

    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, asDebug);
}

void PAL_CALL getAccelerationStructureBuildSizeDebug(
    PalDevice* device,
    const PalAccelerationStructureBuildInfo* info,
    PalAccelerationStructureBuildSize* size)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_AS_FEATURE_REQUIRED, (void*)device);
        return;
    }

    AccelerationStructureDebug* dstDebug = (AccelerationStructureDebug*)info->dst;
    AccelerationStructureDebug* srcDebug = (AccelerationStructureDebug*)info->src;

    PalAccelerationStructureBuildInfo unwrappedInfo = *info;
    unwrappedInfo.dst = dstDebug ? dstDebug->base : nullptr;
    unwrappedInfo.src = srcDebug ? srcDebug->base : nullptr;

    deviceDebug->base->backend->vtbl1->getAccelerationStructureBuildSize(deviceDebug->base, &unwrappedInfo, size);
}

void PAL_CALL computeInstanceStagingSizeDebug(
    PalDevice* device,
    uint32_t instanceCount,
    size_t* size)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_AS_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->computeInstanceStagingSize(deviceDebug->base, instanceCount, size);
}

void PAL_CALL writeInstanceStagingDebug(
    PalDevice* device,
    uint32_t instanceCount,
    const PalAccelerationStructureInstance* instances,
    void* ptr)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_AS_FEATURE_REQUIRED, (void*)device);
        return;
    }

    PalAccelerationStructureInstance* unwrappedInstances = palAllocate(
        g_Debug.allocator,
        sizeof(PalAccelerationStructureInstance) * instanceCount,
        0);

    if (!unwrappedInstances) {
        return;
    }

    for (uint32_t i = 0; i < instanceCount; i++) {
        unwrappedInstances[i] = instances[i];
        AccelerationStructureDebug* blasDebug = (AccelerationStructureDebug*)instances[i].blas;
        unwrappedInstances[i].blas = blasDebug ? blasDebug->base : nullptr;
    }

    deviceDebug->base->backend->vtbl1->writeInstanceStaging(deviceDebug->base, instanceCount, unwrappedInstances, ptr);

    palFree(g_Debug.allocator, unwrappedInstances);
}