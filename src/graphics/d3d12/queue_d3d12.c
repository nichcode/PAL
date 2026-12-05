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
#include "pal2/graphics/queue.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL createQueueD3D12(
    PalDevice* device,
    PalQueueType type,
    PalQueue** queue)
{
    HRESULT result = S_OK;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    QueueD3D12* queueDx = nullptr;
    D3D12_COMMAND_QUEUE_DESC desc = {0};
    PalPipelineStages stages = 0;
    uint32_t* freeCount = nullptr;
    const wchar_t* name = nullptr;

    switch (type) {
    case PAL_QUEUE_TYPE_COMPUTE: {
        desc.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
        freeCount = &deviceDx->limits.freeComputeQueues;
        name = L"Compute Queue";

        stages = PAL_PIPELINE_STAGE_TRANSFER;
        stages |= PAL_PIPELINE_STAGE_COMPUTE_SHADER;
        stages |= PAL_PIPELINE_STAGE_INDIRECT_INPUT;
        stages |= PAL_PIPELINE_STAGE_HOST;
        stages |= PAL_PIPELINE_STAGE_RAY_TRACING_SHADER;
        stages |= PAL_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD;
        break;
    }

    case PAL_QUEUE_TYPE_GRAPHICS: {
        desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        freeCount = &deviceDx->limits.freeGraphicsQueues;
        name = L"Graphics Queue";

        stages = PAL_PIPELINE_STAGE_TRANSFER;
        stages |= PAL_PIPELINE_STAGE_VERTEX_SHADER;
        stages |= PAL_PIPELINE_STAGE_FRAGMENT_SHADER;
        stages |= PAL_PIPELINE_STAGE_GEOMETRY_SHADER;
        stages |= PAL_PIPELINE_STAGE_TESSELLATION_CONTROL_SHADER;
        stages |= PAL_PIPELINE_STAGE_TESSELLATION_EVALUATION_SHADER;
        stages |= PAL_PIPELINE_STAGE_TASK_SHADER;
        stages |= PAL_PIPELINE_STAGE_MESH_SHADER;
        stages |= PAL_PIPELINE_STAGE_VERTEX_INPUT;
        stages |= PAL_PIPELINE_STAGE_INDEX_INPUT;
        stages |= PAL_PIPELINE_STAGE_EARLY_DEPTH_STENCIL;
        stages |= PAL_PIPELINE_STAGE_LATE_DEPTH_STENCIL;
        stages |= PAL_PIPELINE_STAGE_COLOR_ATTACHMENT;
        stages |= PAL_PIPELINE_STAGE_FRAGMENT_SHADING_RATE_ATTACHMENT;
        stages |= PAL_PIPELINE_STAGE_INDIRECT_INPUT;
        stages |= PAL_PIPELINE_STAGE_HOST;
        stages |= PAL_PIPELINE_STAGE_COMPUTE_SHADER;
        stages |= PAL_PIPELINE_STAGE_RAY_TRACING_SHADER;
        stages |= PAL_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD;
        break;
    }

    case PAL_QUEUE_TYPE_COPY: {
        desc.Type = D3D12_COMMAND_LIST_TYPE_COPY;
        freeCount = &deviceDx->limits.freeCopyQueues;
        name = L"Copy Queue";

        stages = PAL_PIPELINE_STAGE_TRANSFER;
        stages |= PAL_PIPELINE_STAGE_HOST;
        break;
    }

    default: {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }
    }

    if (*freeCount == 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_D3D12, 0);
    }

    queueDx = palAllocate(g_D3D12.allocator, sizeof(QueueD3D12), 0);
    if (!queueDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(queueDx, 0, sizeof(QueueD3D12));

    result = deviceDx->handle->lpVtbl->CreateCommandQueue(
        deviceDx->handle,
        &desc,
        &g_IID_Queue,
        (void**)&queueDx->handle);

    if (FAILED(result)) {
        palFree(g_D3D12.allocator, queueDx);
        return makeResultD3D12(result);
    }

    pollMessagesD3D12(deviceDx);

    result = deviceDx->handle->lpVtbl->CreateFence(
        deviceDx->handle,
        0,
        D3D12_FENCE_FLAG_NONE,
        &g_IID_Fence,
        (void**)&queueDx->fence);

    if (FAILED(result)) {
        queueDx->handle->lpVtbl->Release(queueDx->handle);
        palFree(g_D3D12.allocator, queueDx);
        return makeResultD3D12(result);
    }

    queueDx->fenceEvent = win32CreateEvent();
    if (!queueDx->fenceEvent) {
        DWORD err = GetLastError();
        queueDx->fence->lpVtbl->Release(queueDx->fence);
        queueDx->handle->lpVtbl->Release(queueDx->handle);
        palFree(g_D3D12.allocator, queueDx);
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_WIN32, err);
    }

    (*freeCount)--;
    queueDx->handle->lpVtbl->SetName(queueDx->handle, name);
    queueDx->fenceValue = 0;
    queueDx->type = type;
    queueDx->supportedStages = stages;
    queueDx->device = deviceDx;

    *queue = (PalQueue*)queueDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyQueueD3D12(PalQueue* queue)
{
    QueueD3D12* queueDx = (QueueD3D12*)queue;
    queueDx->fence->lpVtbl->Release(queueDx->fence);
    queueDx->handle->lpVtbl->Release(queueDx->handle);
    win32DestroyEvent(queueDx->fenceEvent);

    DeviceD3D12* device = queueDx->device;
    if (queueDx->type == PAL_QUEUE_TYPE_GRAPHICS) {
        device->limits.freeGraphicsQueues++;
    } else if (queueDx->type == PAL_QUEUE_TYPE_COMPUTE) {
        device->limits.freeComputeQueues++;
    } else {
        device->limits.freeCopyQueues++;
    }

    palFree(g_D3D12.allocator, queueDx);
}

PalBool PAL_CALL canQueuePresentD3D12(
    PalQueue* queue,
    PalSurface* surface)
{
    QueueD3D12* queueDx = (QueueD3D12*)queue;
    SurfaceD3D12* surfaceDx = (SurfaceD3D12*)surface;
    if (queueDx->type == PAL_QUEUE_TYPE_GRAPHICS && IsWindow(surfaceDx->handle)) {
        return PAL_TRUE;
    }

    return PAL_FALSE;
}

PalBool PAL_CALL canQueueShareOwnershipD3D12(
    PalQueue* a,
    PalQueue* b)
{
    QueueD3D12* queueDxA = (QueueD3D12*)a;
    QueueD3D12* queueDxB = (QueueD3D12*)b;
    if (queueDxA->device == queueDxB->device && queueDxA->handle && queueDxB->handle) {
        return PAL_TRUE;
    }

    return PAL_FALSE;
}

PalBool PAL_CALL canQueueUseUsageStateD3D12(
    PalQueue* queue,
    PalUsageState state)
{
    QueueD3D12* queueDx = (QueueD3D12*)queue;
    if (queueDx->type == PAL_QUEUE_TYPE_COPY) {
        switch (state) {
        case PAL_USAGE_STATE_TRANSFER_READ:
        case PAL_USAGE_STATE_TRANSFER_WRITE:
        case PAL_USAGE_STATE_HOST_READ:
        case PAL_USAGE_STATE_HOST_WRITE: {
            return PAL_TRUE;
        }
        }
        return PAL_FALSE;

    } else if (queueDx->type == PAL_QUEUE_TYPE_COMPUTE) {
        switch (state) {
        case PAL_USAGE_STATE_TRANSFER_READ:
        case PAL_USAGE_STATE_TRANSFER_WRITE:
        case PAL_USAGE_STATE_HOST_READ:
        case PAL_USAGE_STATE_HOST_WRITE:
        case PAL_USAGE_STATE_INDIRECT_READ:
        case PAL_USAGE_STATE_UNIFORM_READ:
        case PAL_USAGE_STATE_SHADER_READ:
        case PAL_USAGE_STATE_SHADER_WRITE:
        case PAL_USAGE_STATE_STORAGE_READ:
        case PAL_USAGE_STATE_STORAGE_WRITE:
        case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_READ:
        case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_WRITE: {
            return PAL_TRUE;
        }
        }
        return PAL_FALSE;

    } else if (queueDx->type == PAL_QUEUE_TYPE_GRAPHICS) {
        switch (state) {
        case PAL_USAGE_STATE_TRANSFER_READ:
        case PAL_USAGE_STATE_TRANSFER_WRITE:
        case PAL_USAGE_STATE_HOST_READ:
        case PAL_USAGE_STATE_HOST_WRITE:
        case PAL_USAGE_STATE_INDIRECT_READ:
        case PAL_USAGE_STATE_UNIFORM_READ:
        case PAL_USAGE_STATE_SHADER_READ:
        case PAL_USAGE_STATE_SHADER_WRITE:
        case PAL_USAGE_STATE_STORAGE_READ:
        case PAL_USAGE_STATE_STORAGE_WRITE:
        case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_READ:
        case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_WRITE:
        case PAL_USAGE_STATE_PRESENT:
        case PAL_USAGE_STATE_COLOR_ATTACHMENT_WRITE:
        case PAL_USAGE_STATE_DEPTH_ATTACHMENT_READ:
        case PAL_USAGE_STATE_DEPTH_ATTACHMENT_WRITE:
        case PAL_USAGE_STATE_STENCIL_ATTACHMENT_READ:
        case PAL_USAGE_STATE_STENCIL_ATTACHMENT_WRITE:
        case PAL_USAGE_STATE_FRAGMENT_SHADING_RATE_ATTACHMENT_READ:
        case PAL_USAGE_STATE_VERTEX_READ:
        case PAL_USAGE_STATE_INDEX_READ: {
            return PAL_TRUE;
        }
        }
        return PAL_FALSE;
    }

    return PAL_FALSE;
}

PalBool PAL_CALL canQueueUsePipelineStagesD3D12(
    PalQueue* queue,
    PalPipelineStages stages)
{
    QueueD3D12* queueDx = (QueueD3D12*)queue;
    return (queueDx->supportedStages & stages) == stages;
}

PalResult PAL_CALL waitQueueD3D12(PalQueue* queue)
{
    QueueD3D12* queueDx = (QueueD3D12*)queue;
    ID3D12Fence* fence = queueDx->fence;
    HANDLE event = queueDx->fenceEvent;

    if (fence->lpVtbl->GetCompletedValue(fence) < queueDx->fenceValue) {
        HRESULT result = fence->lpVtbl->SetEventOnCompletion(fence, queueDx->fenceValue, event);
        if (FAILED(result)) {
            return makeResultD3D12(result);
        }

        DWORD ret = WaitForSingleObject(event, INFINITE);
        if (ret == WAIT_FAILED) {
            return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_WIN32, GetLastError());
        }
    }

    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_D3D12_BACKEND
