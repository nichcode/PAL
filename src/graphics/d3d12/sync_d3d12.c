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
#include "pal2/graphics/sync.h"

#if PAL_HAS_D3D12_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static inline HANDLE win32CreateEvent(void)
{
    return CreateEvent(nullptr, FALSE, FALSE, nullptr);
}

static inline void win32DestroyEvent(HANDLE event)
{
    if (event) {
        CloseHandle(event);
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createFenceD3D12(
    PalDevice* device,
    PalBool signaled,
    PalFence** fence)
{
    HRESULT result = S_OK;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    FenceD3D12* fenceDx = nullptr;
    UINT64 initialValue = (signaled == PAL_TRUE) ? 1 : 0;

    fenceDx = palAllocate(g_D3D12.allocator, sizeof(FenceD3D12), 0);
    if (!fenceDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(fenceDx, 0, sizeof(FenceD3D12));

    result = deviceDx->handle->lpVtbl->CreateFence(
        deviceDx->handle,
        initialValue,
        D3D12_FENCE_FLAG_NONE,
        &g_IID_Fence,
        (void**)&fenceDx->handle);

    if (FAILED(result)) {
        palFree(g_D3D12.allocator, fenceDx);
        return makeResultD3D12(result);
    }

    pollMessagesD3D12(deviceDx);

    fenceDx->event = win32CreateEvent();
    if (!fenceDx->event) {
        fenceDx->handle->lpVtbl->Release(fenceDx->handle);
        palFree(g_D3D12.allocator, fenceDx);
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_WIN32, GetLastError());
    }

    fenceDx->canReset = deviceDx->canFenceReset ? PAL_TRUE : PAL_FALSE;
    fenceDx->value = initialValue;
    *fence = (PalFence*)fenceDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyFenceD3D12(PalFence* fence)
{
    FenceD3D12* fenceDx = (FenceD3D12*)fence;
    if (fenceDx->handle) {
        fenceDx->handle->lpVtbl->Release(fenceDx->handle);
    }

    win32DestroyEvent(fenceDx->event);
    palFree(g_D3D12.allocator, fenceDx);
}

PalResult PAL_CALL waitFenceD3D12(
    PalFence* fence,
    uint64_t timeout)
{
    HRESULT result = S_OK;
    FenceD3D12* fenceDx = (FenceD3D12*)fence;
    DWORD ret = WAIT_OBJECT_0;
    uint64_t value = fenceDx->value;
    HANDLE event = fenceDx->event;

    if (fenceDx->handle->lpVtbl->GetCompletedValue(fenceDx->handle) < value) {
        result = fenceDx->handle->lpVtbl->SetEventOnCompletion(fenceDx->handle, value, event);
        if (FAILED(result)) {
            return makeResultD3D12(result);
        }

        if (timeout == PAL_INFINITE) {
            ret = WaitForSingleObject(event, INFINITE);
        } else {
            DWORD waitMs = (timeout > (uint64_t)INFINITE - 1) ? (INFINITE - 1) : (DWORD)timeout;
            ret = WaitForSingleObject(event, waitMs);
        }
    }

    if (ret == WAIT_TIMEOUT) {
        return palMakeResult(PAL_RESULT_CODE_TIMEOUT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (ret == WAIT_FAILED) {
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_WIN32, GetLastError());
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL resetFenceD3D12(PalFence* fence)
{
    FenceD3D12* fenceDx = (FenceD3D12*)fence;
    if (!fenceDx->canReset) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    HRESULT result = fenceDx->handle->lpVtbl->Signal(fenceDx->handle, 0);
    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    fenceDx->value = 0;
    return PAL_RESULT_SUCCESS;
}

PalBool PAL_CALL isFenceSignaledD3D12(PalFence* fence)
{
    FenceD3D12* fenceDx = (FenceD3D12*)fence;
    if (fenceDx->value == 0) {
        return PAL_FALSE;
    }

    if (fenceDx->handle->lpVtbl->GetCompletedValue(fenceDx->handle) < fenceDx->value) {
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

PalResult PAL_CALL createSemaphoreD3D12(
    PalDevice* device,
    PalBool enableTimeline,
    PalSemaphore** semaphore)
{
    HRESULT result = S_OK;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    SemaphoreD3D12* semaphoreDx = nullptr;

    semaphoreDx = palAllocate(g_D3D12.allocator, sizeof(SemaphoreD3D12), 0);
    if (!semaphoreDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(semaphoreDx, 0, sizeof(SemaphoreD3D12));

    if (enableTimeline) {
        semaphoreDx->isTimeline = PAL_TRUE;
    }

    result = deviceDx->handle->lpVtbl->CreateFence(
        deviceDx->handle,
        0,
        D3D12_FENCE_FLAG_NONE,
        &g_IID_Fence,
        (void**)&semaphoreDx->handle);

    if (FAILED(result)) {
        palFree(g_D3D12.allocator, semaphoreDx);
        return makeResultD3D12(result);
    }

    pollMessagesD3D12(deviceDx);

    semaphoreDx->event = win32CreateEvent();
    if (!semaphoreDx->event) {
        semaphoreDx->handle->lpVtbl->Release(semaphoreDx->handle);
        palFree(g_D3D12.allocator, semaphoreDx);
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_WIN32, GetLastError());
    }

    semaphoreDx->value = 0;
    *semaphore = (PalSemaphore*)semaphoreDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroySemaphoreD3D12(PalSemaphore* semaphore)
{
    SemaphoreD3D12* semaphoreDx = (SemaphoreD3D12*)semaphore;
    if (semaphoreDx->handle) {
        semaphoreDx->handle->lpVtbl->Release(semaphoreDx->handle);
    }

    win32DestroyEvent(semaphoreDx->event);
    palFree(g_D3D12.allocator, semaphoreDx);
}

PalResult PAL_CALL waitSemaphoreD3D12(
    PalSemaphore* semaphore,
    uint64_t value,
    uint64_t timeout)
{
    SemaphoreD3D12* semaphoreDx = (SemaphoreD3D12*)semaphore;
    if (!semaphoreDx->isTimeline) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    HRESULT result = S_OK;
    DWORD ret = WAIT_OBJECT_0;
    HANDLE event = semaphoreDx->event;

    if (semaphoreDx->handle->lpVtbl->GetCompletedValue(semaphoreDx->handle) < value) {
        result = semaphoreDx->handle->lpVtbl->SetEventOnCompletion(semaphoreDx->handle, value, event);
        if (FAILED(result)) {
            return makeResultD3D12(result);
        }

        if (timeout == PAL_INFINITE) {
            ret = WaitForSingleObject(event, INFINITE);
        } else {
            DWORD waitMs = (timeout > (uint64_t)INFINITE - 1) ? (INFINITE - 1) : (DWORD)timeout;
            ret = WaitForSingleObject(event, waitMs);
        }
    }

    if (ret == WAIT_TIMEOUT) {
        return palMakeResult(PAL_RESULT_CODE_TIMEOUT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (ret == WAIT_FAILED) {
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_WIN32, GetLastError());
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL signalSemaphoreD3D12(
    PalSemaphore* semaphore,
    PalQueue* queue,
    uint64_t value)
{
    SemaphoreD3D12* semaphoreDx = (SemaphoreD3D12*)semaphore;
    if (!semaphoreDx->isTimeline) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    QueueD3D12* queueDx = (QueueD3D12*)queue;
    HRESULT result = queueDx->handle->lpVtbl->Signal(queueDx->handle, semaphoreDx->handle, value);
    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL getSemaphoreValueD3D12(
    PalSemaphore* semaphore,
    uint64_t* value)
{
    SemaphoreD3D12* semaphoreDx = (SemaphoreD3D12*)semaphore;
    if (!semaphoreDx->isTimeline) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    *value = semaphoreDx->handle->lpVtbl->GetCompletedValue(semaphoreDx->handle);
    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_D3D12_BACKEND