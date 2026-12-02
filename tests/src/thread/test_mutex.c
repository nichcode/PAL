#include "pal2/core/log.h"
#include "pal2/thread/mutex.h"
#include "pal2/thread/thread.h"

#define MAX_COUNTER 50000
#define THREAD_COUNT 4

typedef struct SharedData {
    PalMutex* mutex;
    int32_t counter;
} SharedData;

static void* PAL_CALL worker(void* arg)
{
    SharedData* data = (SharedData*)arg;

    for (int32_t i = 0; i < MAX_COUNTER; i++) {
        palLockMutex(data->mutex);
        data->counter++;
        palUnlockMutex(data->mutex);
    }

    return nullptr;
}

static PalBool testContention(void)
{
    PalThread* threads[THREAD_COUNT] = {0};
    PalMutex* mutex = nullptr;

    SharedData* data = palAllocate(nullptr, sizeof(SharedData), 0);
    if (!data) {
        palLog(nullptr, "Failed to allocate memory");
        return PAL_FALSE;
    }

    PalResult result = palCreateMutex(nullptr, &mutex);
    if (result != PAL_RESULT_SUCCESS) {
        palFree(nullptr, data);
        palLog(nullptr, "Failed to create mutex");
        return PAL_FALSE;
    }

    data->counter = 0;
    data->mutex = mutex;

    PalThreadCreateInfo createInfo = {0};
    createInfo.entry = worker;
    createInfo.arg = (void*)data;

    for (int32_t i = 0; i < THREAD_COUNT; i++) {
        result = palCreateThread(&createInfo, &threads[i]);
        if (result != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to create thread");
            return PAL_FALSE;
        }
    }

    for (int32_t i = 0; i < THREAD_COUNT; i++) {
        result = palJoinThread(threads[i], nullptr);
        if (result != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to join thread");
            return PAL_FALSE;
        }
    }

    palDestroyMutex(data->mutex);

    int32_t finalCounter = data->counter;
    palFree(nullptr, data);

    if (finalCounter != MAX_COUNTER * THREAD_COUNT) {
        palLog(nullptr, "Final counter was not the expected");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running mutex test...");

    if (!testContention()) {
        return -1;
    }

    return 0;
}