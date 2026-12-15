#include "pal2/core/log.h"
#include "pal2/thread/condvar.h"
#include "pal2/thread/thread.h"

#define THREAD_COUNT 4

typedef struct SharedData {
    PalMutex* mutex;
    PalCondVar* condVar;
    uint32_t allowedToFinish;
    uint32_t finishedCount;
} SharedData;

typedef struct ThreadData {
    PalBool finished;
    SharedData* sharedData;
} ThreadData;

typedef struct TimedSignalData {
    PalMutex* mutex;
    PalCondVar* condVar;
    PalBool ready;
} TimedSignalData;

typedef struct AllocatorContext {
    uint32_t allocations;
    uint32_t deallocations;
} AllocatorContext;

static void* PAL_CALL customAllocate(
    void* userData,
    size_t size,
    size_t alignment)
{
    void* ptr = palAllocate(nullptr, size, alignment);
    if (ptr) {
        AllocatorContext* ctx = userData;
        ctx->allocations++;
    }
    return ptr;
}

static void PAL_CALL customFree(
    void* userData,
    void* ptr)
{
    if (!ptr) {
        return;
    }

    palFree(nullptr, ptr);
    AllocatorContext* ctx = userData;
    ctx->deallocations++;
}

static void* PAL_CALL timedSignaler(void* arg)
{
    TimedSignalData* data = (TimedSignalData*)arg;
    palSleep(20);
    palLockMutex(data->mutex);
    data->ready = PAL_TRUE;
    palSignalCondVar(data->condVar);
    palUnlockMutex(data->mutex);
    return nullptr;
}

static void* PAL_CALL worker(void* arg)
{
    ThreadData* data = (ThreadData*)arg;
    SharedData* sharedData = data->sharedData;

    palLockMutex(sharedData->mutex);
    while (sharedData->finishedCount >= sharedData->allowedToFinish) {
        palWaitCondVar(sharedData->condVar, sharedData->mutex);
    }

    sharedData->finishedCount++;
    data->finished = PAL_TRUE;
    palUnlockMutex(sharedData->mutex);

    return nullptr;
}

static PalBool testInvalidInputs(void)
{
    if (palGetResultCode(palCreateCondVar(nullptr, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when condVar is nullptr");
        return PAL_FALSE;
    }

    PalMutex* mutex = nullptr;
    PalCondVar* condVar = nullptr;
    if (palCreateMutex(nullptr, &mutex) != PAL_RESULT_SUCCESS ||
        palCreateCondVar(nullptr, &condVar) != PAL_RESULT_SUCCESS) {
        palDestroyCondVar(condVar);
        palDestroyMutex(mutex);
        palLog(nullptr, "Failed to create mutex/condvar for invalid input test");
        return PAL_FALSE;
    }

    if (palGetResultCode(palWaitCondVar(nullptr, mutex)) != PAL_RESULT_CODE_INVALID_HANDLE ||
        palGetResultCode(palWaitCondVar(condVar, nullptr)) != PAL_RESULT_CODE_INVALID_HANDLE) {
        palDestroyCondVar(condVar);
        palDestroyMutex(mutex);
        palLog(nullptr, "Expected INVALID_HANDLE from palWaitCondVar with nullptr");
        return PAL_FALSE;
    }

    if (palGetResultCode(palWaitCondVarTimeout(nullptr, mutex, 10)) != PAL_RESULT_CODE_INVALID_HANDLE ||
        palGetResultCode(palWaitCondVarTimeout(condVar, nullptr, 10)) != PAL_RESULT_CODE_INVALID_HANDLE) {
        palDestroyCondVar(condVar);
        palDestroyMutex(mutex);
        palLog(nullptr, "Expected INVALID_HANDLE from palWaitCondVarTimeout with nullptr");
        return PAL_FALSE;
    }

    /* Signal/broadcast/destroy on nullptr must safely no-op */
    palSignalCondVar(nullptr);
    palBroadcastCondVar(nullptr);
    palDestroyCondVar(nullptr);

    palDestroyCondVar(condVar);
    palDestroyMutex(mutex);
    return PAL_TRUE;
}

static PalBool testSignalAndBroadcast(void)
{
    PalThread* threads[THREAD_COUNT] = {0};
    ThreadData* threadData = palAllocate(nullptr, sizeof(ThreadData) * THREAD_COUNT, 0);
    SharedData* sharedData = palAllocate(nullptr, sizeof(SharedData), 0);

    if (!threadData || !sharedData) {
        palFree(nullptr, threadData);
        palFree(nullptr, sharedData);
        palLog(nullptr, "Failed to allocate memory");
        return PAL_FALSE;
    }

    sharedData->mutex = nullptr;
    sharedData->condVar = nullptr;
    sharedData->allowedToFinish = 0;
    sharedData->finishedCount = 0;

    if (palCreateMutex(nullptr, &sharedData->mutex) != PAL_RESULT_SUCCESS) {
        palFree(nullptr, threadData);
        palFree(nullptr, sharedData);
        palLog(nullptr, "Failed to create mutex");
        return PAL_FALSE;
    }

    if (palCreateCondVar(nullptr, &sharedData->condVar) != PAL_RESULT_SUCCESS) {
        palDestroyMutex(sharedData->mutex);
        palFree(nullptr, threadData);
        palFree(nullptr, sharedData);
        palLog(nullptr, "Failed to create condition variable");
        return PAL_FALSE;
    }

    PalThreadCreateInfo createInfo = {0};
    createInfo.entry = worker;

    for (int32_t i = 0; i < THREAD_COUNT; i++) {
        threadData[i].finished = PAL_FALSE;
        threadData[i].sharedData = sharedData;
        createInfo.arg = &threadData[i];

        if (palCreateThread(&createInfo, &threads[i]) != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to create thread");
            return PAL_FALSE;
        }
    }

    palSleep(100);

    /* Signal one arbitrary waiter to finish */
    palLockMutex(sharedData->mutex);
    sharedData->allowedToFinish = 1;
    palSignalCondVar(sharedData->condVar);
    palUnlockMutex(sharedData->mutex);

    palSleep(50);

    palLockMutex(sharedData->mutex);
    uint32_t finishedAfterSignal = sharedData->finishedCount;
    sharedData->allowedToFinish = THREAD_COUNT;
    palBroadcastCondVar(sharedData->condVar);
    palUnlockMutex(sharedData->mutex);

    for (int32_t i = 0; i < THREAD_COUNT; i++) {
        if (palJoinThread(threads[i], nullptr) != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to join thread");
            return PAL_FALSE;
        }
    }

    PalBool ok = PAL_TRUE;
    if (finishedAfterSignal != 1) {
        palLog(nullptr, "Signal woke unexpected number of threads");
        ok = PAL_FALSE;
    }

    for (int32_t i = 0; i < THREAD_COUNT; i++) {
        if (!threadData[i].finished) {
            palLog(nullptr, "Thread was not signaled");
            ok = PAL_FALSE;
        }
    }

    palDestroyMutex(sharedData->mutex);
    palDestroyCondVar(sharedData->condVar);
    palFree(nullptr, sharedData);
    palFree(nullptr, threadData);

    return ok;
}

static PalBool testWaitTimeoutAndCustomAllocator(void)
{
    AllocatorContext allocContext = {0};
    PalAllocator allocator = {0};
    allocator.allocate = customAllocate;
    allocator.free = customFree;
    allocator.userData = &allocContext;

    PalMutex* mutex = nullptr;
    PalCondVar* condVar = nullptr;

    if (palCreateMutex(&allocator, &mutex) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create mutex");
        return PAL_FALSE;
    }

    if (palCreateCondVar(&allocator, &condVar) != PAL_RESULT_SUCCESS) {
        palDestroyMutex(mutex);
        palLog(nullptr, "Failed to create condition variable");
        return PAL_FALSE;
    }

    /* Timeout expiration case */
    palLockMutex(mutex);
    PalResult timeoutResult = palWaitCondVarTimeout(condVar, mutex, 30);
    palUnlockMutex(mutex);

    if (palGetResultCode(timeoutResult) != PAL_RESULT_CODE_TIMEOUT) {
        palDestroyCondVar(condVar);
        palDestroyMutex(mutex);
        palLog(nullptr, "Expected PAL_RESULT_CODE_TIMEOUT from timed wait");
        return PAL_FALSE;
    }

    /* Signaled before timeout case */
    TimedSignalData signalData = {0};
    signalData.mutex = mutex;
    signalData.condVar = condVar;
    signalData.ready = PAL_FALSE;

    PalThreadCreateInfo createInfo = {0};
    createInfo.entry = timedSignaler;
    createInfo.arg = &signalData;

    PalThread* thread = nullptr;
    if (palCreateThread(&createInfo, &thread) != PAL_RESULT_SUCCESS) {
        palDestroyCondVar(condVar);
        palDestroyMutex(mutex);
        palLog(nullptr, "Failed to create timed signaler thread");
        return PAL_FALSE;
    }

    palLockMutex(mutex);
    PalResult waitResult = PAL_RESULT_SUCCESS;
    while (!signalData.ready) {
        waitResult = palWaitCondVarTimeout(condVar, mutex, 1000);
        if (waitResult != PAL_RESULT_SUCCESS) {
            break;
        }
    }
    palUnlockMutex(mutex);

    palJoinThread(thread, nullptr);
    palDestroyCondVar(condVar);
    palDestroyMutex(mutex);

    if (waitResult != PAL_RESULT_SUCCESS || !signalData.ready) {
        palLog(nullptr, "Timed wait failed to wake on signal before timeout");
        return PAL_FALSE;
    }

    if (allocContext.allocations == 0 || allocContext.allocations != allocContext.deallocations) {
        palLog(nullptr, "Custom allocator allocations/deallocations mismatch");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running thread condvar test...");

    if (!testInvalidInputs()) {
        return -1;
    }

    if (!testSignalAndBroadcast()) {
        return -1;
    }

    if (!testWaitTimeoutAndCustomAllocator()) {
        return -1;
    }

    return 0;
}