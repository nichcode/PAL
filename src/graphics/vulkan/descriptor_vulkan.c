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

#include "pal2/graphics/descriptor.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static VkDescriptorType descriptortypeToVk(PalDescriptorType type)
{
    switch (type) {
    case PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER:
        return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

    case PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
        return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

    case PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
        return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;

    case PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE:
        return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;

    case PAL_DESCRIPTOR_TYPE_SAMPLER:
        return VK_DESCRIPTOR_TYPE_SAMPLER;

    case PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE:
        return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
    }

    return 0;
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createDescriptorSetLayoutVk(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** outLayout)
{
    VkResult result;
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkDescriptorSetLayoutBinding* bindings = nullptr;
    VkDescriptorBindingFlags* bindingFlags = nullptr;

    if (info->flags != 0 && !(deviceVk->features & PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    uint32_t count = info->bindingCount;
    VkDescriptorSetLayoutBindingFlagsCreateInfoEXT flagsCreateInfo = {0};
    flagsCreateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO_EXT;

    DescriptorSetLayoutVk* layout = palAllocate(g_Vk.allocator, sizeof(DescriptorSetLayoutVk), 0);
    if (!layout) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    if (count > 0) {
        bindings = palAllocate(g_Vk.allocator, sizeof(VkDescriptorSetLayoutBinding) * (size_t)count, 0);
        if (!bindings) {
            palFree(g_Vk.allocator, layout);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        }

        if (info->flags != 0) {
            bindingFlags = palAllocate(g_Vk.allocator, sizeof(VkDescriptorBindingFlags) * (size_t)count, 0);
            if (!bindingFlags) {
                palFree(g_Vk.allocator, bindings);
                palFree(g_Vk.allocator, layout);
                return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
            }
            memset(bindingFlags, 0, sizeof(VkDescriptorBindingFlags) * (size_t)count);
        }
    }

    VkDescriptorSetLayoutCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    createInfo.bindingCount = count;
    createInfo.pBindings = bindings;

    uint32_t bindingIndex = 0;
    for (uint32_t i = 0; i < count; i++) {
        VkDescriptorSetLayoutBinding* binding = &bindings[i];
        binding->binding = bindingIndex++;
        binding->descriptorCount = info->bindings[i].descriptorCount;
        binding->descriptorType = descriptortypeToVk(info->bindings[i].descriptorType);

        binding->pImmutableSamplers = nullptr;
        binding->stageFlags = deviceVk->shaderStages;

        if (bindingFlags) {
            if (info->flags & PAL_DESCRIPTOR_INDEXING_FLAG_UPDATE_AFTER_BIND) {
                bindingFlags[i] |= VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT_EXT;
                bindingFlags[i] |= VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT_EXT;
            }

            if (info->flags & PAL_DESCRIPTOR_INDEXING_FLAG_PARTIALLY_BOUND) {
                bindingFlags[i] |= VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT_EXT;
            }
        }
    }

    if (info->flags != 0) {
        if (bindingFlags) {
            flagsCreateInfo.bindingCount = count;
            flagsCreateInfo.pBindingFlags = bindingFlags;
            createInfo.pNext = &flagsCreateInfo;
        }

        if (info->flags & PAL_DESCRIPTOR_INDEXING_FLAG_UPDATE_AFTER_BIND) {
            createInfo.flags |= VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT_EXT;
        }
    }

    result = g_Vk.createDescriptorSetLayout(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &layout->handle);

    if (bindingFlags) {
        palFree(g_Vk.allocator, bindingFlags);
    }
    if (bindings) {
        palFree(g_Vk.allocator, bindings);
    }

    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, layout);
        return makeResultVk(result);
    }

    layout->device = deviceVk;
    layout->flags = info->flags;
    *outLayout = (PalDescriptorSetLayout*)layout;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorSetLayoutVk(PalDescriptorSetLayout* layout)
{
    DescriptorSetLayoutVk* layoutVk = (DescriptorSetLayoutVk*)layout;
    g_Vk.destroyDescriptorSetLayout(layoutVk->device->handle, layoutVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, layoutVk);
}

PalResult PAL_CALL createDescriptorPoolVk(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** pool)
{
    VkResult result;
    DeviceVk* deviceVk = (DeviceVk*)device;
    DescriptorPoolVk* poolVk = nullptr;
    VkDescriptorPoolSize* poolSizes = nullptr;

    uint32_t bindingSizeCount = info->bindingSizeCount;
    VkDescriptorPoolCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;

    if (info->flags != 0 && !(deviceVk->features & PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    poolVk = palAllocate(g_Vk.allocator, sizeof(DescriptorPoolVk), 0);
    if (!poolVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    if (bindingSizeCount > 0) {
        poolSizes = palAllocate(g_Vk.allocator, sizeof(VkDescriptorPoolSize) * (size_t)bindingSizeCount, 0);
        if (!poolSizes) {
            palFree(g_Vk.allocator, poolVk);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        }
    }

    for (uint32_t i = 0; i < bindingSizeCount; i++) {
        VkDescriptorPoolSize* poolSize = &poolSizes[i];
        poolSize->descriptorCount = info->bindingSizes[i].bindingCount;
        poolSize->type = descriptortypeToVk(info->bindingSizes[i].descriptorType);
    }

    createInfo.maxSets = info->maxDescriptorSets;
    createInfo.poolSizeCount = bindingSizeCount;
    createInfo.pPoolSizes = poolSizes;

    result = g_Vk.createDescriptorPool(deviceVk->handle, &createInfo, &g_Vk.allocatorVk, &poolVk->handle);
    if (poolSizes) {
        palFree(g_Vk.allocator, poolSizes);
    }

    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, poolVk);
        return makeResultVk(result);
    }

    poolVk->device = deviceVk;
    poolVk->flags = info->flags;
    *pool = (PalDescriptorPool*)poolVk;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorPoolVk(PalDescriptorPool* pool)
{
    DescriptorPoolVk* poolVk = (DescriptorPoolVk*)pool;
    g_Vk.destroyDescriptorPool(poolVk->device->handle, poolVk->handle, &g_Vk.allocatorVk);
    palFree(g_Vk.allocator, pool);
}

PalResult PAL_CALL resetDescriptorPoolVk(PalDescriptorPool* pool)
{
    DescriptorPoolVk* poolVk = (DescriptorPoolVk*)pool;
    g_Vk.resetDescriptorPool(poolVk->device->handle, poolVk->handle, 0);
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL allocateDescriptorSetVk(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** outSet)
{
    VkResult result;
    DeviceVk* deviceVk = (DeviceVk*)device;
    DescriptorPoolVk* poolVk = (DescriptorPoolVk*)pool;
    DescriptorSetLayoutVk* layoutVk = (DescriptorSetLayoutVk*)layout;
    DescriptorSetVk* set = nullptr;

    if (layoutVk->flags != poolVk->flags) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    set = palAllocate(g_Vk.allocator, sizeof(DescriptorSetVk), 0);
    if (!set) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkDescriptorSetAllocateInfo allocateInfo = {0};
    allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocateInfo.descriptorPool = poolVk->handle;
    allocateInfo.descriptorSetCount = 1;
    allocateInfo.pSetLayouts = &layoutVk->handle;

    result = g_Vk.allocateDescriptorSet(deviceVk->handle, &allocateInfo, &set->handle);
    if (result != VK_SUCCESS) {
        palFree(g_Vk.allocator, set);
        return makeResultVk(result);
    }

    set->pool = poolVk;
    set->device = deviceVk;
    *outSet = (PalDescriptorSet*)set;

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL updateDescriptorSetVk(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos)
{
    if (count == 0) {
        return PAL_RESULT_SUCCESS;
    }

    DeviceVk* deviceVk = (DeviceVk*)device;
    VkWriteDescriptorSet* writes = nullptr;
    VkDescriptorBufferInfo* bufferInfos = nullptr;
    VkDescriptorImageInfo* imageInfos = nullptr;

    VkAccelerationStructureKHR* tlas = nullptr;
    VkWriteDescriptorSetAccelerationStructureKHR* tlasInfos = nullptr;

    uint32_t bufferCount = 0;
    uint32_t imageCount = 0;
    uint32_t tlasCount = 0;
    uint32_t tlasInfoCount = 0;

    for (uint32_t i = 0; i < count; i++) {
        if (infos[i].descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
            infos[i].descriptorType == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
            bufferCount += infos[i].descriptorCount;

        } else if (infos[i].descriptorType == PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE) {
            tlasCount += infos[i].descriptorCount;
            tlasInfoCount++;

        } else {
            imageCount += infos[i].descriptorCount;
        }
    }

    writes = palAllocate(g_Vk.allocator, sizeof(VkWriteDescriptorSet) * (size_t)count, 0);
    if (!writes) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    memset(writes, 0, sizeof(VkWriteDescriptorSet) * (size_t)count);

    if (bufferCount) {
        bufferInfos = palAllocate(g_Vk.allocator, sizeof(VkDescriptorBufferInfo) * (size_t)bufferCount, 0);
        if (!bufferInfos) {
            palFree(g_Vk.allocator, writes);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        }
        memset(bufferInfos, 0, sizeof(VkDescriptorBufferInfo) * (size_t)bufferCount);
    }

    if (imageCount) {
        imageInfos = palAllocate(g_Vk.allocator, sizeof(VkDescriptorImageInfo) * (size_t)imageCount, 0);
        if (!imageInfos) {
            palFree(g_Vk.allocator, bufferInfos);
            palFree(g_Vk.allocator, writes);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        }
        memset(imageInfos, 0, sizeof(VkDescriptorImageInfo) * (size_t)imageCount);
    }

    if (tlasCount) {
        size_t tlasInfoSize = sizeof(VkWriteDescriptorSetAccelerationStructureKHR) * (size_t)tlasInfoCount;
        size_t tlasHandleSize = sizeof(VkAccelerationStructureKHR) * (size_t)tlasCount;
        tlasInfos = palAllocate(g_Vk.allocator, tlasInfoSize, 0);
        tlas = palAllocate(g_Vk.allocator, tlasHandleSize, 0);
        if (!tlasInfos || !tlas) {
            palFree(g_Vk.allocator, tlas);
            palFree(g_Vk.allocator, tlasInfos);
            palFree(g_Vk.allocator, imageInfos);
            palFree(g_Vk.allocator, bufferInfos);
            palFree(g_Vk.allocator, writes);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
        }

        memset(tlasInfos, 0, tlasInfoSize);
        memset(tlas, 0, tlasHandleSize);
    }

    // reset and reuse
    bufferCount = 0;
    imageCount = 0;
    tlasCount = 0;
    tlasInfoCount = 0;

    for (uint32_t i = 0; i < count; i++) {
        VkWriteDescriptorSet* write = &writes[i];
        const PalDescriptorSetWriteInfo* info = &infos[i];

        write->sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write->dstArrayElement = info->arrayElement;
        write->dstBinding = info->layoutBindingIndex;
        write->descriptorCount = info->descriptorCount;
        write->descriptorType = descriptortypeToVk(info->descriptorType);

        DescriptorSetVk* set = (DescriptorSetVk*)info->descriptorSet;
        write->dstSet = set->handle;

        for (uint32_t j = 0; j < write->descriptorCount; j++) {
            if (info->descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
                info->descriptorType == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
                if (bufferInfos && info->bufferInfos) {
                    VkDescriptorBufferInfo* bufferInfo = &bufferInfos[bufferCount + j];
                    const PalDescriptorBufferInfo* tmp = &info->bufferInfos[j];
                    BufferVk* bufferVk = (BufferVk*)tmp->buffer;

                    bufferInfo->buffer = bufferVk ? bufferVk->handle : VK_NULL_HANDLE;
                    bufferInfo->offset = tmp->offset;
                    bufferInfo->range = tmp->size;
                }

            } else if (info->descriptorType == PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE) {
                if (tlas && info->tlasInfos) {
                    const PalDescriptorTLASInfo* tmp = &info->tlasInfos[j];
                    AccelerationStructureVk* as = (AccelerationStructureVk*)tmp->tlas;
                    tlas[tlasCount + j] = as ? as->handle : VK_NULL_HANDLE;
                }

            } else {
                if (imageInfos) {
                    VkDescriptorImageInfo* imageInfo = &imageInfos[imageCount + j];

                    if (info->descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLER) {
                        if (info->samplerInfos) {
                            const PalDescriptorSamplerInfo* tmp = &info->samplerInfos[j];
                            SamplerVk* samplerVk = (SamplerVk*)tmp->sampler;
                            imageInfo->sampler = samplerVk ? samplerVk->handle : VK_NULL_HANDLE;
                            imageInfo->imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                        }

                    } else if (info->descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
                        if (info->imageViewInfos) {
                            const PalDescriptorImageViewInfo* tmp = &info->imageViewInfos[j];
                            ImageViewVk* imageViewVk = (ImageViewVk*)tmp->imageView;

                            imageInfo->sampler = VK_NULL_HANDLE;
                            imageInfo->imageLayout = VK_IMAGE_LAYOUT_GENERAL;
                            imageInfo->imageView = imageViewVk ? imageViewVk->handle : VK_NULL_HANDLE;
                        }

                    } else if (info->descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE) {
                        if (info->imageViewInfos) {
                            const PalDescriptorImageViewInfo* tmp = &info->imageViewInfos[j];
                            ImageViewVk* imageViewVk = (ImageViewVk*)tmp->imageView;

                            imageInfo->sampler = VK_NULL_HANDLE;
                            imageInfo->imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                            imageInfo->imageView = imageViewVk ? imageViewVk->handle : VK_NULL_HANDLE;
                        }
                    }
                }
            }
        }

        if (info->descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER ||
            info->descriptorType == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
            write->pBufferInfo = &bufferInfos[bufferCount];
            bufferCount += write->descriptorCount;

        } else if (info->descriptorType == PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE) {
            if (tlasInfos) {
                VkWriteDescriptorSetAccelerationStructureKHR* tlasInfo = &tlasInfos[tlasInfoCount];
                tlasInfo->sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR;
                tlasInfo->accelerationStructureCount = info->descriptorCount;
                tlasInfo->pAccelerationStructures = &tlas[tlasCount];

                write->pNext = &tlasInfos[tlasInfoCount++];
            }
            tlasCount += write->descriptorCount;

        } else {
            write->pImageInfo = &imageInfos[imageCount];
            imageCount += write->descriptorCount;
        }
    }

    g_Vk.updateDescriptorSet(deviceVk->handle, count, writes, 0, nullptr);
    palFree(g_Vk.allocator, writes);
    palFree(g_Vk.allocator, bufferInfos);
    palFree(g_Vk.allocator, imageInfos);
    palFree(g_Vk.allocator, tlasInfos);
    palFree(g_Vk.allocator, tlas);

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL queryDescriptorIndexingCapabilitiesVk(
    PalDevice* device,
    PalDescriptorIndexingCapabilities* caps)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    VkPhysicalDeviceDescriptorIndexingFeaturesEXT desc = {0};
    desc.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES_EXT;

    VkPhysicalDeviceProperties2 properties2 = {0};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    VkPhysicalDeviceDescriptorIndexingPropertiesEXT props = {0};
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_PROPERTIES_EXT;

    VkPhysicalDeviceFeatures2 features = {0};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    VkPhysicalDeviceAccelerationStructurePropertiesKHR accProps = {0};
    accProps.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR;

    features.pNext = &desc;
    props.pNext = &accProps;
    properties2.pNext = &props;
    g_Vk.getPhysicalDeviceFeatures2(deviceVk->phyDevice, &features);
    g_Vk.getPhysicalDeviceProperties2(deviceVk->phyDevice, &properties2);

    caps->flags = 0;
    if (desc.descriptorBindingPartiallyBound) {
        caps->flags |= PAL_DESCRIPTOR_INDEXING_FLAG_PARTIALLY_BOUND;
    }

    if (desc.descriptorBindingUpdateUnusedWhilePending && desc.descriptorBindingSampledImageUpdateAfterBind &&
        desc.descriptorBindingStorageImageUpdateAfterBind && desc.descriptorBindingStorageBufferUpdateAfterBind &&
        desc.descriptorBindingUniformBufferUpdateAfterBind) {
        caps->flags |= PAL_DESCRIPTOR_INDEXING_FLAG_UPDATE_AFTER_BIND;
    }

    if (desc.shaderSampledImageArrayNonUniformIndexing && desc.shaderStorageImageArrayNonUniformIndexing &&
        desc.shaderStorageBufferArrayNonUniformIndexing && desc.shaderUniformBufferArrayNonUniformIndexing) {
        caps->flags |= PAL_DESCRIPTOR_INDEXING_FLAG_NON_UNIFORM_INDEXING;
    }

    caps->maxPerStageSampledImages = props.maxPerStageDescriptorUpdateAfterBindSampledImages;
    caps->maxPerSetSampledImages = props.maxDescriptorSetUpdateAfterBindSampledImages;
    caps->maxPerStageStorageImages = props.maxPerStageDescriptorUpdateAfterBindStorageImages;
    caps->maxPerSetStorageImages = props.maxDescriptorSetUpdateAfterBindStorageImages;

    caps->maxPerStageSamplers = props.maxPerStageDescriptorUpdateAfterBindSamplers;
    caps->maxPerSetSamplers = props.maxDescriptorSetUpdateAfterBindSamplers;
    caps->maxPerStageStorageBuffers = props.maxPerStageDescriptorUpdateAfterBindStorageBuffers;
    caps->maxPerSetStorageBuffers = props.maxDescriptorSetUpdateAfterBindStorageBuffers;

    caps->maxPerStageUniformBuffers = props.maxPerStageDescriptorUpdateAfterBindUniformBuffers;
    caps->maxPerSetUniformBuffers = props.maxDescriptorSetUpdateAfterBindUniformBuffers;

    uint32_t tmp = accProps.maxPerStageDescriptorUpdateAfterBindAccelerationStructures;
    uint32_t tmp2 = accProps.maxDescriptorSetUpdateAfterBindAccelerationStructures;
    caps->maxPerStageAccelerationStructure = tmp;
    caps->maxPerSetAccelerationStructure = tmp2;
}

#endif // PAL_HAS_VULKAN_BACKEND