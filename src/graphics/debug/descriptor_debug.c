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
#include "pal2/graphics/descriptor.h"
#include <string.h>

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalBool hasNullDescriptorHandle(const PalDescriptorSetWriteInfo* writeInfo)
{
    switch (writeInfo->descriptorType) {
    case PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
    case PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER: {
        if (!writeInfo->bufferInfos) {
            return writeInfo->descriptorCount > 0;
        }
        for (uint32_t j = 0; j < writeInfo->descriptorCount; j++) {
            if (writeInfo->bufferInfos[j].buffer == nullptr) {
                return PAL_TRUE;
            }
        }
        return PAL_FALSE;
    }

    case PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
    case PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE: {
        if (!writeInfo->imageViewInfos) {
            return writeInfo->descriptorCount > 0;
        }
        for (uint32_t j = 0; j < writeInfo->descriptorCount; j++) {
            if (writeInfo->imageViewInfos[j].imageView == nullptr) {
                return PAL_TRUE;
            }
        }
        return PAL_FALSE;
    }

    case PAL_DESCRIPTOR_TYPE_SAMPLER: {
        if (!writeInfo->samplerInfos) {
            return writeInfo->descriptorCount > 0;
        }
        for (uint32_t j = 0; j < writeInfo->descriptorCount; j++) {
            if (writeInfo->samplerInfos[j].sampler == nullptr) {
                return PAL_TRUE;
            }
        }
        return PAL_FALSE;
    }

    case PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE: {
        if (!writeInfo->tlasInfos) {
            return writeInfo->descriptorCount > 0;
        }
        for (uint32_t j = 0; j < writeInfo->descriptorCount; j++) {
            if (writeInfo->tlasInfos[j].tlas == nullptr) {
                return PAL_TRUE;
            }
        }
        return PAL_FALSE;
    }

    default:
        return PAL_FALSE;
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createDescriptorSetLayoutDebug(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** layout)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_DESCRIPTOR_SET_LAYOUT_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;

    DescriptorSetLayoutDebug* layoutDebug = palAllocate(g_Debug.allocator, sizeof(DescriptorSetLayoutDebug), 0);
    if (!layoutDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalDescriptorSetLayoutBinding* bindings = palAllocate(
        g_Debug.allocator,
        sizeof(PalDescriptorSetLayoutBinding) * info->bindingCount,
        0);

    if (!bindings) {
        palFree(g_Debug.allocator, layoutDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(layoutDebug, 0, sizeof(DescriptorSetLayoutDebug));
    memset(bindings, 0, sizeof(PalDescriptorSetLayoutBinding) * info->bindingCount);

    PalDescriptorSetLayout* tmpLayout = nullptr;
    PalResult result = inner->backend->vtbl1->createDescriptorSetLayout(inner, info, &tmpLayout);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, layoutDebug);
        palFree(g_Debug.allocator, bindings);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpLayout->backend = inner->backend;
    layoutDebug->base.backend = deviceDebug->base.backend;
    layoutDebug->base.device = deviceDebug;
    layoutDebug->base.inner = tmpLayout;
    layoutDebug->base.type = PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET_LAYOUT;

    for (uint32_t i = 0; i < info->bindingCount; i++) {
        bindings[i].descriptorCount = info->bindings[i].descriptorCount;
        bindings[i].descriptorType = info->bindings[i].descriptorType;
    }

    layoutDebug->bindingCount = info->bindingCount;
    layoutDebug->bindings = bindings;
    layoutDebug->descriptorIndexingFlags = info->flags;

    incrementCounter(&deviceDebug->childObjectCount);
    *layout = (PalDescriptorSetLayout*)layoutDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorSetLayoutDebug(PalDescriptorSetLayout* layout)
{
    DescriptorSetLayoutDebug* layoutDebug = (DescriptorSetLayoutDebug*)layout;
    PalDescriptorSetLayout* inner = layoutDebug->base.inner;
    DeviceDebug* deviceDebug = layoutDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_DESCRIPTOR_SET_LAYOUT_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyDescriptorSetLayout(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, layoutDebug->bindings);
    palFree(g_Debug.allocator, layoutDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

PalResult PAL_CALL createDescriptorPoolDebug(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** pool)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_DESCRIPTOR_POOL_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;

    DescriptorPoolDebug* poolDebug = palAllocate(g_Debug.allocator, sizeof(DescriptorPoolDebug), 0);
    if (!poolDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    DescriptorSetDebug* sets = palAllocate(g_Debug.allocator, sizeof(DescriptorSetDebug) * info->maxDescriptorSets, 0);
    if (!sets) {
        palFree(g_Debug.allocator, poolDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(poolDebug, 0, sizeof(DescriptorPoolDebug));
    memset(sets, 0, sizeof(DescriptorSetDebug) * info->maxDescriptorSets);

    PalDescriptorPool* tmpPool = nullptr;
    PalResult result = inner->backend->vtbl1->createDescriptorPool(inner, info, &tmpPool);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, poolDebug);
        palFree(g_Debug.allocator, sets);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpPool->backend = inner->backend;
    poolDebug->base.backend = deviceDebug->base.backend;
    poolDebug->base.device = deviceDebug;
    poolDebug->base.inner = tmpPool;
    poolDebug->base.type = PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_POOL;

    poolDebug->setCount = info->maxDescriptorSets;
    poolDebug->sets = sets;
    poolDebug->descriptorIndexingFlags = info->flags;

    incrementCounter(&deviceDebug->childObjectCount);
    *pool = (PalDescriptorPool*)poolDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorPoolDebug(PalDescriptorPool* pool)
{
    DescriptorPoolDebug* poolDebug = (DescriptorPoolDebug*)pool;
    PalDescriptorPool* inner = poolDebug->base.inner;
    DeviceDebug* deviceDebug = poolDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_DESCRIPTOR_POOL_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroyDescriptorPool(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, poolDebug->sets);
    palFree(g_Debug.allocator, poolDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

PalResult PAL_CALL resetDescriptorPoolDebug(PalDescriptorPool* pool)
{
    DescriptorPoolDebug* poolDebug = (DescriptorPoolDebug*)pool;
    ENTER_DEBUG_OBJECT(
        poolDebug,
        DEBUG_VUID_RESET_DESCRIPTOR_POOL_DESCRIPTOR_POOL_CONCURRENT_ACCESS,
        "\n  [pool=%p]",
        (const void*)pool);

    PalDescriptorPool* inner = poolDebug->base.inner;
    poolDebug->usedSetCount = 0;
    PalResult result = inner->backend->vtbl1->resetDescriptorPool(inner);
    LEAVE_DEBUG_OBJECT(poolDebug);
    return result;
}

PalResult PAL_CALL allocateDescriptorSetDebug(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** set)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    DescriptorPoolDebug* poolDebug = (DescriptorPoolDebug*)pool;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_ALLOCATE_DESCRIPTOR_SET_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    ENTER_DEBUG_OBJECT(
        poolDebug,
        DEBUG_VUID_ALLOCATE_DESCRIPTOR_SET_DESCRIPTOR_POOL_CONCURRENT_ACCESS,
        "\n  [pool=%p]",
        (const void*)pool);

    PalDevice* inner = deviceDebug->base.inner;
    DescriptorSetLayoutDebug* layoutDebug = (DescriptorSetLayoutDebug*)layout;

    if (poolDebug->descriptorIndexingFlags != layoutDebug->descriptorIndexingFlags) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_ALLOCATE_DESCRIPTOR_SET_DESCRIPTOR_INDEXING_MISMATCH,
            "\n  [pool=%p]\n  [poolDescriptorIndexing=%u]\n  [layout=%p]\n  [layoutDescriptorIndexing=%u]",
            (const void*)pool,
            poolDebug->descriptorIndexingFlags,
            (const void*)layout,
            layoutDebug->descriptorIndexingFlags);
        LEAVE_DEBUG_OBJECT(poolDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (poolDebug->usedSetCount >= poolDebug->setCount) {
        LEAVE_DEBUG_OBJECT(poolDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalDescriptorSet* tmpSet = nullptr;
    PalResult result = inner->backend->vtbl1->allocateDescriptorSet(
        inner,
        poolDebug->base.inner,
        layoutDebug->base.inner,
        &tmpSet);

    if (result != PAL_RESULT_SUCCESS) {
        LEAVE_DEBUG_OBJECT(poolDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    DescriptorSetDebug* setDebug = &poolDebug->sets[poolDebug->usedSetCount];

    tmpSet->backend = inner->backend;
    setDebug->base.backend = poolDebug->base.backend;
    setDebug->base.device = poolDebug->base.device;
    setDebug->base.inner = tmpSet;
    setDebug->base.type = PAL_NATIVE_HANDLE_TYPE_DESCRIPTOR_SET;

    setDebug->layout = layoutDebug;
    poolDebug->usedSetCount++;

    *set = (PalDescriptorSet*)setDebug;
    LEAVE_DEBUG_OBJECT(poolDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL updateDescriptorSetDebug(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;

    for (uint32_t i = 0; i < count; i++) {
        const PalDescriptorSetWriteInfo* writeInfo = &infos[i];
        DescriptorSetDebug* setDebug = (DescriptorSetDebug*)writeInfo->descriptorSet;

        if (setDebug->base.device != deviceDebug) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_MISMATCH,
                "\n  [device=%p]\n  [writeIndex=%u]\n  [set=%p]\n  [setDevice=%p]",
                (const void*)device,
                i,
                (const void*)writeInfo->descriptorSet,
                (const void*)setDebug->base.device);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }

        if (hasNullDescriptorHandle(writeInfo) &&
            (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_NULL_DESCRIPTORS) == 0) {
            DEBUG_LOG_ERROR(
                DEBUG_VUID_UPDATE_DESCRIPTOR_SET_NULL_DESCRIPTORS_NOT_ENABLED,
                "\n  [device=%p]\n  [writeIndex=%u]\n  [descriptorType=%u]",
                (const void*)device,
                i,
                writeInfo->descriptorType);
            LEAVE_DEBUG_OBJECT(deviceDebug);
            return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    PalDescriptorSetWriteInfo* innerWriteInfos = palAllocate(
        g_Debug.allocator,
        sizeof(PalDescriptorSetWriteInfo) * count,
        0);

    if (!innerWriteInfos) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(innerWriteInfos, 0, sizeof(PalDescriptorSetWriteInfo) * count);

    PalBool allocFailed = PAL_FALSE;
    for (uint32_t i = 0; i < count; i++) {
        const PalDescriptorSetWriteInfo* writeInfo = &infos[i];
        PalDescriptorSetWriteInfo* innerWriteInfo = &innerWriteInfos[i];

        innerWriteInfo->arrayElement = writeInfo->arrayElement;
        innerWriteInfo->descriptorCount = writeInfo->descriptorCount;
        innerWriteInfo->descriptorType = writeInfo->descriptorType;
        innerWriteInfo->layoutBindingIndex = writeInfo->layoutBindingIndex;

        DescriptorSetDebug* setDebug = (DescriptorSetDebug*)writeInfo->descriptorSet;
        innerWriteInfo->descriptorSet = setDebug->base.inner;

        if (writeInfo->bufferInfos && writeInfo->descriptorCount > 0) {
            size_t size = sizeof(PalDescriptorBufferInfo) * writeInfo->descriptorCount;
            PalDescriptorBufferInfo* bufferInfos = palAllocate(g_Debug.allocator, size, 0);
            if (!bufferInfos) {
                allocFailed = PAL_TRUE;
                break;
            }
            memset(bufferInfos, 0, size);

            for (uint32_t j = 0; j < writeInfo->descriptorCount; j++) {
                bufferInfos[j].offset = writeInfo->bufferInfos[j].offset;
                bufferInfos[j].size = writeInfo->bufferInfos[j].size;
                bufferInfos[j].stride = writeInfo->bufferInfos[j].stride;

                if (writeInfo->bufferInfos[j].buffer) {
                    BufferDebug* bufferDebug = (BufferDebug*)writeInfo->bufferInfos[j].buffer;
                    bufferInfos[j].buffer = bufferDebug->base.inner;
                }
            }
            innerWriteInfo->bufferInfos = bufferInfos;
        }

        if (writeInfo->tlasInfos && writeInfo->descriptorCount > 0) {
            size_t size = sizeof(PalDescriptorTLASInfo) * writeInfo->descriptorCount;
            PalDescriptorTLASInfo* tlasInfos = palAllocate(g_Debug.allocator, size, 0);
            if (!tlasInfos) {
                allocFailed = PAL_TRUE;
                break;
            }
            memset(tlasInfos, 0, size);

            for (uint32_t j = 0; j < writeInfo->descriptorCount; j++) {
                if (writeInfo->tlasInfos[j].tlas) {
                    AccelerationStructureDebug* asDebug = (AccelerationStructureDebug*)writeInfo->tlasInfos[j].tlas;
                    tlasInfos[j].tlas = asDebug->base.inner;
                }
            }
            innerWriteInfo->tlasInfos = tlasInfos;
        }

        if (writeInfo->imageViewInfos && writeInfo->descriptorCount > 0) {
            size_t size = sizeof(PalDescriptorImageViewInfo) * writeInfo->descriptorCount;
            PalDescriptorImageViewInfo* imageViewInfos = palAllocate(g_Debug.allocator, size, 0);
            if (!imageViewInfos) {
                allocFailed = PAL_TRUE;
                break;
            }
            memset(imageViewInfos, 0, size);

            for (uint32_t j = 0; j < writeInfo->descriptorCount; j++) {
                if (writeInfo->imageViewInfos[j].imageView) {
                    ImageViewDebug* imageViewDebug = (ImageViewDebug*)writeInfo->imageViewInfos[j].imageView;
                    imageViewInfos[j].imageView = imageViewDebug->base.inner;
                }
            }
            innerWriteInfo->imageViewInfos = imageViewInfos;
        }

        if (writeInfo->samplerInfos && writeInfo->descriptorCount > 0) {
            size_t size = sizeof(PalDescriptorSamplerInfo) * writeInfo->descriptorCount;
            PalDescriptorSamplerInfo* samplerInfos = palAllocate(g_Debug.allocator, size, 0);
            if (!samplerInfos) {
                allocFailed = PAL_TRUE;
                break;
            }
            memset(samplerInfos, 0, size);

            for (uint32_t j = 0; j < writeInfo->descriptorCount; j++) {
                if (writeInfo->samplerInfos[j].sampler) {
                    SamplerDebug* samplerDebug = (SamplerDebug*)writeInfo->samplerInfos[j].sampler;
                    samplerInfos[j].sampler = samplerDebug->base.inner;
                }
            }
            innerWriteInfo->samplerInfos = samplerInfos;
        }
    }

    if (allocFailed) {
        for (uint32_t i = 0; i < count; i++) {
            if (innerWriteInfos[i].bufferInfos) {
                palFree(g_Debug.allocator, (void*)innerWriteInfos[i].bufferInfos);
            }
            if (innerWriteInfos[i].tlasInfos) {
                palFree(g_Debug.allocator, (void*)innerWriteInfos[i].tlasInfos);
            }
            if (innerWriteInfos[i].imageViewInfos) {
                palFree(g_Debug.allocator, (void*)innerWriteInfos[i].imageViewInfos);
            }
            if (innerWriteInfos[i].samplerInfos) {
                palFree(g_Debug.allocator, (void*)innerWriteInfos[i].samplerInfos);
            }
        }
        palFree(g_Debug.allocator, innerWriteInfos);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    inner->backend->vtbl1->updateDescriptorSet(inner, count, innerWriteInfos);

    for (uint32_t i = 0; i < count; i++) {
        if (innerWriteInfos[i].bufferInfos) {
            palFree(g_Debug.allocator, (void*)innerWriteInfos[i].bufferInfos);
        }

        if (innerWriteInfos[i].tlasInfos) {
            palFree(g_Debug.allocator, (void*)innerWriteInfos[i].tlasInfos);
        }

        if (innerWriteInfos[i].imageViewInfos) {
            palFree(g_Debug.allocator, (void*)innerWriteInfos[i].imageViewInfos);
        }

        if (innerWriteInfos[i].samplerInfos) {
            palFree(g_Debug.allocator, (void*)innerWriteInfos[i].samplerInfos);
        }
    }

    palFree(g_Debug.allocator, innerWriteInfos);
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL queryDescriptorIndexingCapabilitiesDebug(
    PalDevice* device,
    PalDescriptorIndexingCapabilities* caps)
{
    if (!device || !caps) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_DESCRIPTOR_INDEXING_CAPABILITIES_INVALID_ARGUMENT,
            "\n  [device=%p]\n  [caps=%p]",
            (const void*)device,
            (const void*)caps);
        return;
    }

    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_DESCRIPTOR_INDEXING_CAPABILITIES_DESCRIPTOR_INDEXING_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    inner->backend->vtbl1->queryDescriptorIndexingCapabilities(inner, caps);
}