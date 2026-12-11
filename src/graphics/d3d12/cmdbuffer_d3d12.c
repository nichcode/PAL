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
#include "pal2/graphics/cmdbuffer.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL createCommandPoolD3D12(
    PalDevice* device,
    PalQueue* queue,
    PalCommandPool** pool)
{
    (void)device;

    CommandPoolD3D12* poolDx = nullptr;
    QueueD3D12* queueDx = (QueueD3D12*)queue;

    poolDx = palAllocate(g_D3D12.allocator, sizeof(CommandPoolD3D12), 0);
    if (!poolDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(poolDx, 0, sizeof(CommandPoolD3D12));

    switch (queueDx->type) {
    case PAL_QUEUE_TYPE_COMPUTE: {
        poolDx->type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
        break;
    }

    case PAL_QUEUE_TYPE_GRAPHICS: {
        poolDx->type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        break;
    }

    case PAL_QUEUE_TYPE_COPY: {
        poolDx->type = D3D12_COMMAND_LIST_TYPE_COPY;
        break;
    }
    }

    *pool = (PalCommandPool*)poolDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyCommandPoolD3D12(PalCommandPool* pool)
{
    CommandPoolD3D12* poolDx = (CommandPoolD3D12*)pool;
    palFree(g_D3D12.allocator, poolDx);
}

PalResult PAL_CALL allocateCommandBufferD3D12(
    PalDevice* device,
    PalCommandPool* pool,
    PalCommandBufferType type,
    PalCommandBuffer** cmdBuffer)
{
    HRESULT result = S_OK;
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    CommandBufferD3D12* cmdBufferDx = nullptr;
    CommandPoolD3D12* poolDx = (CommandPoolD3D12*)pool;
    ID3D12GraphicsCommandList* cmdList = nullptr;

    cmdBufferDx = palAllocate(g_D3D12.allocator, sizeof(CommandBufferD3D12), 0);
    if (!cmdBufferDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(cmdBufferDx, 0, sizeof(CommandBufferD3D12));
    cmdBufferDx->primary = PAL_TRUE;

    if (!palLinearAlloc(&cmdBufferDx->allocator, 4096, 0)) {
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
        goto cleanup;
    }
    palLinearReset(&cmdBufferDx->allocator);

    D3D12_COMMAND_LIST_TYPE cmdBufferType = poolDx->type;
    if (type == PAL_COMMAND_BUFFER_TYPE_SECONDARY) {
        cmdBufferType = D3D12_COMMAND_LIST_TYPE_BUNDLE;
        cmdBufferDx->primary = PAL_FALSE;
    }

    result = deviceDx->handle->lpVtbl->CreateCommandAllocator(
        deviceDx->handle,
        cmdBufferType,
        &g_IID_CommandAllocator,
        (void**)&cmdBufferDx->allocatorDx);

    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }
    pollMessagesD3D12(deviceDx);

    result = deviceDx->handle->lpVtbl->CreateCommandList(
        deviceDx->handle,
        0,
        cmdBufferType,
        cmdBufferDx->allocatorDx,
        nullptr,
        &g_IID_CommandList,
        (void**)&cmdList);

    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }
    pollMessagesD3D12(deviceDx);

    if (deviceDx->features & PAL_ADAPTER_FEATURE_INDIRECT_RAY_TRACING) {
        D3D12_HEAP_PROPERTIES heapProps = {0};
        heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;
        heapProps.VisibleNodeMask = 1;
        heapProps.CreationNodeMask = 1;

        D3D12_RESOURCE_DESC bufferDesc = {0};
        bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        bufferDesc.Width = sizeof(D3D12_DISPATCH_RAYS_DESC);
        bufferDesc.Height = 1;
        bufferDesc.DepthOrArraySize = 1;
        bufferDesc.MipLevels = 1;
        bufferDesc.SampleDesc.Count = 1;
        bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        result = deviceDx->handle->lpVtbl->CreateCommittedResource(
            deviceDx->handle,
            &heapProps,
            0,
            &bufferDesc,
            D3D12_RESOURCE_STATE_COMMON,
            nullptr,
            &g_IID_Resource,
            (void**)&cmdBufferDx->buffer);

        if (FAILED(result)) {
            palResult = makeResultD3D12(result);
            goto cleanup;
        }
        pollMessagesD3D12(deviceDx);

        heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;
        result = deviceDx->handle->lpVtbl->CreateCommittedResource(
            deviceDx->handle,
            &heapProps,
            0,
            &bufferDesc,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            nullptr,
            &g_IID_Resource,
            (void**)&cmdBufferDx->stagingBuffer);

        if (FAILED(result)) {
            palResult = makeResultD3D12(result);
            goto cleanup;
        }
        pollMessagesD3D12(deviceDx);
    }

    result = cmdList->lpVtbl->QueryInterface(cmdList, &g_IID_CommandList6, (void**)&cmdBufferDx->handle);
    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }
    pollMessagesD3D12(deviceDx);

    cmdList->lpVtbl->Release(cmdList);
    cmdBufferDx->handle->lpVtbl->Close(cmdBufferDx->handle);
    cmdBufferDx->handle->lpVtbl->SetName(cmdBufferDx->handle, L"Command Buffer");

    cmdBufferDx->device = deviceDx;
    *cmdBuffer = (PalCommandBuffer*)cmdBufferDx;

    return PAL_RESULT_SUCCESS;

cleanup:
    pollMessagesD3D12(deviceDx);

    if (cmdList) {
        cmdList->lpVtbl->Release(cmdList);
    }

    if (cmdBufferDx->stagingBuffer) {
        cmdBufferDx->stagingBuffer->lpVtbl->Release(cmdBufferDx->stagingBuffer);
    }

    if (cmdBufferDx->buffer) {
        cmdBufferDx->buffer->lpVtbl->Release(cmdBufferDx->buffer);
    }

    if (cmdBufferDx->allocatorDx) {
        cmdBufferDx->allocatorDx->lpVtbl->Release(cmdBufferDx->allocatorDx);
    }

    palLinearDestroy(&cmdBufferDx->allocator);
    palFree(g_D3D12.allocator, cmdBufferDx);
    return palResult;
}

void PAL_CALL freeCommandBufferD3D12(PalCommandBuffer* cmdBuffer)
{
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    cmdBufferDx->handle->lpVtbl->Release(cmdBufferDx->handle);
    cmdBufferDx->allocatorDx->lpVtbl->Release(cmdBufferDx->allocatorDx);

    if (cmdBufferDx->buffer) {
        cmdBufferDx->buffer->lpVtbl->Release(cmdBufferDx->buffer);
    }

    if (cmdBufferDx->stagingBuffer) {
        cmdBufferDx->stagingBuffer->lpVtbl->Release(cmdBufferDx->stagingBuffer);
    }

    palLinearDestroy(&cmdBufferDx->allocator);
    palFree(g_D3D12.allocator, cmdBufferDx);
}

PalResult PAL_CALL resetCommandBufferD3D12(PalCommandBuffer* cmdBuffer)
{
    HRESULT result = S_OK;
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)cmdBuffer;
    result = cmdBufferDx->allocatorDx->lpVtbl->Reset(cmdBufferDx->allocatorDx);
    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    result = cmdBufferDx->handle->lpVtbl->Reset(cmdBufferDx->handle, cmdBufferDx->allocatorDx, nullptr);
    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    result = cmdBufferDx->handle->lpVtbl->Close(cmdBufferDx->handle);
    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    pollMessagesD3D12(cmdBufferDx->device);
    palLinearReset(&cmdBufferDx->allocator);
    cmdBufferDx->pipeline = nullptr;

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL submitCommandBufferD3D12(
    PalQueue* queue,
    const PalCommandBufferSubmitInfo* info)
{
    HRESULT ret = S_OK;
    QueueD3D12* queueDx = (QueueD3D12*)queue;
    ID3D12CommandQueue* queueHandle = queueDx->handle;
    CommandBufferD3D12* cmdBufferDx = (CommandBufferD3D12*)info->cmdBuffer;

    pollMessagesD3D12(cmdBufferDx->device);

    if (info->waitSemaphore) {
        SemaphoreD3D12* semaphore = (SemaphoreD3D12*)info->waitSemaphore;
        UINT64 value = semaphore->isTimeline ? info->waitValue : semaphore->value;

        ret = queueHandle->lpVtbl->Wait(queueHandle, semaphore->handle, value);
        if (FAILED(ret)) {
            return makeResultD3D12(ret);
        }
    }

    ID3D12CommandList* cmdLists[1] = {(ID3D12CommandList*)cmdBufferDx->handle};
    queueHandle->lpVtbl->ExecuteCommandLists(queueHandle, 1, cmdLists);
    pollMessagesD3D12(cmdBufferDx->device);

    queueDx->fenceValue++;
    ret = queueHandle->lpVtbl->Signal(queueHandle, queueDx->fence, queueDx->fenceValue);
    if (FAILED(ret)) {
        return makeResultD3D12(ret);
    }

    if (info->fence) {
        FenceD3D12* fence = (FenceD3D12*)info->fence;
        fence->lastValue++;
        fence->value = fence->lastValue;
        ret = queueHandle->lpVtbl->Signal(queueHandle, fence->handle, fence->value);
        if (FAILED(ret)) {
            return makeResultD3D12(ret);
        }
    }

    if (info->signalSemaphore) {
        SemaphoreD3D12* semaphore = (SemaphoreD3D12*)info->signalSemaphore;
        UINT64 value = 0;
        if (semaphore->isTimeline) {
            value = info->signalValue;
        } else {
            semaphore->value++;
            value = semaphore->value;
        }

        ret = queueHandle->lpVtbl->Signal(queueHandle, semaphore->handle, value);
        if (FAILED(ret)) {
            return makeResultD3D12(ret);
        }
    }

    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_D3D12_BACKEND
