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

#include "pal2/graphics/sampler.h"
#include "platform.h"

PalResult PAL_CALL palCreateSampler(
    PalDevice* device,
    const PalSamplerCreateInfo* info,
    PalSampler** sampler)
{
    if (!device || !info || !sampler) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->minFilterMode >= PAL_FILTER_MODE_COUNT || info->magFilterMode >= PAL_FILTER_MODE_COUNT ||
        info->mipmapMode >= PAL_SAMPLER_MIPMAP_MODE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->addressModeU >= PAL_SAMPLER_ADDRESS_MODE_COUNT || info->addressModeV >= PAL_SAMPLER_ADDRESS_MODE_COUNT ||
        info->addressModeW >= PAL_SAMPLER_ADDRESS_MODE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->compareOp >= PAL_COMPARE_OP_COUNT || info->borderColor >= PAL_BORDER_COLOR_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalSampler* backendSampler = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    result = device->backend->vtbl1->createSampler(device, info, &backendSampler);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendSampler->backend = device->backend;
    *sampler = backendSampler;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroySampler(PalSampler* sampler)
{
    if (!sampler) {
        return;
    }

    sampler->backend->vtbl1->destroySampler(sampler);
}

void PAL_CALL palQuerySamplerAnisotropyCapabilities(
    PalDevice* device,
    PalSamplerAnisotropyCapabilities* caps)
{
    ASSERT(device != nullptr, "device parameter is nullptr");
    ASSERT(caps != nullptr, "caps parameter is nullptr");

    device->backend->vtbl1->querySamplerAnisotropyCapabilities(device, caps);
}