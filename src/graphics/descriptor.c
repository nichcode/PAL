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
#include "platform.h"

PalResult PAL_CALL palCreateDescriptorSetLayout(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** layout)
{
    if (!device || !info || !layout) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->bindingCount > 0 && !info->bindings) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    for (uint32_t i = 0; i < info->bindingCount; i++) {
        if (info->bindings[i].descriptorType >= PAL_DESCRIPTOR_TYPE_COUNT) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalDescriptorSetLayout* backendLayout = nullptr;
    result = device->backend->vtbl1->createDescriptorSetLayout(device, info, &backendLayout);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendLayout->backend = device->backend;
    *layout = backendLayout;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyDescriptorSetLayout(PalDescriptorSetLayout* layout)
{
    if (!layout) {
        return;
    }

    layout->backend->vtbl1->destroyDescriptorSetLayout(layout);
}

PalResult PAL_CALL palCreateDescriptorPool(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** pool)
{
    if (!device || !info || !pool) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->maxDescriptorSets == 0 || info->bindingSizeCount == 0 || !info->bindingSizes) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    for (uint32_t i = 0; i < info->bindingSizeCount; i++) {
        if (info->bindingSizes[i].bindingCount == 0 ||
            info->bindingSizes[i].descriptorType >= PAL_DESCRIPTOR_TYPE_COUNT) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalDescriptorPool* backendPool = nullptr;
    result = device->backend->vtbl1->createDescriptorPool(device, info, &backendPool);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendPool->backend = device->backend;
    *pool = backendPool;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyDescriptorPool(PalDescriptorPool* pool)
{
    if (!pool) {
        return;
    }

    pool->backend->vtbl1->destroyDescriptorPool(pool);
}

PalResult PAL_CALL palResetDescriptorPool(PalDescriptorPool* pool)
{
    if (!pool) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return pool->backend->vtbl1->resetDescriptorPool(pool);
}

PalResult PAL_CALL palAllocateDescriptorSet(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** set)
{
    if (!device || !pool || !layout || !set) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalDescriptorSet* backendSet = nullptr;
    result = device->backend->vtbl1->allocateDescriptorSet(device, pool, layout, &backendSet);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendSet->backend = device->backend;
    *set = backendSet;

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL palUpdateDescriptorSet(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos)
{
    if (!device || (!infos && count > 0)) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (count == 0) {
        return PAL_RESULT_SUCCESS;
    }

    for (uint32_t i = 0; i < count; i++) {
        if (!infos[i].descriptorSet || infos[i].descriptorType >= PAL_DESCRIPTOR_TYPE_COUNT) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    return device->backend->vtbl1->updateDescriptorSet(device, count, infos);
}

void PAL_CALL palQueryDescriptorIndexingCapabilities(
    PalDevice* device,
    PalDescriptorIndexingCapabilities* caps)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(caps != nullptr, "caps parameter is nullptr");

    device->backend->vtbl1->queryDescriptorIndexingCapabilities(device, caps);
}