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
#include <string.h>

#define PAL_BUFFER_RT_USAGES                                                                                           \
    (PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE | PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH |                       \
     PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_READ_ONLY_INPUT)

PalResult PAL_CALL createBufferDebug(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** buffer)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_BUFFER_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;

    if ((info->usages & PAL_BUFFER_USAGE_DEVICE_ADDRESS) != 0 &&
        (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_BUFFER_BUFFER_DEVICE_ADDRESS_NOT_ENABLED,
            "\n  [device=%p]\n  [usages=0x%x]",
            (const void*)device,
            info->usages);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if ((info->usages & PAL_BUFFER_RT_USAGES) != 0 &&
        (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_RAY_TRACING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_BUFFER_RAY_TRACING_NOT_ENABLED,
            "\n  [device=%p]\n  [usages=0x%x]",
            (const void*)device,
            info->usages);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalAdapterFeatures indirectFeatures = PAL_ADAPTER_FEATURE_INDIRECT_DRAW | PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH |
                                          PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH |
                                          PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING;

    if ((info->usages & PAL_BUFFER_USAGE_INDIRECT) != 0 && (deviceDebug->enabledFeatures & indirectFeatures) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_BUFFER_INDIRECT_DRAW_OR_DISPATCH_NOT_ENABLED,
            "\n  [device=%p]\n  [usages=0x%x]",
            (const void*)device,
            info->usages);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    BufferDebug* bufferDebug = palAllocate(g_Debug.allocator, sizeof(BufferDebug), 0);
    if (!bufferDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(bufferDebug, 0, sizeof(BufferDebug));

    PalBuffer* tmpBuffer = nullptr;
    PalResult result = inner->backend->vtbl1->createBuffer(inner, info, &tmpBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, bufferDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpBuffer->backend = inner->backend;
    bufferDebug->base.backend = deviceDebug->base.backend;
    bufferDebug->base.device = deviceDebug;
    bufferDebug->base.inner = tmpBuffer;
    bufferDebug->base.type = PAL_NATIVE_HANDLE_TYPE_BUFFER;

    bufferDebug->usages = info->usages;
    bufferDebug->size = info->size;
    bufferDebug->isBound = (info->memoryUsage == PAL_BUFFER_MEMORY_USAGE_MANUAL) ? PAL_FALSE : PAL_TRUE;

    if (info->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD) {
        bufferDebug->memoryType = PAL_MEMORY_TYPE_CPU_UPLOAD;
    } else if (info->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_READBACK) {
        bufferDebug->memoryType = PAL_MEMORY_TYPE_CPU_READBACK;
    } else if (info->memoryUsage == PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY) {
        bufferDebug->memoryType = PAL_MEMORY_TYPE_GPU_ONLY;
    }

    incrementCounter(&deviceDebug->childObjectCount);
    *buffer = (PalBuffer*)bufferDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyBufferDebug(PalBuffer* buffer)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    PalBuffer* inner = bufferDebug->base.inner;
    DeviceDebug* deviceDebug = bufferDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_BUFFER_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyBuffer(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, bufferDebug);

    LEAVE_DEBUG_OBJECT(deviceDebug);
}

void PAL_CALL getBufferMemoryRequirementsDebug(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements)
{
    if (!buffer || !requirements) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_BUFFER_MEMORY_REQUIREMENTS_INVALID_ARGUMENT,
            "\n  [buffer=%p]\n  [requirements=%p]",
            (const void*)buffer,
            (const void*)requirements);
        return;
    }

    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    PalBuffer* inner = bufferDebug->base.inner;
    inner->backend->vtbl1->getBufferMemoryRequirements(inner, requirements);
    bufferDebug->requirements = *requirements;
}

PalResult PAL_CALL bindBufferMemoryDebug(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    ENTER_DEBUG_OBJECT(
        bufferDebug,
        DEBUG_VUID_BIND_BUFFER_MEMORY_BUFFER_CONCURRENT_ACCESS,
        "\n  [buffer=%p]",
        (const void*)buffer);

    MemoryDebug* memoryDebug = (MemoryDebug*)memory;
    PalBuffer* inner = bufferDebug->base.inner;

    if (bufferDebug->isBound) {
        DEBUG_LOG_ERROR(DEBUG_VUID_BIND_BUFFER_MEMORY_BUFFER_ALREADY_BOUND, "\n  [buffer=%p]", (const void*)buffer);
        LEAVE_DEBUG_OBJECT(bufferDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if ((bufferDebug->requirements.supportedMemoryTypes & (1U << memoryDebug->type)) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_BIND_BUFFER_MEMORY_BUFFER_MEMORY_TYPE_MISMATCH,
            "\n  [buffer=%p]\n  [memory=%p]\n  [memoryType=%u]\n  [supportedMemoryTypes=0x%x]",
            (const void*)buffer,
            (const void*)memory,
            memoryDebug->type,
            bufferDebug->requirements.supportedMemoryTypes);
        LEAVE_DEBUG_OBJECT(bufferDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (offset > memoryDebug->size || (memoryDebug->size - offset) < bufferDebug->requirements.size) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_BIND_BUFFER_MEMORY_BUFFER_MEMORY_BIND_SIZE,
            "\n  [buffer=%p]\n  [memory=%p]\n  [memorySize=%llu]\n  [offset=%llu]\n  [requiredSize=%llu]",
            (const void*)buffer,
            (const void*)memory,
            (unsigned long long)memoryDebug->size,
            (unsigned long long)offset,
            (unsigned long long)bufferDebug->requirements.size);
        LEAVE_DEBUG_OBJECT(bufferDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (bufferDebug->requirements.alignment > 0 && (offset % bufferDebug->requirements.alignment) != 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_BIND_BUFFER_MEMORY_BUFFER_MEMORY_BIND_ALIGNMENT,
            "\n  [buffer=%p]\n  [offset=%llu]\n  [requiredAlignment=%llu]",
            (const void*)buffer,
            (unsigned long long)offset,
            (unsigned long long)bufferDebug->requirements.alignment);
        LEAVE_DEBUG_OBJECT(bufferDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = inner->backend->vtbl1->bindBufferMemory(inner, memoryDebug->base.inner, offset);
    if (result == PAL_RESULT_SUCCESS) {
        bufferDebug->isBound = PAL_TRUE;
        bufferDebug->memoryType = memoryDebug->type;
    }

    LEAVE_DEBUG_OBJECT(bufferDebug);
    return result;
}

PalResult PAL_CALL mapBufferDebug(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    ENTER_DEBUG_OBJECT(
        bufferDebug,
        DEBUG_VUID_MAP_BUFFER_BUFFER_CONCURRENT_ACCESS,
        "\n  [buffer=%p]",
        (const void*)buffer);

    PalBuffer* inner = bufferDebug->base.inner;

    if (!bufferDebug->isBound) {
        DEBUG_LOG_ERROR(DEBUG_VUID_MAP_BUFFER_BUFFER_NOT_BOUND, "\n  [buffer=%p]", (const void*)buffer);
        LEAVE_DEBUG_OBJECT(bufferDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (bufferDebug->isMapped) {
        DEBUG_LOG_ERROR(DEBUG_VUID_MAP_BUFFER_BUFFER_ALREADY_MAPPED, "\n  [buffer=%p]", (const void*)buffer);
        LEAVE_DEBUG_OBJECT(bufferDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (offset > bufferDebug->size || size > (bufferDebug->size - offset)) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_MAP_BUFFER_BUFFER_MAP_RANGE,
            "\n  [buffer=%p]\n  [bufferSize=%llu]\n  [offset=%llu]\n  [size=%llu]",
            (const void*)buffer,
            (unsigned long long)bufferDebug->size,
            (unsigned long long)offset,
            (unsigned long long)size);
        LEAVE_DEBUG_OBJECT(bufferDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = inner->backend->vtbl1->mapBuffer(inner, offset, size, ptr);
    if (result == PAL_RESULT_SUCCESS) {
        bufferDebug->isMapped = PAL_TRUE;
    }

    LEAVE_DEBUG_OBJECT(bufferDebug);
    return result;
}

void PAL_CALL unmapBufferDebug(PalBuffer* buffer)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    ENTER_DEBUG_OBJECT(
        bufferDebug,
        DEBUG_VUID_UNMAP_BUFFER_BUFFER_CONCURRENT_ACCESS,
        "\n  [buffer=%p]",
        (const void*)buffer);

    PalBuffer* inner = bufferDebug->base.inner;

    if (!bufferDebug->isMapped) {
        DEBUG_LOG_ERROR(DEBUG_VUID_UNMAP_BUFFER_BUFFER_NOT_MAPPED, "\n  [buffer=%p]", (const void*)buffer);
        LEAVE_DEBUG_OBJECT(bufferDebug);
        return;
    }

    inner->backend->vtbl1->unmapBuffer(inner);
    bufferDebug->isMapped = PAL_FALSE;
    LEAVE_DEBUG_OBJECT(bufferDebug);
}

PalDeviceAddress PAL_CALL getBufferDeviceAddressDebug(PalBuffer* buffer)
{
    BufferDebug* bufferDebug = (BufferDebug*)buffer;
    PalBuffer* inner = bufferDebug->base.inner;

    if ((bufferDebug->usages & PAL_BUFFER_USAGE_DEVICE_ADDRESS) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_BUFFER_DEVICE_ADDRESS_BUFFER_MISSING_DEVICE_ADDRESS_USAGE,
            "\n  [buffer=%p]\n  [usages=0x%x]",
            (const void*)buffer,
            bufferDebug->usages);
        return 0;
    }

    return inner->backend->vtbl1->getBufferDeviceAddress(inner);
}