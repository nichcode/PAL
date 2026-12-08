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
#include "pal2/graphics/device.h"

#if PAL_HAS_D3D12_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static PalResult setupDebugInfoQueue(DeviceD3D12* deviceDx)
{
    if (!g_D3D12.debugLayer) {
        return PAL_RESULT_SUCCESS;
    }

    HRESULT result = deviceDx->handle->lpVtbl->QueryInterface(
        deviceDx->handle,
        &g_IID_InfoQueue,
        (void**)&deviceDx->infoQueue);

    if (FAILED(result)) {
        return PAL_RESULT_SUCCESS;
    }

    deviceDx->scratchBuffer = palAllocate(g_D3D12.allocator, 16384, 0);
    if (!deviceDx->scratchBuffer) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    D3D12_MESSAGE_ID denyIDs[] = {
        D3D12_MESSAGE_ID_MAP_INVALID_NULLRANGE,
    };

    deviceDx->infoQueue->lpVtbl->SetBreakOnSeverity(deviceDx->infoQueue, D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
    deviceDx->infoQueue->lpVtbl->SetBreakOnSeverity(deviceDx->infoQueue, D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);

    D3D12_INFO_QUEUE_FILTER filter = {0};
    filter.AllowList.NumSeverities = g_D3D12.severityCount;
    filter.AllowList.pSeverityList = g_D3D12.severities;
    filter.AllowList.NumCategories = g_D3D12.categoryCount;
    filter.AllowList.pCategoryList = g_D3D12.categories;
    filter.DenyList.NumIDs = sizeof(denyIDs) / sizeof(D3D12_MESSAGE_ID);
    filter.DenyList.pIDList = denyIDs;
    deviceDx->infoQueue->lpVtbl->PushStorageFilter(deviceDx->infoQueue, &filter);

    return PAL_RESULT_SUCCESS;
}

static PalResult createSingleCommandSignature(
    ID3D12Device5* device,
    D3D12_INDIRECT_ARGUMENT_TYPE type,
    UINT byteStride,
    ID3D12CommandSignature** outSignature)
{
    D3D12_INDIRECT_ARGUMENT_DESC argumentDesc = {0};
    argumentDesc.Type = type;

    D3D12_COMMAND_SIGNATURE_DESC signatureDesc = {0};
    signatureDesc.ByteStride = byteStride;
    signatureDesc.NumArgumentDescs = 1;
    signatureDesc.pArgumentDescs = &argumentDesc;

    HRESULT result = device->lpVtbl->CreateCommandSignature(
        device,
        &signatureDesc,
        nullptr,
        &g_IID_CommandSignature,
        (void**)outSignature);

    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    return PAL_RESULT_SUCCESS;
}

static PalResult createCommandSignatures(
    DeviceD3D12* deviceDx,
    PalAdapterFeatures features)
{
    PalResult palResult = PAL_RESULT_SUCCESS;

    if (features & PAL_ADAPTER_FEATURE_INDIRECT_DRAW_MESH) {
        palResult = createSingleCommandSignature(
            deviceDx->handle,
            D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH,
            sizeof(D3D12_DISPATCH_MESH_ARGUMENTS),
            &deviceDx->meshSignature);

        if (palResult != PAL_RESULT_SUCCESS) {
            return palResult;
        }
    }

    if (features & PAL_ADAPTER_FEATURE_RAY_TRACING) {
        palResult = createSingleCommandSignature(
            deviceDx->handle,
            D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_RAYS,
            sizeof(D3D12_DISPATCH_RAYS_DESC),
            &deviceDx->raySignature);

        if (palResult != PAL_RESULT_SUCCESS) {
            return palResult;
        }
    }

    if (features & PAL_ADAPTER_FEATURE_INDIRECT_DRAW) {
        palResult = createSingleCommandSignature(
            deviceDx->handle,
            D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED,
            sizeof(D3D12_DRAW_INDEXED_ARGUMENTS),
            &deviceDx->drawIndexedSignature);

        if (palResult != PAL_RESULT_SUCCESS) {
            return palResult;
        }

        palResult = createSingleCommandSignature(
            deviceDx->handle,
            D3D12_INDIRECT_ARGUMENT_TYPE_DRAW,
            sizeof(D3D12_DRAW_ARGUMENTS),
            &deviceDx->drawSignature);

        if (palResult != PAL_RESULT_SUCCESS) {
            return palResult;
        }
    }

    if (features & PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH) {
        palResult = createSingleCommandSignature(
            deviceDx->handle,
            D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH,
            sizeof(D3D12_DISPATCH_ARGUMENTS),
            &deviceDx->dispatchSignature);

        if (palResult != PAL_RESULT_SUCCESS) {
            return palResult;
        }
    }

    return PAL_RESULT_SUCCESS;
}

static PalResult initDescriptorAllocator(
    ID3D12Device5* device,
    void* allocator,
    D3D12_DESCRIPTOR_HEAP_TYPE type,
    UINT numDescriptors)
{
    uint32_t* incrementSize = nullptr;
    uint32_t* freeTop = nullptr;
    uint64_t* baseOffset = nullptr;
    ID3D12DescriptorHeap** heap = nullptr;
    uint32_t* freeList = nullptr;

    if (type == D3D12_DESCRIPTOR_HEAP_TYPE_RTV) {
        RTVHeapAllocator* rtv = (RTVHeapAllocator*)allocator;
        incrementSize = &rtv->incrementSize;
        freeTop = &rtv->freeTop;
        baseOffset = &rtv->baseOffset;
        heap = &rtv->heap;
        freeList = rtv->freeList;

    } else {
        DSVHeapAllocator* dsv = (DSVHeapAllocator*)allocator;
        incrementSize = &dsv->incrementSize;
        freeTop = &dsv->freeTop;
        baseOffset = &dsv->baseOffset;
        heap = &dsv->heap;
        freeList = dsv->freeList;
    }

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {0};
    heapDesc.Type = type;
    heapDesc.NumDescriptors = numDescriptors;

    HRESULT result = device->lpVtbl->CreateDescriptorHeap(device, &heapDesc, &g_IID_DescriptorHeap, (void**)heap);

    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    for (UINT i = 0; i < numDescriptors; i++) {
        freeList[i] = i + 1;
    }

    *freeTop = 0;
    *incrementSize = device->lpVtbl->GetDescriptorHandleIncrementSize(device, type);

    D3D12_CPU_DESCRIPTOR_HANDLE tmp;
    D3D12_CPU_DESCRIPTOR_HANDLE start = *(*heap)->lpVtbl->GetCPUDescriptorHandleForHeapStart(*heap, &tmp);
    *baseOffset = start.ptr;

    return PAL_RESULT_SUCCESS;
}

static void initDeviceLimits(
    DeviceD3D12* deviceDx,
    PalAdapterFeatures features)
{
    DeviceLimits* limits = &deviceDx->limits;

    limits->freeComputeQueues = 2;
    limits->freeGraphicsQueues = 2;
    limits->freeCopyQueues = 2;
    limits->maxVertexLayouts = 30;
    limits->maxVertexAttributes = 30;

    limits->maxAnisotropy = 16;
    limits->maxPushConstantSize = 256;
    limits->maxTessellationPatchPoint = 32;
    limits->maxBoundDescriptorSets = MAX_BOUND_DESCRIPTOR_SETS;

    if (features & PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING) {
        limits->maxDescriptorSampledImages = 4096;
        limits->maxDescriptorStorageImages = 1024;
        limits->maxDescriptorSamplers = 512;
        limits->maxDescriptorStorageBuffers = 2048;
        limits->maxDescriptorUniformBuffers = 256;

    } else {
        limits->maxDescriptorSampledImages = 1024;
        limits->maxDescriptorStorageImages = 512;
        limits->maxDescriptorSamplers = 256;
        limits->maxDescriptorStorageBuffers = 512;
        limits->maxDescriptorUniformBuffers = 256;
    }

    if (features & PAL_ADAPTER_FEATURE_RAY_TRACING) {
        limits->maxRecursionDepth = 31;
        limits->maxHitAttributeSize = 32;
        limits->maxPayloadSize = 64;
        limits->maxDispatchInvocations = 16000000;
        limits->maxDescriptorAccelerationStructures = 4;
    }

    if (features & PAL_ADAPTER_FEATURE_FENCE_RESET) {
        deviceDx->canFenceReset = PAL_TRUE;
    }
}

static void destroyDeviceResources(DeviceD3D12* deviceDx)
{
    if (deviceDx->meshSignature) {
        deviceDx->meshSignature->lpVtbl->Release(deviceDx->meshSignature);
    }

    if (deviceDx->raySignature) {
        deviceDx->raySignature->lpVtbl->Release(deviceDx->raySignature);
    }

    if (deviceDx->dispatchSignature) {
        deviceDx->dispatchSignature->lpVtbl->Release(deviceDx->dispatchSignature);
    }

    if (deviceDx->drawIndexedSignature) {
        deviceDx->drawIndexedSignature->lpVtbl->Release(deviceDx->drawIndexedSignature);
    }

    if (deviceDx->drawSignature) {
        deviceDx->drawSignature->lpVtbl->Release(deviceDx->drawSignature);
    }

    if (deviceDx->rtvAllocator.heap) {
        deviceDx->rtvAllocator.heap->lpVtbl->Release(deviceDx->rtvAllocator.heap);
    }

    if (deviceDx->dsvAllocator.heap) {
        deviceDx->dsvAllocator.heap->lpVtbl->Release(deviceDx->dsvAllocator.heap);
    }

    if (deviceDx->queue) {
        deviceDx->queue->lpVtbl->Release(deviceDx->queue);
    }

    if (deviceDx->scratchBuffer) {
        palFree(g_D3D12.allocator, deviceDx->scratchBuffer);
    }

    if (deviceDx->infoQueue) {
        deviceDx->infoQueue->lpVtbl->Release(deviceDx->infoQueue);
    }

    if (deviceDx->handle) {
        deviceDx->handle->lpVtbl->Release(deviceDx->handle);
    }

    palFree(g_D3D12.allocator, deviceDx);
}

/* =========================================================================
 * API
 * ========================================================================= */

PalAdapterFeatures PAL_CALL getAdapterFeaturesD3D12(PalAdapter* adapter);

uint32_t PAL_CALL getHighestSupportedShaderTargetD3D12(
    PalAdapter* adapter,
    PalShaderFormats shaderFormat);

PalResult PAL_CALL createDeviceD3D12(
    PalAdapter* adapter,
    PalAdapterFeatures features,
    PalDevice** device)
{
    HRESULT result = S_OK;
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceD3D12* deviceDx = nullptr;
    AdapterD3D12* adapterDx = (AdapterD3D12*)adapter;

    PalAdapterFeatures adapterFeatures = getAdapterFeaturesD3D12(adapter);
    if ((adapterFeatures & features) != features) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    deviceDx = palAllocate(g_D3D12.allocator, sizeof(DeviceD3D12), 0);
    if (!deviceDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(deviceDx, 0, sizeof(DeviceD3D12));
    deviceDx->features = features;
    deviceDx->shaderModel = getHighestSupportedShaderTargetD3D12(adapter, PAL_SHADER_FORMAT_DXIL);

    ID3D12Device* tmpDevice = nullptr;
    result = g_D3D12.createDevice((IUnknown*)adapterDx->handle, adapterDx->level, &g_IID_Device, (void**)&tmpDevice);
    if (FAILED(result)) {
        palFree(g_D3D12.allocator, deviceDx);
        return makeResultD3D12(result);
    }

    result = tmpDevice->lpVtbl->QueryInterface(tmpDevice, &g_IID_Device5, (void**)&deviceDx->handle);
    tmpDevice->lpVtbl->Release(tmpDevice);
    if (FAILED(result)) {
        palFree(g_D3D12.allocator, deviceDx);
        return makeResultD3D12(result);
    }

    palResult = setupDebugInfoQueue(deviceDx);
    if (palResult != PAL_RESULT_SUCCESS) {
        destroyDeviceResources(deviceDx);
        return palResult;
    }

    D3D12_COMMAND_QUEUE_DESC desc = {0};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    result = deviceDx->handle->lpVtbl->CreateCommandQueue(
        deviceDx->handle,
        &desc,
        &g_IID_Queue,
        (void**)&deviceDx->queue);

    if (FAILED(result)) {
        destroyDeviceResources(deviceDx);
        return makeResultD3D12(result);
    }

    palResult = createCommandSignatures(deviceDx, features);
    if (palResult != PAL_RESULT_SUCCESS) {
        destroyDeviceResources(deviceDx);
        return palResult;
    }

    palResult = initDescriptorAllocator(
        deviceDx->handle,
        &deviceDx->rtvAllocator,
        D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
        MAX_RTV);

    if (palResult != PAL_RESULT_SUCCESS) {
        destroyDeviceResources(deviceDx);
        return palResult;
    }

    palResult = initDescriptorAllocator(
        deviceDx->handle,
        &deviceDx->dsvAllocator,
        D3D12_DESCRIPTOR_HEAP_TYPE_DSV,
        MAX_DSV);

    if (palResult != PAL_RESULT_SUCCESS) {
        destroyDeviceResources(deviceDx);
        return palResult;
    }

    initDeviceLimits(deviceDx, features);
    deviceDx->adapter = adapterDx->handle;
    *device = (PalDevice*)deviceDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDeviceD3D12(PalDevice* device)
{
    destroyDeviceResources((DeviceD3D12*)device);
}

uint32_t PAL_CALL getDeviceLostReasonD3D12(PalDevice* device)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    return (uint32_t)deviceDx->handle->lpVtbl->GetDeviceRemovedReason(deviceDx->handle);
}

#endif // PAL_HAS_D3D12_BACKEND
