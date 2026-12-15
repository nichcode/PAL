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
#include "pal2/graphics/adapter.h"

#if PAL_HAS_D3D12_BACKEND

typedef struct ShaderModelEntryD3D12 {
    D3D_SHADER_MODEL model;
    uint32_t major;
    uint32_t minor;
} ShaderModelEntryD3D12;

// on older SDKs, D3D_FEATURE_LEVEL_12_2 is not defined
#ifndef D3D_FEATURE_LEVEL_12_2
#define D3D_FEATURE_LEVEL_12_2 0xc200
#endif // D3D_FEATURE_LEVEL_12_2

// From Agility SDK
#ifndef D3D_SHADER_MODEL_6_8
#define D3D_SHADER_MODEL_6_8 0x68
#endif // D3D_SHADER_MODEL_6_8

#ifndef D3D_SHADER_MODEL_6_9
#define D3D_SHADER_MODEL_6_9 0x69
#endif // D3D_SHADER_MODEL_6_9

#ifndef D3D_SHADER_MODEL_6_10
#define D3D_SHADER_MODEL_6_10 0x6a
#endif // D3D_SHADER_MODEL_6_10

PalResult PAL_CALL enumerateAdaptersD3D12(
    uint32_t* count,
    PalAdapter** adapters)
{
    if (!count) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (!g_D3D12.factory) {
        *count = 0;
        return PAL_RESULT_SUCCESS;
    }

    uint32_t adapterCount = 0;
    IDXGIAdapter* adapter = nullptr;
    IDXGIAdapter4* dxAdapters[32] = {0};
    ID3D12Device* devices[32] = {0};
    D3D_FEATURE_LEVEL deviceLevels[32] = {0};

    D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_12_2,
        D3D_FEATURE_LEVEL_12_1,
        D3D_FEATURE_LEVEL_12_0,
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0};

    if (adapters && g_D3D12.adapters) {
        for (uint32_t i = 0; i < g_D3D12.adapterCount; i++) {
            if (g_D3D12.adapters[i].tmpDevice) {
                g_D3D12.adapters[i].tmpDevice->lpVtbl->Release(g_D3D12.adapters[i].tmpDevice);
            }

            if (g_D3D12.adapters[i].handle) {
                g_D3D12.adapters[i].handle->lpVtbl->Release(g_D3D12.adapters[i].handle);
            }
        }
        palFree(g_D3D12.allocator, g_D3D12.adapters);
        g_D3D12.adapters = nullptr;
        g_D3D12.adapterCount = 0;
    }

    uint32_t enumIndex = 0;
    while (adapterCount < 32 &&
           SUCCEEDED(g_D3D12.factory->lpVtbl->EnumAdapters(g_D3D12.factory, enumIndex++, &adapter))) {

        IDXGIAdapter4* tmp = nullptr;
        if (FAILED(adapter->lpVtbl->QueryInterface(adapter, &g_IID_Adapter, (void**)&tmp))) {
            adapter->lpVtbl->Release(adapter);
            continue;
        }
        adapter->lpVtbl->Release(adapter);

        ID3D12Device* device = nullptr;
        D3D_FEATURE_LEVEL matchedLevel = 0;
        for (int i = 0; i < 5; i++) {
            HRESULT result = g_D3D12.createDevice((IUnknown*)tmp, levels[i], &g_IID_Device, (void**)&device);
            if (SUCCEEDED(result) && device) {
                matchedLevel = levels[i];
                break;
            }
        }

        if (!device) {
            tmp->lpVtbl->Release(tmp);
            continue;
        }

        if (adapters) {
            dxAdapters[adapterCount] = tmp;
            devices[adapterCount] = device;
            deviceLevels[adapterCount] = matchedLevel;

        } else {
            device->lpVtbl->Release(device);
            tmp->lpVtbl->Release(tmp);
        }

        adapterCount++;
    }

    if (adapters) {
        uint32_t writeCount = *count < adapterCount ? *count : adapterCount;
        if (writeCount > 0) {
            g_D3D12.adapters = palAllocate(g_D3D12.allocator, sizeof(AdapterD3D12) * writeCount, 0);
            if (!g_D3D12.adapters) {
                for (uint32_t i = 0; i < adapterCount; i++) {
                    devices[i]->lpVtbl->Release(devices[i]);
                    dxAdapters[i]->lpVtbl->Release(dxAdapters[i]);
                }
                return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            }

            for (uint32_t i = 0; i < writeCount; i++) {
                AdapterD3D12* tmp = &g_D3D12.adapters[i];
                tmp->handle = dxAdapters[i];
                tmp->tmpDevice = devices[i];
                tmp->level = deviceLevels[i];
                adapters[i] = (PalAdapter*)tmp;
            }
        }

        for (uint32_t i = writeCount; i < adapterCount; i++) {
            devices[i]->lpVtbl->Release(devices[i]);
            dxAdapters[i]->lpVtbl->Release(dxAdapters[i]);
        }

        g_D3D12.adapterCount = writeCount;
        *count = writeCount;
    } else {
        *count = adapterCount;
    }

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL getAdapterInfoD3D12(
    PalAdapter* adapter,
    PalAdapterInfo* info)
{
    memset(info, 0, sizeof(PalAdapterInfo));

    HRESULT result = S_OK;
    AdapterD3D12* adapterDx = (AdapterD3D12*)adapter;
    DXGI_ADAPTER_DESC3 desc = {0};
    D3D12_FEATURE_DATA_ARCHITECTURE1 arch = {0};
    ID3D12Device* device = adapterDx->tmpDevice;

    D3D12_FEATURE_DATA_SHADER_MODEL shaderModel = {0};
    shaderModel.HighestShaderModel = D3D_SHADER_MODEL_6_0;
    adapterDx->handle->lpVtbl->GetDesc3(adapterDx->handle, &desc);
    result = device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_SHADER_MODEL, &shaderModel, sizeof(shaderModel));

    info->shaderFormats = PAL_SHADER_FORMAT_DXBC;
    if (SUCCEEDED(result) && shaderModel.HighestShaderModel >= D3D_SHADER_MODEL_6_0) {
        info->shaderFormats |= PAL_SHADER_FORMAT_DXIL;
    }

    static const GUID iidIDXGIDevice = {0x54ec77fa, 0x1377, 0x44e6, {0x8c, 0x32, 0x88, 0xfd, 0x5f, 0x44, 0xc8, 0x4c}};
    LARGE_INTEGER driverVersion = {0};
    result = adapterDx->handle->lpVtbl->CheckInterfaceSupport(adapterDx->handle, &iidIDXGIDevice, &driverVersion);
    if (SUCCEEDED(result)) {
        info->driverVersion = (uint64_t)driverVersion.QuadPart;
    }

    info->vendorId = desc.VendorId;
    info->deviceId = desc.DeviceId;
    info->apiType = PAL_ADAPTER_API_TYPE_D3D12;
    info->sharedMemory = desc.SharedSystemMemory;
    info->vtableVersion = PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2;
    strcpy(info->backendName, "PAL D3D12");

    WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, info->name, PAL_ADAPTER_NAME_SIZE, nullptr, nullptr);
    info->name[PAL_ADAPTER_NAME_SIZE - 1] = '\0';

    device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_ARCHITECTURE1, &arch, sizeof(arch));
    if (desc.Flags & DXGI_ADAPTER_FLAG3_SOFTWARE) {
        info->type = PAL_ADAPTER_TYPE_CPU;
    } else if (arch.UMA) {
        info->type = PAL_ADAPTER_TYPE_INTEGRATED;
    } else {
        info->type = PAL_ADAPTER_TYPE_DISCRETE;
    }

    if (desc.DedicatedVideoMemory > 0) {
        info->vram = desc.DedicatedVideoMemory;
    } else if (desc.DedicatedSystemMemory > 0) {
        info->vram = desc.DedicatedSystemMemory;
    }
}

void PAL_CALL getAdapterCapabilitiesD3D12(
    PalAdapter* adapter,
    PalAdapterCapabilities* caps)
{
    AdapterD3D12* adapterDx = (AdapterD3D12*)adapter;
    PalViewportCapabilities* viewportCaps = &caps->viewportCaps;
    PalImageCapabilities* imageCaps = &caps->imageCaps;
    PalResourceCapabilities* resourceCaps = &caps->resourceCaps;
    PalComputeCapabilities* computeCaps = &caps->computeCaps;

    caps->maxComputeQueues = 2;
    caps->maxGraphicsQueues = 2;
    caps->maxCopyQueues = 2;

    caps->maxColorAttachments = D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT;
    caps->maxUniformBufferSize = D3D12_REQ_IMMEDIATE_CONSTANT_BUFFER_ELEMENT_COUNT * 16;
    caps->maxStorageBufferSize = 2147483648; // 2 GIB
    caps->maxPushConstantSize = 256;

    caps->maxVertexLayouts = 32;
    caps->maxVertexAttributes = 32;
    caps->maxTessellationPatchPoint = 32;

    viewportCaps->maxWidth = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    viewportCaps->maxHeight = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    viewportCaps->minBoundsRange = (float)D3D12_VIEWPORT_BOUNDS_MIN;
    viewportCaps->maxBoundsRange = (float)D3D12_VIEWPORT_BOUNDS_MAX;

    imageCaps->maxWidth = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    imageCaps->maxHeight = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
    imageCaps->maxDepth = D3D12_REQ_TEXTURE3D_U_V_OR_W_DIMENSION;
    imageCaps->maxArrayLayers = D3D12_REQ_TEXTURE2D_ARRAY_AXIS_DIMENSION;

    uint32_t a = imageCaps->maxWidth;
    uint32_t b = imageCaps->maxHeight;
    uint32_t c = imageCaps->maxDepth;

    uint32_t tmp = a > b ? a : b;
    uint32_t size = tmp > c ? tmp : c;
    uint32_t levels = 0;
    while (size > 0) {
        size = size / 2;
        levels++;
    }
    imageCaps->maxMipLevels = levels;

    getDescriptorTierLimitsD3D12(adapterDx->tmpDevice, resourceCaps, nullptr);
    resourceCaps->maxBoundSets = MAX_BOUND_DESCRIPTOR_SETS;

    computeCaps->maxWorkGroupInvocations = D3D12_CS_THREAD_GROUP_MAX_THREADS_PER_GROUP;
    computeCaps->maxWorkGroupCount[0] = D3D12_CS_DISPATCH_MAX_THREAD_GROUPS_PER_DIMENSION;
    computeCaps->maxWorkGroupCount[1] = D3D12_CS_DISPATCH_MAX_THREAD_GROUPS_PER_DIMENSION;
    computeCaps->maxWorkGroupCount[2] = D3D12_CS_DISPATCH_MAX_THREAD_GROUPS_PER_DIMENSION;
    computeCaps->maxWorkGroupSize[0] = D3D12_CS_THREAD_GROUP_MAX_X;
    computeCaps->maxWorkGroupSize[1] = D3D12_CS_THREAD_GROUP_MAX_Y;
    computeCaps->maxWorkGroupSize[2] = D3D12_CS_THREAD_GROUP_MAX_Z;
}

PalAdapterFeatures PAL_CALL getAdapterFeaturesD3D12(PalAdapter* adapter)
{
    AdapterD3D12* adapterDx = (AdapterD3D12*)adapter;
    PalAdapterFeatures features = 0;
    ID3D12Device* device = adapterDx->tmpDevice;

    D3D12_FEATURE_DATA_D3D12_OPTIONS options = {0};
    D3D12_FEATURE_DATA_D3D12_OPTIONS1 options1 = {0};
    D3D12_FEATURE_DATA_D3D12_OPTIONS3 options3 = {0};
    D3D12_FEATURE_DATA_D3D12_OPTIONS4 options4 = {0};
    D3D12_FEATURE_DATA_D3D12_OPTIONS5 options5 = {0};
    D3D12_FEATURE_DATA_D3D12_OPTIONS6 options6 = {0};
    D3D12_FEATURE_DATA_D3D12_OPTIONS7 options7 = {0};
    D3D12_FEATURE_DATA_SHADER_MODEL shaderModel = {0};

    device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options));
    device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_D3D12_OPTIONS1, &options1, sizeof(options1));
    device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_D3D12_OPTIONS3, &options3, sizeof(options3));
    device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_D3D12_OPTIONS4, &options4, sizeof(options4));
    device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_D3D12_OPTIONS5, &options5, sizeof(options5));
    device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_D3D12_OPTIONS6, &options6, sizeof(options6));
    device->lpVtbl->CheckFeatureSupport(device, D3D12_FEATURE_D3D12_OPTIONS7, &options7, sizeof(options7));

    shaderModel.HighestShaderModel = D3D_SHADER_MODEL_5_1;
    if (SUCCEEDED(device->lpVtbl->CheckFeatureSupport(
            device,
            D3D12_FEATURE_SHADER_MODEL,
            &shaderModel,
            sizeof(shaderModel))) &&
        shaderModel.HighestShaderModel >= D3D_SHADER_MODEL_5_1) {
        features |= PAL_ADAPTER_FEATURE_TESSELLATION_SHADER;
        features |= PAL_ADAPTER_FEATURE_SAMPLE_RATE_SHADING;
    }

    if (options.DoublePrecisionFloatShaderOps) {
        features |= PAL_ADAPTER_FEATURE_SHADER_FLOAT64;
    }

    if (options1.Int64ShaderOps) {
        features |= PAL_ADAPTER_FEATURE_SHADER_INT64;
    }

    if (options4.Native16BitShaderOpsSupported) {
        features |= PAL_ADAPTER_FEATURE_SHADER_FLOAT16;
        features |= PAL_ADAPTER_FEATURE_SHADER_INT16;
    }

    if (options3.ViewInstancingTier != D3D12_VIEW_INSTANCING_TIER_NOT_SUPPORTED) {
        features |= PAL_ADAPTER_FEATURE_MULTI_VIEW;
    }

    if (options5.RaytracingTier != D3D12_RAYTRACING_TIER_NOT_SUPPORTED) {
        features |= PAL_ADAPTER_FEATURE_RAY_TRACING;
        features |= PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING;
    }

    if (options5.RaytracingTier >= D3D12_RAYTRACING_TIER_1_1) {
        features |= PAL_ADAPTER_FEATURE_RAY_QUERY;
    }

    if (options6.VariableShadingRateTier != D3D12_VARIABLE_SHADING_RATE_TIER_NOT_SUPPORTED) {
        features |= PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE;
    }

    if (options6.VariableShadingRateTier >= D3D12_VARIABLE_SHADING_RATE_TIER_2) {
        features |= PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE_ATTACHMENT;
    }

    if (options7.MeshShaderTier != D3D12_MESH_SHADER_TIER_NOT_SUPPORTED) {
        features |= PAL_ADAPTER_FEATURE_MESH_SHADER;
        features |= PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH;
        features |= PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH_COUNT;
    }

    if (options.ResourceBindingTier != D3D12_RESOURCE_BINDING_TIER_1) {
        features |= PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING;
    }

    features |= PAL_ADAPTER_FEATURE_SAMPLER_ANISOTROPY;
    features |= PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE;
    features |= PAL_ADAPTER_FEATURE_MULTI_VIEWPORT;
    features |= PAL_ADAPTER_FEATURE_GEOMETRY_SHADER;
    features |= PAL_ADAPTER_FEATURE_SWAPCHAIN;
    features |= PAL_ADAPTER_FEATURE_FENCE_RESET;
    features |= PAL_ADAPTER_FEATURE_POLYGON_MODE_LINE;
    features |= PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS;
    features |= PAL_ADAPTER_FEATURE_INDIRECT_DRAW;
    features |= PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH;
    features |= PAL_ADAPTER_FEATURE_INDIRECT_DRAW_COUNT;
    features |= PAL_ADAPTER_FEATURE_IMAGE_VIEW_CUBE_ARRAY;
    features |= PAL_ADAPTER_FEATURE_NULL_DESCRIPTORS;

    if (adapterDx->level >= D3D_FEATURE_LEVEL_12_0) {
        features |= PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE;
    }

    return features;
}

uint32_t PAL_CALL getHighestSupportedShaderTargetD3D12(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat)
{
    if (shaderFormat != PAL_SHADER_FORMAT_DXIL && shaderFormat != PAL_SHADER_FORMAT_DXBC) {
        return 0;
    }

    if (shaderFormat == PAL_SHADER_FORMAT_DXBC) {
        return PAL_MAKE_SHADER_TARGET(5, 1);
    }

    AdapterD3D12* adapterDx = (AdapterD3D12*)adapter;
    D3D12_FEATURE_DATA_SHADER_MODEL shaderModel = {0};

    static const ShaderModelEntryD3D12 models[] = {
        {D3D_SHADER_MODEL_6_10, 6, 10},
        {D3D_SHADER_MODEL_6_9, 6, 9},
        {D3D_SHADER_MODEL_6_8, 6, 8},
        {D3D_SHADER_MODEL_6_7, 6, 7},
        {D3D_SHADER_MODEL_6_6, 6, 6},
        {D3D_SHADER_MODEL_6_5, 6, 5},
        {D3D_SHADER_MODEL_6_4, 6, 4},
        {D3D_SHADER_MODEL_6_3, 6, 3},
        {D3D_SHADER_MODEL_6_2, 6, 2},
        {D3D_SHADER_MODEL_6_1, 6, 1},
        {D3D_SHADER_MODEL_6_0, 6, 0},
    };

    for (size_t i = 0; i < sizeof(models) / sizeof(models[0]); i++) {
        shaderModel.HighestShaderModel = models[i].model;
        HRESULT result = adapterDx->tmpDevice->lpVtbl->CheckFeatureSupport(
            adapterDx->tmpDevice,
            D3D12_FEATURE_SHADER_MODEL,
            &shaderModel,
            sizeof(shaderModel));

        if (SUCCEEDED(result) && shaderModel.HighestShaderModel >= models[i].model) {
            return PAL_MAKE_SHADER_TARGET(models[i].major, models[i].minor);
        }
    }

    return 0;
}

uint64_t PAL_CALL getNativeHandleCapabilitiesD3D12(PalAdapter* adapter)
{
    (void)adapter;

    uint64_t supportedMask = (1ULL << PAL_NATIVE_HANDLE_TYPE_ADAPTER);

    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_DEVICE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_QUEUE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_COMMAND_BUFFER);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_BUFFER);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_IMAGE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_PIPELINE);

    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_PIPELINE_LAYOUT);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_FENCE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_SEMAPHORE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_SURFACE);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_SWAPCHAIN);
    supportedMask |= (1ULL << PAL_NATIVE_HANDLE_TYPE_MEMORY);

    return supportedMask;
}

PalResult PAL_CALL getNativeHandleD3D12(
    PalNativeHandleType type,
    const void* handle,
    PalNativeHandle* nativeHandle)
{
    switch (type) {
    case PAL_NATIVE_HANDLE_TYPE_ADAPTER: {
        const AdapterD3D12* adapter = (const AdapterD3D12*)handle;
        *nativeHandle = (uint64_t)(uintptr_t)adapter->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_DEVICE: {
        const DeviceD3D12* device = (const DeviceD3D12*)handle;
        *nativeHandle = (uint64_t)(uintptr_t)device->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_QUEUE: {
        const QueueD3D12* queue = (const QueueD3D12*)handle;
        *nativeHandle = (uint64_t)(uintptr_t)queue->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_COMMAND_BUFFER: {
        const CommandBufferD3D12* cmd = (const CommandBufferD3D12*)handle;
        *nativeHandle = (uint64_t)(uintptr_t)cmd->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_BUFFER: {
        const BufferD3D12* buffer = (const BufferD3D12*)handle;
        *nativeHandle = (uint64_t)buffer->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_IMAGE: {
        const ImageD3D12* image = (const ImageD3D12*)handle;
        *nativeHandle = (uint64_t)image->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_PIPELINE: {
        const PipelineD3D12* pipeline = (const PipelineD3D12*)handle;
        *nativeHandle = (uint64_t)pipeline->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_PIPELINE_LAYOUT: {
        const PipelineLayoutD3D12* layout = (const PipelineLayoutD3D12*)handle;
        *nativeHandle = (uint64_t)layout->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_FENCE: {
        const FenceD3D12* fence = (const FenceD3D12*)handle;
        *nativeHandle = (uint64_t)fence->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_SEMAPHORE: {
        const SemaphoreD3D12* semaphore = (const SemaphoreD3D12*)handle;
        *nativeHandle = (uint64_t)semaphore->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_SURFACE: {
        const SurfaceD3D12* surface = (const SurfaceD3D12*)handle;
        *nativeHandle = (uint64_t)surface->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_SWAPCHAIN: {
        const SwapchainD3D12* swapchain = (const SwapchainD3D12*)handle;
        *nativeHandle = (uint64_t)swapchain->handle;
        break;
    }

    case PAL_NATIVE_HANDLE_TYPE_MEMORY: {
        const MemoryD3D12* memory = (const MemoryD3D12*)handle;
        *nativeHandle = (uint64_t)memory->handle;
        break;
    }

    default: {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_VULKAN, 0);
    }
    }

    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_D3D12_BACKEND