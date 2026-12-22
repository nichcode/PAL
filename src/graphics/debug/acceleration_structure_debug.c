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
#include "pal2/core/log.h"
#include "pal2/graphics/acceleration_structure.h"
#include <string.h>

PalResult PAL_CALL createAccelerationStructureDebug(
    PalDevice* device,
    const PalAccelerationStructureCreateInfo* info,
    PalAccelerationStructure** as)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_ACCELERATIONSTRUCTURE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;
    BufferDebug* bufferDebug = (BufferDebug*)info->buffer;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_ACCELERATIONSTRUCTURE_RAY_TRACING_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    AccelerationStructureDebug* asDebug = palAllocate(g_Debug.allocator, sizeof(AccelerationStructureDebug), 0);
    if (!asDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(asDebug, 0, sizeof(AccelerationStructureDebug));

    PalAccelerationStructureCreateInfo innerCreateInfo = {0};
    innerCreateInfo.buffer = bufferDebug->base.inner;
    innerCreateInfo.offset = info->offset;
    innerCreateInfo.size = info->size;
    innerCreateInfo.type = info->type;

    PalAccelerationStructure* tmpAs = nullptr;
    PalResult result = inner->backend->vtbl1->createAccelerationStructure(inner, &innerCreateInfo, &tmpAs);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, asDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpAs->backend = inner->backend;
    asDebug->base.backend = deviceDebug->base.backend;
    asDebug->base.device = deviceDebug;
    asDebug->base.inner = tmpAs;
    asDebug->base.type = PAL_NATIVE_HANDLE_TYPE_ACCELERATION_STRUCTURE;

    incrementCounter(&deviceDebug->childObjectCount);
    *as = (PalAccelerationStructure*)asDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyAccelerationStructureDebug(PalAccelerationStructure* as)
{
    AccelerationStructureDebug* asDebug = (AccelerationStructureDebug*)as;
    PalAccelerationStructure* inner = asDebug->base.inner;
    DeviceDebug* deviceDebug = asDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_ACCELERATION_STRUCTURE_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyAccelerationStructure(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, asDebug);

    LEAVE_DEBUG_OBJECT(deviceDebug);
}

void PAL_CALL getAccelerationStructureBuildSizeDebug(
    PalDevice* device,
    const PalAccelerationStructureBuildInfo* info,
    PalAccelerationStructureBuildSize* size)
{
    if (!device || !info || !size) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_ACCELERATION_STRUCTURE_BUILD_SIZE_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [info=%p]\n  [size=%p]",
            (const void*)device,
            (const void*)info,
            (const void*)size);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_ACCELERATION_STRUCTURE_BUILD_SIZE_RAY_TRACING_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    PalDevice* inner = deviceDebug->base.inner;
    inner->backend->vtbl1->getAccelerationStructureBuildSize(inner, info, size);
}

void PAL_CALL computeInstanceStagingSizeDebug(
    PalDevice* device,
    uint32_t instanceCount,
    size_t* size)
{
    if (!device || !size) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_COMPUTE_INSTANCE_STAGING_SIZE_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [size=%p]",
            (const void*)device,
            (const void*)size);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_COMPUTE_INSTANCE_STAGING_SIZE_RAY_TRACING_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    PalDevice* inner = deviceDebug->base.inner;
    inner->backend->vtbl1->computeInstanceStagingSize(inner, instanceCount, size);
}

void PAL_CALL writeInstanceStagingDebug(
    PalDevice* device,
    uint32_t instanceCount,
    const PalAccelerationStructureInstance* instances,
    void* ptr)
{
    if (!device || !ptr || (instanceCount > 0 && !instances)) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_WRITE_INSTANCE_STAGING_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [instanceCount=%u]\n  [instances=%p]\n  [ptr=%p]",
            (const void*)device,
            instanceCount,
            (const void*)instances,
            ptr);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_WRITE_INSTANCE_STAGING_RAY_TRACING_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    PalDevice* inner = deviceDebug->base.inner;
    if (instanceCount == 0) {
        inner->backend->vtbl1->writeInstanceStaging(inner, 0, nullptr, ptr);
        return;
    }

    PalAccelerationStructureInstance* innerInstances = palAllocate(
        g_Debug.allocator,
        sizeof(PalAccelerationStructureInstance) * instanceCount,
        0);

    if (!innerInstances) {
#ifndef NDEBUG
        palLog(nullptr, "Failed to allocate temporary PalAccelerationStructureInstance array for debug layer");
#endif // NDEBUG
        return;
    }

    for (uint32_t i = 0; i < instanceCount; i++) {
        innerInstances[i] = instances[i];
        if (instances[i].blas) {
            AccelerationStructureDebug* blasDebug = (AccelerationStructureDebug*)instances[i].blas;
            innerInstances[i].blas = (PalAccelerationStructure*)blasDebug->base.inner;
        }
    }

    inner->backend->vtbl1->writeInstanceStaging(inner, instanceCount, innerInstances, ptr);
    palFree(g_Debug.allocator, innerInstances);
}
