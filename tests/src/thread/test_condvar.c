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

    // Signal one arbitrary waiter to finish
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

    if (finishedAfterSignal != 1) {
        palLog(nullptr, "Signal woke unexpected number of threads");
        return PAL_FALSE;
    }

    for (int32_t i = 0; i < THREAD_COUNT; i++) {
        if (palJoinThread(threads[i], nullptr) != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to join thread");
            return PAL_FALSE;
        }
    }

    for (int32_t i = 0; i < THREAD_COUNT; i++) {
        if (!threadData[i].finished) {
            palLog(nullptr, "Thread was not signaled");
            return PAL_FALSE;
        }
    }

    palDestroyMutex(sharedData->mutex);
    palDestroyCondVar(sharedData->condVar);
    palFree(nullptr, sharedData);
    palFree(nullptr, threadData);

    return PAL_TRUE;
}

static PalBool testWaitTimeout(void)
{
    PalMutex* mutex = nullptr;
    PalCondVar* condVar = nullptr;

    if (palCreateMutex(nullptr, &mutex) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create mutex");
        return PAL_FALSE;
    }

    if (palCreateCondVar(nullptr, &condVar) != PAL_RESULT_SUCCESS) {
        palDestroyMutex(mutex);
        palLog(nullptr, "Failed to create condition variable");
        return PAL_FALSE;
    }

    palLockMutex(mutex);
    PalResult result = palWaitCondVarTimeout(condVar, mutex, 30);
    palUnlockMutex(mutex);

    palDestroyCondVar(condVar);
    palDestroyMutex(mutex);

    if (palGetResultCode(result) != PAL_RESULT_CODE_TIMEOUT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_TIMEOUT from timed wait");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running condvar test...");

    if (!testSignalAndBroadcast()) {
        return -1;
    }

    if (!testWaitTimeout()) {
        return -1;
    }

    return 0;
}