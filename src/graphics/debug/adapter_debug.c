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

typedef struct DebugHandleBase {
    const GraphicsBackend* backend;
    AdapterDebug* adapter;
    void* base; // base handle
} DebugHandleBase;

PalResult PAL_CALL enumerateAdaptersDebug(
    uint32_t* count,
    PalAdapter** adapters)
{
    if (g_Debug.adapters) {
        palFree(g_Debug.allocator, g_Debug.adapters);
        g_Debug.adapters = nullptr;
    }

    g_Debug.adapters = palAllocate(g_Debug.allocator, sizeof(AdapterDebug) * (*count), 0);
    if (!g_Debug.adapters) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    for (uint32_t i = 0; i < *count; i++) {
        AdapterDebug* adapterDebug = &g_Debug.adapters[i];
        PalAdapter* adapter = adapters[i];

        adapterDebug->features = adapter->backend->vtbl1->getAdapterFeatures(adapter);
        adapter->backend->vtbl1->getAdapterInfo(adapter, &adapterDebug->info);
        adapter->backend->vtbl1->getAdapterCapabilities(adapter, &adapterDebug->caps);

        if (adapter->backend->vtbl3) {
            adapterDebug->nativeHandleCaps = adapter->backend->vtbl3->getNativeHandleCapabilities(adapter);
        } else {
            adapterDebug->nativeHandleCaps = 0;
        }

        adapterDebug->backend = &g_DebugBackend;
        adapterDebug->base = adapter;
        adapters[i] = (PalAdapter*)adapterDebug;
    }

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL getAdapterInfoDebug(
    PalAdapter* adapter,
    PalAdapterInfo* info)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    *info = adapterDebug->info;
}

void PAL_CALL getAdapterCapabilitiesDebug(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    *caps = adapterDebug->caps;
}

PalAdapterFeatures PAL_CALL getAdapterFeaturesDebug(PalAdapter* adapter)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    return adapterDebug->features;
}

uint32_t PAL_CALL getHighestSupportedShaderTargetDebug(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    if (shaderFormat == 0 || (shaderFormat & (shaderFormat - 1)) != 0) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_GET_HIGHEST_SHADER_TARGET_MULTIPLE_BITS, (uint32_t)shaderFormat);
        return 0;
    }

    if ((adapterDebug->info.shaderFormats & shaderFormat) == 0) {
        LOG_VALIDATION_ERROR(
            DEBUG_VUID_GET_HIGHEST_SHADER_TARGET_UNSUPPORTED_FORMAT,
            (uint32_t)shaderFormat,
            (const void*)adapter);
        return 0;
    }

    return adapterDebug->base->backend->vtbl1->getHighestSupportedShaderTarget(adapterDebug->base, shaderFormat);
}

uint64_t PAL_CALL getNativeHandleCapabilitiesDebug(PalAdapter* adapter)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    return adapterDebug->nativeHandleCaps;
}

PalResult PAL_CALL getNativeHandleDebug(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle)
{
    uint64_t nativeHandleCaps = 0;
    const void* realHandle = nullptr;

    if (type == PAL_NATIVE_HANDLE_TYPE_ADAPTER) {
        const AdapterDebug* adapter = (const AdapterDebug*)handle;
        nativeHandleCaps = adapter->nativeHandleCaps;
        realHandle = adapter->base;
    } else {
        const DebugHandleBase* debugHandle = (const DebugHandleBase*)handle;
        nativeHandleCaps = debugHandle->adapter->nativeHandleCaps;
        realHandle = debugHandle->base;
    }

    if ((nativeHandleCaps & (1ULL << type)) == 0) {
        LOG_VALIDATION_ERROR(DEBUG_VUID_GET_NATIVE_HANDLE_TYPE_UNSUPPORTED, (uint32_t)type, handle);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    const GraphicsBackend* realBackend = *(const GraphicsBackend* const*)realHandle;
    return realBackend->vtbl3->getNativeHandle(type, realHandle, nativeHandle);
}
