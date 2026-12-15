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
#include "pal2/graphics/buffer.h"

#include "debug_helper.h"
#include "pal2/graphics/buffer.h"

#define PAL_BUFFER_RT_USAGES                                                                                           \
    (PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE | PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH |                       \
     PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_READ_ONLY_INPUT)

PalResult PAL_CALL createBufferDebug(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** buffer)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalAdapterFeatures features = deviceDebug->enabledFeatures;

    if ((info->usages & PAL_BUFFER_USAGE_DEVICE_ADDRESS) && !(features & PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_BUFFER_BDA_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if ((info->usages & PAL_BUFFER_RT_USAGES) && !(features & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_CREATE_BUFFER_RT_FEATURE_REQUIRED,
            (void*)device,
            (uint32_t)(info->usages & PAL_BUFFER_RT_USAGES));
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if ((info->usages & PAL_BUFFER_USAGE_INDIRECT) &&
        !(features & (PAL_ADAPTER_FEATURE_INDIRECT_DRAW | PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH))) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_BUFFER_INDIRECT_FEATURE_REQUIRED, (void*)device);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    BufferDebug* bufferDebug = palAllocate(g_Debug.allocator, sizeof(BufferDebug), 0);
    if (!bufferDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    const GraphicsBackend* realBackend = deviceDebug->base->backend;
    PalBuffer* baseBuffer = nullptr;
    PalResult result = realBackend->vtbl1->createBuffer(deviceDebug->base, info, &baseBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, bufferDebug);
        return result;
    }

    bufferDebug->backend = &g_DebugBackend;
    bufferDebug->adapter = deviceDebug->adapter;
    bufferDebug->base = baseBuffer;
    bufferDebug->device = deviceDebug;
    bufferDebug->boundMemory = nullptr;
    bufferDebug->usages = info->usages;
    bufferDebug->memoryUsage = info->memoryUsage;
    bufferDebug->size = info->size;
    bufferDebug->isMapped = PAL_FALSE;
    realBackend->vtbl1->getBufferMemoryRequirements(baseBuffer, &bufferDebug->memReqs);

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *buffer = (PalBuffer*)bufferDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyBufferDebug(PalBuffer* buffer)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    DeviceDebug* deviceDebug = bufferDebug->device;

    deviceDebug->base->backend->vtbl1->destroyBuffer(bufferDebug->base);
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, bufferDebug);
}

void PAL_CALL getBufferMemoryRequirementsDebug(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    *requirements = bufferDebug->memReqs;
}

PalResult PAL_CALL bindBufferMemoryDebug(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    MemoryDebug* memoryDebug = (MemoryDebug*)memory;

    if (bufferDebug->memoryUsage != PAL_BUFFER_MEMORY_USAGE_MANUAL || bufferDebug->boundMemory != nullptr) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_BIND_MEMORY_ALREADY_BOUND, (void*)buffer);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    const PalMemoryRequirements* reqs = &bufferDebug->memReqs;
    if (memoryDebug->memoryMask != reqs->memoryMask || (reqs->supportedMemoryTypes & (1U << memoryDebug->type)) == 0) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_BIND_MEMORY_INCOMPATIBLE_MASK,
            (void*)memory,
            (unsigned long long)memoryDebug->memoryMask,
            (uint32_t)memoryDebug->type,
            (void*)buffer,
            (unsigned long long)reqs->memoryMask,
            reqs->supportedMemoryTypes);

        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if ((reqs->alignment > 0 && (offset % reqs->alignment) != 0) || offset > memoryDebug->size ||
        (memoryDebug->size - offset) < reqs->size) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_BIND_BUFFER_MEMORY_REQUIREMENTS_MISMATCH,
            (unsigned long long)offset,
            (unsigned long long)memoryDebug->size,
            (void*)buffer,
            (unsigned long long)reqs->alignment,
            (unsigned long long)reqs->size);

        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = bufferDebug->base->backend->vtbl1->bindBufferMemory(
        bufferDebug->base,
        memoryDebug->base,
        offset);

    if (result == PAL_RESULT_SUCCESS) {
        bufferDebug->boundMemory = memoryDebug;
    }

    return result;
}

PalResult PAL_CALL mapBufferDebug(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    if (bufferDebug->memoryUsage == PAL_BUFFER_MEMORY_USAGE_MANUAL && !bufferDebug->boundMemory) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_MAP_BUFFER_NO_MEMORY_BOUND, (void*)buffer);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalBool isHostVisible = PAL_FALSE;
    if (bufferDebug->memoryUsage == PAL_BUFFER_MEMORY_USAGE_MANUAL) {
        isHostVisible =
            (bufferDebug->boundMemory->type == PAL_MEMORY_TYPE_CPU_UPLOAD ||
             bufferDebug->boundMemory->type == PAL_MEMORY_TYPE_CPU_READBACK);
    } else {
        isHostVisible =
            (bufferDebug->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD ||
             bufferDebug->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_READBACK);
    }

    if (!isHostVisible) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_MAP_MEMORY_NOT_HOST_VISIBLE, (void*)buffer);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (offset > bufferDebug->size || size > (bufferDebug->size - offset)) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_MAP_BUFFER_OUT_OF_BOUNDS,
            (unsigned long long)offset,
            (unsigned long long)size,
            (unsigned long long)bufferDebug->size,
            (void*)buffer);

        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = bufferDebug->base->backend->vtbl1->mapBuffer(bufferDebug->base, offset, size, ptr);
    if (result == PAL_RESULT_SUCCESS) {
        bufferDebug->isMapped = PAL_TRUE;
    }

    return result;
}

void PAL_CALL unmapBufferDebug(PalBuffer* buffer)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    if (!bufferDebug->isMapped) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_UNMAP_BUFFER_NOT_MAPPED, (void*)buffer);
        return;
    }

    bufferDebug->base->backend->vtbl1->unmapBuffer(bufferDebug->base);
    bufferDebug->isMapped = PAL_FALSE;
}

PalDeviceAddress PAL_CALL getBufferDeviceAddressDebug(PalBuffer* buffer)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    if (!(bufferDebug->usages & PAL_BUFFER_USAGE_DEVICE_ADDRESS)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_GET_BUFFER_BDA_MISSING_USAGE, (void*)buffer);
        return 0;
    }

    return bufferDebug->base->backend->vtbl1->getBufferDeviceAddress(bufferDebug->base);
}