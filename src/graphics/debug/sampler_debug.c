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
#include <string.h>

PalResult PAL_CALL createSamplerDebug(
    PalDevice* device,
    const PalSamplerCreateInfo* info,
    PalSampler** sampler)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_CREATE_SAMPLER_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)device);

    PalDevice* inner = deviceDebug->base.inner;

    if (info->enableAnisotropy == PAL_TRUE &&
        (deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_CREATE_SAMPLER_SAMPLER_ANISOTROPY_NOT_ENABLED,
            "\n  [device=%p]\n  [enableAnisotropy=PAL_TRUE]",
            (const void*)device);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    SamplerDebug* samplerDebug = palAllocate(g_Debug.allocator, sizeof(SamplerDebug), 0);
    if (!samplerDebug) {
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(samplerDebug, 0, sizeof(SamplerDebug));

    PalSampler* tmpSampler = nullptr;
    PalResult result = inner->backend->vtbl1->createSampler(inner, info, &tmpSampler);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(g_Debug.allocator, samplerDebug);
        LEAVE_DEBUG_OBJECT(deviceDebug);
        return result;
    }

    tmpSampler->backend = inner->backend;
    samplerDebug->base.backend = deviceDebug->base.backend;
    samplerDebug->base.device = deviceDebug;
    samplerDebug->base.inner = tmpSampler;
    samplerDebug->base.type = PAL_NATIVE_HANDLE_TYPE_SAMPLER;

    incrementCounter(&deviceDebug->childObjectCount);
    *sampler = (PalSampler*)samplerDebug;
    LEAVE_DEBUG_OBJECT(deviceDebug);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySamplerDebug(PalSampler* sampler)
{
    SamplerDebug* samplerDebug = (SamplerDebug*)sampler;
    PalSampler* inner = samplerDebug->base.inner;
    DeviceDebug* deviceDebug = samplerDebug->base.device;

    ENTER_DEBUG_OBJECT(
        deviceDebug,
        DEBUG_VUID_DESTROY_SAMPLER_DEVICE_CONCURRENT_ACCESS,
        "\n  [device=%p]",
        (const void*)deviceDebug);

    inner->backend->vtbl1->destroySampler(inner);
    decrementCounter(&deviceDebug->childObjectCount);
    palFree(g_Debug.allocator, samplerDebug);
    LEAVE_DEBUG_OBJECT(deviceDebug);
}

void PAL_CALL querySamplerAnisotropyCapabilitiesDebug(
    PalDevice* device,
    PalSamplerAnisotropyCapabilities* caps)
{
    DeviceDebug* deviceDebug = (DeviceDebug*)device;
    PalDevice* inner = deviceDebug->base.inner;

    if ((deviceDebug->enabledFeatures & PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_QUERY_SAMPLER_ANISOTROPY_CAPABILITIES_SAMPLER_ANISOTROPY_NOT_ENABLED,
            "\n  [device=%p]",
            (const void*)device);
        return;
    }

    inner->backend->vtbl1->querySamplerAnisotropyCapabilities(inner, caps);
}