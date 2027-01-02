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

#include "backend_graphics.h"
#include "pal2/graphics/adapter.h"

extern const GraphicsBackend g_DebugBackend;

typedef struct GraphicsHandleBase {
    const GraphicsBackend* backend;
} GraphicsHandleBase;

PalResult PAL_CALL palEnumerateAdapters(
    uint32_t* count,
    PalAdapter** adapters)
{
    if (!g_GraphicsInitialized) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!count || (adapters && *count == 0)) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (g_HasDebugBackend && !adapters) {
        g_DebugBackend.vtbl1->enumerateAdapters(count, nullptr);
    }

    uint32_t backendCount = 0;
    const GraphicsBackend* backends = graphicsGetActiveBackends(&backendCount);
    if (backendCount == 0) {
        *count = 0;
        return PAL_RESULT_SUCCESS;
    }

    if (!adapters) {
        uint32_t adapterCount = 0;
        for (uint32_t i = 0; i < backendCount; i++) {
            const GraphicsBackend* backend = &backends[i];
            uint32_t backendAdapterCount = 0;
            PalResult result = backend->vtbl1->enumerateAdapters(&backendAdapterCount, nullptr);
            if (result == PAL_RESULT_SUCCESS) {
                adapterCount += backendAdapterCount;
            }
        }

        *count = adapterCount;
        return PAL_RESULT_SUCCESS;
    }

    uint32_t maxCount = *count;
    uint32_t offset = 0;
    for (uint32_t i = 0; i < backendCount && offset < maxCount; i++) {
        const GraphicsBackend* backend = &backends[i];
        uint32_t backendAdapterCount = 0;
        PalResult result = backend->vtbl1->enumerateAdapters(&backendAdapterCount, nullptr);
        if (result != PAL_RESULT_SUCCESS || backendAdapterCount == 0) {
            continue;
        }

        uint32_t remaining = maxCount - offset;
        if (backendAdapterCount > remaining) {
            backendAdapterCount = remaining;
        }

        PalAdapter** dstAdapters = &adapters[offset];
        result = backend->vtbl1->enumerateAdapters(&backendAdapterCount, dstAdapters);
        if (result == PAL_RESULT_SUCCESS) {
            for (uint32_t j = 0; j < backendAdapterCount; j++) {
                dstAdapters[j]->backend = backend;
            }
            offset += backendAdapterCount;
        }
    }

    *count = offset;
    if (g_HasDebugBackend && adapters) {
        return g_DebugBackend.vtbl1->enumerateAdapters(count, adapters);
    }

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palGetAdapterInfo(
    PalAdapter* adapter,
    PalAdapterInfo* info)
{
    adapter->backend->vtbl1->getAdapterInfo(adapter, info);
}

void PAL_CALL palGetAdapterCapabilities(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps)
{
    adapter->backend->vtbl1->getAdapterCapabilities(adapter, caps);
}

PalAdapterFeatures PAL_CALL palGetAdapterFeatures(PalAdapter* adapter)
{
    if (!adapter) {
        return 0;
    }

    return adapter->backend->vtbl1->getAdapterFeatures(adapter);
}

uint32_t PAL_CALL palGetHighestSupportedShaderTarget(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat)
{
    if (!adapter) {
        return 0;
    }

    return adapter->backend->vtbl1->getHighestSupportedShaderTarget(adapter, shaderFormat);
}

uint32_t PAL_CALL palGetNativeHandleCapabilities(PalAdapter* adapter)
{
    if (!adapter || !adapter->backend->vtbl3 || !adapter->backend->vtbl3->getNativeHandleCapabilities) {
        return 0;
    }

    return adapter->backend->vtbl3->getNativeHandleCapabilities(adapter);
}

PalResult PAL_CALL palGetNativeHandle(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle)
{
    if (!handle || !nativeHandle || type >= PAL_NATIVE_HANDLE_TYPE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    const GraphicsBackend* backend = ((const GraphicsHandleBase*)handle)->backend;
    if (!backend->vtbl3 || !backend->vtbl3->getNativeHandle) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    return backend->vtbl3->getNativeHandle(type, handle, nativeHandle);
}