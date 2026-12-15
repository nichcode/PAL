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
#include "pal2/graphics/descriptor.h"
#include <string.h>

PalResult PAL_CALL createDescriptorSetLayoutDebug(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** layout)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    DescriptorSetLayoutDebug* layoutDebug = palAllocate(g_Debug.allocator, sizeof(DescriptorSetLayoutDebug), 0);
    if (!layoutDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalDescriptorSetLayoutBinding* bindingsCopy = nullptr;
    if (info->bindingCount > 0) {
        size_t bytes = sizeof(PalDescriptorSetLayoutBinding) * info->bindingCount;
        bindingsCopy = palAllocate(g_Debug.allocator, bytes, 0);
        if (!bindingsCopy) {
            palFree(g_Debug.allocator, layoutDebug);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
        }
        memcpy(bindingsCopy, info->bindings, bytes);
    }

    PalDescriptorSetLayout* baseLayout = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createDescriptorSetLayout(
        deviceDebug->base,
        info,
        &baseLayout);
        
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, bindingsCopy);
        palFree(g_Debug.allocator, layoutDebug);
        return result;
    }

    layoutDebug->backend = &g_DebugBackend;
    layoutDebug->adapter = deviceDebug->adapter;
    layoutDebug->base = baseLayout;
    layoutDebug->device = deviceDebug;
    layoutDebug->bindings = bindingsCopy;
    layoutDebug->bindingCount = info->bindingCount;
    layoutDebug->flags = info->flags;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *layout = (PalDescriptorSetLayout*)layoutDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorSetLayoutDebug(PalDescriptorSetLayout* layout)
{
    DescriptorSetLayoutDebug* layoutDebug = (DescriptorSetLayoutDebug*)layout;
    DeviceDebug* deviceDebug = layoutDebug->device;

    deviceDebug->base->backend->vtbl1->destroyDescriptorSetLayout(layoutDebug->base);

    palFree(g_Debug.allocator, layoutDebug->bindings);
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, layoutDebug);
}

PalResult PAL_CALL createDescriptorPoolDebug(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** pool)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    DescriptorPoolDebug* poolDebug = palAllocate(g_Debug.allocator, sizeof(DescriptorPoolDebug), 0);
    if (!poolDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalDescriptorPool* basePool = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createDescriptorPool(deviceDebug->base, info, &basePool);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, poolDebug);
        return result;
    }

    poolDebug->backend = &g_DebugBackend;
    poolDebug->adapter = deviceDebug->adapter;
    poolDebug->base = basePool;
    poolDebug->device = deviceDebug;
    poolDebug->flags = info->flags;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *pool = (PalDescriptorPool*)poolDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorPoolDebug(PalDescriptorPool* pool)
{
    DescriptorPoolDebug* poolDebug = (DescriptorPoolDebug*)pool;
    DeviceDebug* deviceDebug = poolDebug->device;

    deviceDebug->base->backend->vtbl1->destroyDescriptorPool(poolDebug->base);

    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, poolDebug);
}

PalResult PAL_CALL resetDescriptorPoolDebug(PalDescriptorPool* pool)
{
    DescriptorPoolDebug* poolDebug = (DescriptorPoolDebug*)pool;
    return poolDebug->base->backend->vtbl1->resetDescriptorPool(poolDebug->base);
}

PalResult PAL_CALL allocateDescriptorSetDebug(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** set)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    DescriptorPoolDebug* poolDebug = (DescriptorPoolDebug*)pool;
    DescriptorSetLayoutDebug* layoutDebug = (DescriptorSetLayoutDebug*)layout;

    PalBool poolIndexed = (poolDebug->flags != PAL_DESCRIPTOR_INDEXING_FLAG_NONE);
    PalBool layoutIndexed = (layoutDebug->flags != PAL_DESCRIPTOR_INDEXING_FLAG_NONE);
    if (poolIndexed != layoutIndexed) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_ALLOCATE_DESCRIPTOR_SET_INDEXING_MISMATCH, (void*)layout, (void*)pool);
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    DescriptorSetDebug* setDebug = palAllocate(g_Debug.allocator, sizeof(DescriptorSetDebug), 0);
    if (!setDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalDescriptorSet* baseSet = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->allocateDescriptorSet(
        deviceDebug->base,
        poolDebug->base,
        layoutDebug->base,
        &baseSet);

    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, setDebug);
        return result;
    }

    setDebug->backend = &g_DebugBackend;
    setDebug->adapter = deviceDebug->adapter;
    setDebug->base = baseSet;
    setDebug->device = deviceDebug;
    setDebug->pool = poolDebug;
    setDebug->layout = layoutDebug;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *set = (PalDescriptorSet*)setDebug;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL updateDescriptorSetDebug(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalBool hasNullDescriptorFeature = (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_NULL_DESCRIPTORS) != 0;

    PalDescriptorSetWriteInfo* unwrappedWrites = palAllocate(
        g_Debug.allocator,
        sizeof(PalDescriptorSetWriteInfo) * count,
        0);

    if (!unwrappedWrites) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;

    for (uint32_t i = 0; i < count; i++) {
        const PalDescriptorSetWriteInfo* src = &infos[i];
        DescriptorSetDebug* setDebug = (DescriptorSetDebug*)src->descriptorSet;

        if (setDebug->device != deviceDebug) {
            LOG_VALIDATION_ERROR(
                DEBUG_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_MISMATCH,
                (void*)device,
                (void*)src->descriptorSet);

            result = palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
            goto cleanup;
        }

        unwrappedWrites[i] = *src;
        unwrappedWrites[i].descriptorSet = setDebug->base;

        if (src->descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
            src->descriptorType == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
            PalDescriptorBufferInfo* bufInfos = palAllocate(
                g_Debug.allocator,
                sizeof(PalDescriptorBufferInfo) * src->descriptorCount,
                0);

            if (!bufInfos) {
                result = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
                goto cleanup;
            }
            unwrappedWrites[i].bufferInfos = bufInfos;

            for (uint32_t j = 0; j < src->descriptorCount; j++) {
                bufInfos[j] = src->bufferInfos[j];
                BufferDebug* bufDebug = (BufferDebug*)src->bufferInfos[j].buffer;
                if (!bufDebug) {
                    if (!hasNullDescriptorFeature) {
                        LOG_VALIDATION_ERROR(
                            DEBUG_VUID_UPDATE_DESCRIPTOR_SET_NULL_DESCRIPTOR_FEATURE_REQUIRED,
                            (void*)device,
                            (void*)src->descriptorSet);

                        result = palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
                        goto cleanup;
                    }
                } else {
                    if (bufDebug->device != deviceDebug) {
                        LOG_VALIDATION_ERROR(
                            DEBUG_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_MISMATCH,
                            (void*)device,
                            (void*)src->descriptorSet);

                        result = palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
                        goto cleanup;
                    }
                    bufInfos[j].buffer = bufDebug->base;
                }
            }

        } else if (src->descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
                   src->descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
            PalDescriptorImageViewInfo* viewInfos = palAllocate(
                g_Debug.allocator,
                sizeof(PalDescriptorImageViewInfo) * src->descriptorCount,
                0);

            if (!viewInfos) {
                result = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
                goto cleanup;
            }
            unwrappedWrites[i].imageViewInfos = viewInfos;

            for (uint32_t j = 0; j < src->descriptorCount; j++) {
                ImageViewDebug* viewDebug = (ImageViewDebug*)src->imageViewInfos[j].imageView;
                if (!viewDebug) {
                    if (!hasNullDescriptorFeature) {
                        LOG_VALIDATION_ERROR(
                            DEBUG_VUID_UPDATE_DESCRIPTOR_SET_NULL_DESCRIPTOR_FEATURE_REQUIRED,
                            (void*)device,
                            (void*)src->descriptorSet);

                        result = palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
                        goto cleanup;
                    }
                    viewInfos[j].imageView = nullptr;
                } else {
                    if (viewDebug->device != deviceDebug) {
                        LOG_VALIDATION_ERROR(
                            DEBUG_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_MISMATCH,
                            (void*)device,
                            (void*)src->descriptorSet);

                        result = palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
                        goto cleanup;
                    }
                    viewInfos[j].imageView = viewDebug->base;
                }
            }

        } else if (src->descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLER) {
            PalDescriptorSamplerInfo* samplerInfos = palAllocate(
                g_Debug.allocator,
                sizeof(PalDescriptorSamplerInfo) * src->descriptorCount,
                0);

            if (!samplerInfos) {
                result = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
                goto cleanup;
            }
            unwrappedWrites[i].samplerInfos = samplerInfos;

            for (uint32_t j = 0; j < src->descriptorCount; j++) {
                SamplerDebug* samplerDebug = (SamplerDebug*)src->samplerInfos[j].sampler;
                if (!samplerDebug) {
                    if (!hasNullDescriptorFeature) {
                        LOG_VALIDATION_ERROR(
                            DEBUG_VUID_UPDATE_DESCRIPTOR_SET_NULL_DESCRIPTOR_FEATURE_REQUIRED,
                            (void*)device,
                            (void*)src->descriptorSet);

                        result = palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
                        goto cleanup;
                    }
                    samplerInfos[j].sampler = nullptr;
                } else {
                    if (samplerDebug->device != deviceDebug) {
                        LOG_VALIDATION_ERROR(
                            DEBUG_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_MISMATCH,
                            (void*)device,
                            (void*)src->descriptorSet);

                        result = palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
                        goto cleanup;
                    }
                    samplerInfos[j].sampler = samplerDebug->base;
                }
            }

        } else if (src->descriptorType == PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE) {
            PalDescriptorTLASInfo* tlasInfos = palAllocate(
                g_Debug.allocator,
                sizeof(PalDescriptorTLASInfo) * src->descriptorCount,
                0);

            if (!tlasInfos) {
                result = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
                goto cleanup;
            }
            unwrappedWrites[i].tlasInfos = tlasInfos;

            for (uint32_t j = 0; j < src->descriptorCount; j++) {
                AccelerationStructureDebug* asDebug = (AccelerationStructureDebug*)src->tlasInfos[j].tlas;
                if (!asDebug) {
                    if (!hasNullDescriptorFeature) {
                        LOG_VALIDATION_ERROR(
                            DEBUG_VUID_UPDATE_DESCRIPTOR_SET_NULL_DESCRIPTOR_FEATURE_REQUIRED,
                            (void*)device,
                            (void*)src->descriptorSet);

                        result = palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
                        goto cleanup;
                    }
                    tlasInfos[j].tlas = nullptr;
                } else {
                    if (asDebug->device != deviceDebug) {
                        LOG_VALIDATION_ERROR(
                            DEBUG_VUID_UPDATE_DESCRIPTOR_SET_DEVICE_MISMATCH,
                            (void*)device,
                            (void*)src->descriptorSet);

                        result = palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
                        goto cleanup;
                    }
                    tlasInfos[j].tlas = asDebug->base;
                }
            }
        }
    }

    result = deviceDebug->base->backend->vtbl1->updateDescriptorSet(deviceDebug->base, count, unwrappedWrites);

cleanup:
    for (uint32_t i = 0; i < count; i++) {
        if (unwrappedWrites[i].descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
            unwrappedWrites[i].descriptorType == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
            if (unwrappedWrites[i].bufferInfos != infos[i].bufferInfos) {
                palFree(g_Debug.allocator, unwrappedWrites[i].bufferInfos);
            }

        } else if (unwrappedWrites[i].descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE ||
                   unwrappedWrites[i].descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
            if (unwrappedWrites[i].imageViewInfos != infos[i].imageViewInfos) {
                palFree(g_Debug.allocator, unwrappedWrites[i].imageViewInfos);
            }

        } else if (unwrappedWrites[i].descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLER) {
            if (unwrappedWrites[i].samplerInfos != infos[i].samplerInfos) {
                palFree(g_Debug.allocator, unwrappedWrites[i].samplerInfos);
            }

        } else if (unwrappedWrites[i].descriptorType == PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE) {
            if (unwrappedWrites[i].tlasInfos != infos[i].tlasInfos) {
                palFree(g_Debug.allocator, unwrappedWrites[i].tlasInfos);
            }
        }
    }

    palFree(g_Debug.allocator, unwrappedWrites);
    return result;
}

void PAL_CALL queryDescriptorIndexingCapabilitiesDebug(
    PalDevice* device,
    PalDescriptorIndexingCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUERY_DESCRIPTOR_INDEXING_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->queryDescriptorIndexingCapabilities(deviceDebug->base, caps);
}