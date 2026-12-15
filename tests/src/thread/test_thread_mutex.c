#include "pal2/core/log.h"
#include "pal2/thread/mutex.h"
#include "pal2/thread/thread.h"

#define MAX_COUNTER 50000
#define THREAD_COUNT 4

typedef struct SharedData {
    PalMutex* mutex;
    int32_t counter;
} SharedData;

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

static PalBool testInvalidInputsAndAllocator(void)
{
    if (palGetResultCode(palCreateMutex(nullptr, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT when mutex is nullptr");
        return PAL_FALSE;
    }

    /* Null handle calls must safely no-op without crashing */
    palLockMutex(nullptr);
    palUnlockMutex(nullptr);
    palDestroyMutex(nullptr);

    /* Custom allocator check + repeated lock/unlock cycle */
    AllocatorContext allocContext = {0};
    PalAllocator allocator = {0};
    allocator.allocate = customAllocate;
    allocator.free = customFree;
    allocator.userData = &allocContext;

    PalMutex* mutex = nullptr;
    if (palCreateMutex(&allocator, &mutex) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create mutex with custom allocator");
        return PAL_FALSE;
    }

    for (uint32_t i = 0; i < 4; i++) {
        palLockMutex(mutex);
        palUnlockMutex(mutex);
    }

    palDestroyMutex(mutex);

    if (allocContext.allocations == 0 || allocContext.allocations != allocContext.deallocations) {
        palLog(nullptr, "Custom allocator allocations/deallocations mismatch");
        return PAL_FALSE;
    }

    return PAL_TRUE;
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
    palLog(nullptr, "Running thread mutex test...");

    if (!testInvalidInputsAndAllocator()) {
        return -1;
    }

    if (!testContention()) {
        return -1;
    }

    return 0;
}