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

#include "d3d12_helper.h"
#include "pal2/graphics/init.h"

#if PAL_HAS_D3D12_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalBool loadProcs(void)
{
    // clang-format off

    g_D3D12.createDevice = (PFN_D3D12_CREATE_DEVICE)palGetSymbol(
        g_D3D12.d3d12,
        "D3D12CreateDevice");

    g_D3D12.createDXGIFactory = (PFN_CreateDXGIFactory2)palGetSymbol(
        g_D3D12.dxgi,
        "CreateDXGIFactory2");

    g_D3D12.serializeVersionedRootSignature = (PFN_D3D12SerializeVersionedRootSignature)palGetSymbol(
        g_D3D12.d3d12,
        "D3D12SerializeVersionedRootSignature");

    if (!g_D3D12.createDevice || !g_D3D12.createDXGIFactory || !g_D3D12.serializeVersionedRootSignature) {
        return PAL_FALSE;
    }

    return PAL_TRUE;

    // clang-format on
}

static void reportInitError(
    const PalGraphicsDebugger* debugger,
    const char* message)
{
    if (debugger && debugger->callback) {
        debugger->callback(
            debugger->userData,
            PAL_DEBUG_MESSAGE_SEVERITY_ERROR,
            PAL_DEBUG_MESSAGE_TYPE_GENERAL,
            message);
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL initGraphicsD3D12(
    const PalGraphicsDebugger* debugger,
    const PalAllocator* allocator)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    memset(&g_D3D12, 0, sizeof(D3D12));
    g_D3D12.allocator = allocator;

    g_D3D12.d3d12 = palLoadLibrary("d3d12.dll");
    g_D3D12.dxgi = palLoadLibrary("dxgi.dll");
    if (!g_D3D12.d3d12 || !g_D3D12.dxgi) {
        reportInitError(debugger, "Failed to load D3D12");
        palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_D3D12, 0);
        goto cleanup;
    }

    if (!loadProcs()) {
        reportInitError(debugger, "Failed to load core D3D12 entry points");
        palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_D3D12, 0);
        goto cleanup;
    }

    UINT factoryFlags = 0;
    if (debugger && debugger->callback && debugger->disableDriverValidation) {
        g_D3D12.getDebugInterface = (PFN_D3D12_GET_DEBUG_INTERFACE)palGetSymbol(
            g_D3D12.d3d12,
            "D3D12GetDebugInterface");

        if (g_D3D12.getDebugInterface) {
            ID3D12Debug* debug = nullptr;
            HRESULT hr = g_D3D12.getDebugInterface(&g_IID_Debug, (void**)&debug);
            if (SUCCEEDED(hr) && debug) {
                debug->lpVtbl->EnableDebugLayer(debug);
                factoryFlags |= DXGI_CREATE_FACTORY_DEBUG;

                if (debugger->enableGPUValidation) {
                    ID3D12Debug1* debug1 = nullptr;
                    hr = debug->lpVtbl->QueryInterface(debug, &g_IID_Debug1, (void**)&debug1);
                    if (SUCCEEDED(hr) && debug1) {
                        debug1->lpVtbl->SetEnableSynchronizedCommandQueueValidation(debug1, TRUE);
                        debug1->lpVtbl->SetEnableGPUBasedValidation(debug1, TRUE);
                        debug1->lpVtbl->Release(debug1);
                    }
                }

                if (!debugger->denyGeneral) {
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_APPLICATION_DEFINED;
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_MISCELLANEOUS;
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_COMPILATION;
                }

                if (!debugger->denyValidation) {
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_INITIALIZATION;
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_SHADER;
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_RESOURCE_MANIPULATION;
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_EXECUTION;
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_STATE_CREATION;
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_STATE_GETTING;
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_STATE_SETTING;
                    g_D3D12.categories[g_D3D12.categoryCount++] = D3D12_MESSAGE_CATEGORY_CLEANUP;
                }

                if (!debugger->denyInfoSeverity) {
                    g_D3D12.severities[g_D3D12.severityCount++] = D3D12_MESSAGE_SEVERITY_INFO;
                    g_D3D12.severities[g_D3D12.severityCount++] = D3D12_MESSAGE_SEVERITY_MESSAGE;
                }

                if (!debugger->denyWarningSeverity) {
                    g_D3D12.severities[g_D3D12.severityCount++] = D3D12_MESSAGE_SEVERITY_WARNING;
                }

                if (!debugger->denyErrorSeverity) {
                    g_D3D12.severities[g_D3D12.severityCount++] = D3D12_MESSAGE_SEVERITY_ERROR;
                    g_D3D12.severities[g_D3D12.severityCount++] = D3D12_MESSAGE_SEVERITY_CORRUPTION;
                }

                g_D3D12.debugLayer = PAL_TRUE;
                g_D3D12.debugCallback = debugger->callback;
                g_D3D12.debugUserData = debugger->userData;

                debug->lpVtbl->Release(debug);
            }

            ID3D12DeviceRemovedExtendedDataSettings* dredSettings = nullptr;
            hr = g_D3D12.getDebugInterface(&g_IID_DREDSettings, (void**)&dredSettings);
            if (SUCCEEDED(hr) && dredSettings) {
                dredSettings->lpVtbl->SetAutoBreadcrumbsEnablement(dredSettings, D3D12_DRED_ENABLEMENT_FORCED_ON);
                dredSettings->lpVtbl->SetPageFaultEnablement(dredSettings, D3D12_DRED_ENABLEMENT_FORCED_ON);
                dredSettings->lpVtbl->Release(dredSettings);
            }
        }
    }

    HRESULT result = g_D3D12.createDXGIFactory(factoryFlags, &g_IID_Factory, (void**)&g_D3D12.factory);
    if (FAILED(result)) {
        reportInitError(debugger, "Failed to create DXGI Factory");
        palResult = palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_D3D12, 0);
        goto cleanup;
    }

    return PAL_RESULT_SUCCESS;

cleanup:
    if (g_D3D12.d3d12) {
        palFreeLibrary(g_D3D12.d3d12);
    }

    if (g_D3D12.dxgi) {
        palFreeLibrary(g_D3D12.dxgi);
    }

    memset(&g_D3D12, 0, sizeof(D3D12));
    return palResult;
}

void PAL_CALL shutdownGraphicsD3D12(void)
{
    if (g_D3D12.adapters) {
        for (uint32_t i = 0; i < g_D3D12.adapterCount; i++) {
            if (g_D3D12.adapters[i].tmpDevice) {
                g_D3D12.adapters[i].tmpDevice->lpVtbl->Release(g_D3D12.adapters[i].tmpDevice);
            }

            if (g_D3D12.adapters[i].handle) {
                g_D3D12.adapters[i].handle->lpVtbl->Release(g_D3D12.adapters[i].handle);
            }
        }
        palFree(g_D3D12.allocator, g_D3D12.adapters);
    }

    if (g_D3D12.factory) {
        g_D3D12.factory->lpVtbl->Release(g_D3D12.factory);
    }

    if (g_D3D12.d3d12) {
        palFreeLibrary(g_D3D12.d3d12);
    }

    if (g_D3D12.dxgi) {
        palFreeLibrary(g_D3D12.dxgi);
    }

    memset(&g_D3D12, 0, sizeof(D3D12));
}

#endif // PAL_HAS_D3D12_BACKEND