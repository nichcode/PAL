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
#include "pal2/graphics/sampler.h"

#include "debug_helper.h"
#include "pal2/graphics/sampler.h"

PalResult PAL_CALL createSamplerDebug(
    PalDevice* device,
    const PalSamplerCreateInfo* info,
    PalSampler** sampler)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;

    if (info->minLod > info->maxLod) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_SAMPLER_INVALID_LOD_RANGE, (double)info->minLod, (double)info->maxLod);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (info->enableAnisotropy) {
        if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY)) {
            LOG_VALIDATION_ERROR(DEBUG_VUID_CREATE_SAMPLER_ANISOTROPY_FEATURE_REQUIRED, (void*)device);
            return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
        }

        PalSamplerAnisotropyCapabilities caps = {0};
        deviceDebug->base->backend->vtbl1->querySamplerAnisotropyCapabilities(deviceDebug->base, &caps);
        if (info->maxAnisotropy < 1.0f || info->maxAnisotropy > (float)caps.maxAnisotropy) {
            LOG_VALIDATION_ERROR(
                DEBUG_VUID_CREATE_SAMPLER_MAX_ANISOTROPY_EXCEEDED,
                (double)info->maxAnisotropy,
                caps.maxAnisotropy);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    SamplerDebug* samplerDebug = palAllocate(g_Debug.allocator, sizeof(SamplerDebug), 0);
    if (!samplerDebug) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalSampler* baseSampler = nullptr;
    PalResult result = deviceDebug->base->backend->vtbl1->createSampler(deviceDebug->base, info, &baseSampler);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, samplerDebug);
        return result;
    }

    samplerDebug->backend = &g_DebugBackend;
    samplerDebug->adapter = deviceDebug->adapter;
    samplerDebug->base = baseSampler;
    samplerDebug->device = deviceDebug;

    deviceDebug->unfreedChildCount++;
    g_Debug.unfreedObjectCount++;
    *sampler = (PalSampler*)samplerDebug;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySamplerDebug(PalSampler* sampler)
{
    SamplerDebug* samplerDebug = (SamplerDebug*)sampler;
    DeviceDebug* deviceDebug = samplerDebug->device;

    deviceDebug->base->backend->vtbl1->destroySampler(samplerDebug->base);
    deviceDebug->unfreedChildCount--;
    g_Debug.unfreedObjectCount--;
    palFree(g_Debug.allocator, samplerDebug);
}

void PAL_CALL querySamplerAnisotropyCapabilitiesDebug(
    PalDevice* device,
    PalSamplerAnisotropyCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    if (!(deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY)) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_QUERY_SAMPLER_ANISOTROPY_FEATURE_REQUIRED, (void*)device);
        return;
    }

    deviceDebug->base->backend->vtbl1->querySamplerAnisotropyCapabilities(deviceDebug->base, caps);
}
