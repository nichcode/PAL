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
#include "pal2/graphics/adapter.h"
#include <string.h>

PalResult PAL_CALL enumerateAdaptersDebug(
    uint32_t* count,
    PalAdapter** adapters)
{
    CHECK_MAIN_THREAD(DEBUG_VUID_ENUMERATE_ADAPTERS_NOT_MAIN_THREAD, "");

    if (!adapters) {
        return PAL_RESULT_SUCCESS;
    }

    if (g_Debug.adapters) {
        palFree(g_Debug.allocator, g_Debug.adapters);
        g_Debug.adapters = nullptr;
    }

    g_Debug.adapters = palAllocate(g_Debug.allocator, sizeof(AdapterDebug) * (*count), 0);
    if (!g_Debug.adapters) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }

    memset(g_Debug.adapters, 0, sizeof(AdapterDebug) * (*count));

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

        adapterDebug->base.backend = &g_DebugBackend;
        adapterDebug->base.device = nullptr;
        adapterDebug->base.inner = adapter;
        adapterDebug->base.type = PAL_NATIVE_HANDLE_TYPE_ADAPTER;

        adapters[i] = (PalAdapter*)adapterDebug;
    }

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL getAdapterInfoDebug(
    PalAdapter* adapter,
    PalAdapterInfo* info)
{
    if (!adapter || !info) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_ADAPTER_INFO_INVALID_ARGUMENT,
            "[adapter=%p]\n  [info=%p]",
            (const void*)adapter,
            (const void*)info);
        return;
    }

    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    *info = adapterDebug->info;
}

void PAL_CALL getAdapterCapabilitiesDebug(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps)
{
    if (!adapter || !caps) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_ADAPTER_CAPABILITIES_INVALID_ARGUMENT,
            "[adapter=%p]\n  [caps=%p]",
            (const void*)adapter,
            (const void*)caps);
        return;
    }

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
    if (shaderFormat == 0 || (shaderFormat & (shaderFormat - 1)) != 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_HIGHEST_SUPPORTED_SHADER_TARGET_SHADER_FORMAT_MULTIPLE_BITS,
            "[adapter=%p]\n  [shaderFormat=0x%x]",
            (const void*)adapter,
            shaderFormat);
        return 0;
    }

    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    PalAdapter* inner = adapterDebug->base.inner;
    return inner->backend->vtbl1->getHighestSupportedShaderTarget(inner, shaderFormat);
}

uint32_t PAL_CALL getNativeHandleCapabilitiesDebug(PalAdapter* adapter)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;

    if (adapterDebug->info.vtableVersion < PAL_GRAPHICS_BACKEND_VTABLE_VERSION_3) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_NATIVE_HANDLE_CAPABILITIES_VTABLE_VERSION_UNSUPPORTED,
            "[adapter=%p]\n  [vtableVersion=%u]",
            (const void*)adapter,
            adapterDebug->info.vtableVersion);
        return 0;
    }

    return adapterDebug->nativeHandleCaps;
}

PalResult PAL_CALL getNativeHandleDebug(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle)
{
    const ObjectDebug* base = (const ObjectDebug*)handle;
    const GraphicsBackend* backend = nullptr;
    uint64_t nativeHandleCaps = 0;
    uint32_t vtableVersion = 0;

    if (type == PAL_NATIVE_HANDLE_TYPE_ADAPTER) {
        const AdapterDebug* adapter = (const AdapterDebug*)handle;
        nativeHandleCaps = adapter->nativeHandleCaps;
        vtableVersion = adapter->info.vtableVersion;
        backend = adapter->base.inner->backend;
    } else {
        nativeHandleCaps = base->base.device->adapter->nativeHandleCaps;
        vtableVersion = base->base.device->adapter->info.vtableVersion;
        backend = base->base.backend;
    }

    if (vtableVersion < PAL_GRAPHICS_BACKEND_VTABLE_VERSION_3) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_NATIVE_HANDLE_VTABLE_VERSION_UNSUPPORTED,
            "[handle=%p]\n  [vtableVersion=%u]",
            handle,
            vtableVersion);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if ((nativeHandleCaps & (1ULL << type)) == 0) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_NATIVE_HANDLE_NATIVE_HANDLE_TYPE_UNSUPPORTED,
            "[handle=%p]\n  [type=%u]",
            handle,
            type);
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (base->base.type != type) {
        DEBUG_LOG_ERROR(
            DEBUG_VUID_GET_NATIVE_HANDLE_NATIVE_HANDLE_MISMATCH,
            "[handle=%p]\n  [expectedType=%u]\n  [actualType=%u]",
            handle,
            type,
            base->base.type);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return backend->vtbl3->getNativeHandle(type, base->base.inner, nativeHandle);
}