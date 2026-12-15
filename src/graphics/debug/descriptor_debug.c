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

PalResult PAL_CALL createDescriptorSetLayoutDebug(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** layout)
{
    (void)device;
    (void)info;
    (void)layout;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorSetLayoutDebug(PalDescriptorSetLayout* layout)
{
    (void)layout;
}

PalResult PAL_CALL createDescriptorPoolDebug(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** pool)
{
    (void)device;
    (void)info;
    (void)pool;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorPoolDebug(PalDescriptorPool* pool)
{
    (void)pool;
}

PalResult PAL_CALL resetDescriptorPoolDebug(PalDescriptorPool* pool)
{
    (void)pool;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL allocateDescriptorSetDebug(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** set)
{
    (void)device;
    (void)pool;
    (void)layout;
    (void)set;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL updateDescriptorSetDebug(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos)
{
    (void)device;
    (void)count;
    (void)infos;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL queryDescriptorIndexingCapabilitiesDebug(
    PalDevice* device,
    PalDescriptorIndexingCapabilities* caps)
{
    (void)device;
    (void)caps;
}