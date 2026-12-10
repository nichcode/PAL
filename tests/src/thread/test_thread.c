#include "pal2/core/log.h"
#include "pal2/core/time.h"
#include "pal2/thread/condvar.h"
#include "pal2/thread/mutex.h"
#include "pal2/thread/thread.h"
#include <string.h>

#define THREAD_COUNT 4

typedef struct ThreadContext {
    PalBool finished;
    PalThread* actualHandle;
    void* expectedRetval;
    PalMutex* mutex;
    PalCondVar* condVar;
} ThreadContext;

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
    ThreadContext* context = arg;
    context->actualHandle = palGetCurrentThread();

    if (context->mutex && context->condVar) {
        palLockMutex(context->mutex);
        context->finished = PAL_TRUE;
        palSignalCondVar(context->condVar);
        palUnlockMutex(context->mutex);
    } else {
        context->finished = PAL_TRUE;
    }

    return context->expectedRetval;
}

static void* PAL_CALL featureWorker(void* arg)
{
    PalBool* passed = arg;
    PalThreadFeatures features = palGetThreadFeatures();
    PalThread* current = palGetCurrentThread();
    if (!current) {
        palLog(nullptr, "Failed to get current thread");
        return nullptr;
    }

    if (features & PAL_THREAD_FEATURE_PRIORITY) {
        if (palSetThreadPriority(current, PAL_THREAD_PRIORITY_LOW) != PAL_RESULT_SUCCESS ||
            palGetThreadPriority(current) != PAL_THREAD_PRIORITY_LOW) {
            palLog(nullptr, "Failed to set or get thread priority");
            return nullptr;
        }

        palSetThreadPriority(current, PAL_THREAD_PRIORITY_NORMAL);
    }

    if (features & PAL_THREAD_FEATURE_AFFINITY) {
        if (palSetThreadAffinity(current, 1ULL << 0) != PAL_RESULT_SUCCESS ||
            (palGetThreadAffinity(current) & (1ULL << 0)) == 0) {
            palLog(nullptr, "Failed to set or get thread affinity");
            return nullptr;
        }
    }

    if (features & PAL_THREAD_FEATURE_NAME) {
        const char* expectedName = "PalWorker";
        if (palSetThreadName(current, expectedName) != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to set thread name");
            return nullptr;
        }

        size_t nameSize = 0;
        palGetThreadName(current, 0, &nameSize, nullptr);
        if (nameSize != strlen(expectedName) + 1) {
            palLog(nullptr, "Thread name size query mismatch");
            return nullptr;
        }

        char buffer[32] = {0};
        palGetThreadName(current, sizeof(buffer), nullptr, buffer);
        if (strcmp(buffer, expectedName) != 0) {
            palLog(nullptr, "Retrieved thread name mismatch");
            return nullptr;
        }

        /* Verify truncation when bufferSize < nameSize */
        char smallBuf[4];
        memset(smallBuf, 'X', sizeof(smallBuf));
        palGetThreadName(current, sizeof(smallBuf), nullptr, smallBuf);
        if (smallBuf[sizeof(smallBuf) - 1] != '\0' || strlen(smallBuf) != sizeof(smallBuf) - 1) {
            palLog(nullptr, "Thread name truncation failed");
            return nullptr;
        }
    }

    *passed = PAL_TRUE;
    return nullptr;
}

static PalBool testInvalidInputsAndAllocator(void)
{
    PalThread* thread = nullptr;
    PalThreadCreateInfo createInfo = {0};

    if (palGetResultCode(palCreateThread(nullptr, &thread)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palCreateThread(&createInfo, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palCreateThread(&createInfo, &thread)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected INVALID_ARGUMENT from palCreateThread with invalid arguments");
        return PAL_FALSE;
    }

    if (palGetResultCode(palJoinThread(nullptr, nullptr)) != PAL_RESULT_CODE_INVALID_HANDLE ||
        palGetResultCode(palSetThreadPriority(nullptr, PAL_THREAD_PRIORITY_NORMAL)) != PAL_RESULT_CODE_INVALID_HANDLE ||
        palGetResultCode(palSetThreadAffinity(nullptr, 1ULL)) != PAL_RESULT_CODE_INVALID_HANDLE ||
        palGetResultCode(palSetThreadName(nullptr, "Test")) != PAL_RESULT_CODE_INVALID_HANDLE) {
        palLog(nullptr, "Expected INVALID_HANDLE for nullptr thread handles");
        return PAL_FALSE;
    }

    palDetachThread(nullptr);

    if (palGetThreadPriority(nullptr) != PAL_THREAD_PRIORITY_NORMAL || palGetThreadAffinity(nullptr) != 0) {
        palLog(nullptr, "Unexpected fallback values for nullptr thread queries");
        return PAL_FALSE;
    }

    size_t nameSize = 99;
    palGetThreadName(nullptr, 0, &nameSize, nullptr);
    if (nameSize != 0) {
        palLog(nullptr, "Expected size 0 from palGetThreadName(nullptr, ...)");
        return PAL_FALSE;
    }

    /* Custom allocator + invalid argument checks on a live thread */
    AllocatorContext allocContext = {0};
    PalAllocator allocator = {0};
    allocator.allocate = customAllocate;
    allocator.free = customFree;
    allocator.userData = &allocContext;

    ThreadContext context = {0};
    createInfo.allocator = &allocator;
    createInfo.entry = worker;
    createInfo.arg = &context;

    if (palCreateThread(&createInfo, &thread) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create thread with custom allocator");
        return PAL_FALSE;
    }

    if (palGetResultCode(palSetThreadPriority(thread, PAL_THREAD_PRIORITY_COUNT)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palSetThreadAffinity(thread, 0)) != PAL_RESULT_CODE_INVALID_ARGUMENT ||
        palGetResultCode(palSetThreadName(thread, nullptr)) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palJoinThread(thread, nullptr);
        palLog(nullptr, "Expected INVALID_ARGUMENT for out-of-range thread setter arguments");
        return PAL_FALSE;
    }

    palJoinThread(thread, nullptr);

    if (allocContext.allocations == 0 || allocContext.allocations != allocContext.deallocations) {
        palLog(nullptr, "Custom allocator allocations/deallocations mismatch");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testThreadCreationAndJoin(void)
{
    PalThread* threads[THREAD_COUNT] = {0};
    ThreadContext contexts[THREAD_COUNT] = {0};

    PalThreadCreateInfo createInfo = {0};
    createInfo.entry = worker;

    for (uint32_t i = 0; i < THREAD_COUNT; i++) {
        contexts[i].expectedRetval = (void*)(uintptr_t)(0x100 + i);
        createInfo.arg = &contexts[i];

        PalResult result = palCreateThread(&createInfo, &threads[i]);
        if (result != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to create thread");
            return PAL_FALSE;
        }
    }

    for (uint32_t i = 0; i < THREAD_COUNT; i++) {
        void* retval = nullptr;
        PalResult result = palJoinThread(threads[i], &retval);
        if (result != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to join threads");
            return PAL_FALSE;
        }

        if (retval != contexts[i].expectedRetval) {
            palLog(nullptr, "Thread return value mismatch");
            return PAL_FALSE;
        }
    }

    for (uint32_t i = 0; i < THREAD_COUNT; i++) {
        if (!contexts[i].finished) {
            palLog(nullptr, "Thread failed to complete");
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static PalBool testThreadDetach(void)
{
    ThreadContext context = {0};
    if (palCreateMutex(nullptr, &context.mutex) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create mutex");
        return PAL_FALSE;
    }

    if (palCreateCondVar(nullptr, &context.condVar) != PAL_RESULT_SUCCESS) {
        palDestroyMutex(context.mutex);
        palLog(nullptr, "Failed to create condition variable");
        return PAL_FALSE;
    }

    PalThreadCreateInfo createInfo = {0};
    createInfo.entry = worker;
    createInfo.arg = &context;

    PalThread* thread = nullptr;
    if (palCreateThread(&createInfo, &thread) != PAL_RESULT_SUCCESS) {
        palDestroyCondVar(context.condVar);
        palDestroyMutex(context.mutex);
        palLog(nullptr, "Failed to create thread for detach");
        return PAL_FALSE;
    }

    palLockMutex(context.mutex);
    while (!context.finished) {
        palWaitCondVar(context.condVar, context.mutex);
    }
    palUnlockMutex(context.mutex);

    palSleep(20);
    palDetachThread(thread);

    palDestroyCondVar(context.condVar);
    palDestroyMutex(context.mutex);
    return PAL_TRUE;
}

static PalBool testGetCurrentThread(void)
{
    PalThread* threads[THREAD_COUNT] = {0};
    ThreadContext contexts[THREAD_COUNT] = {0};

    PalThreadCreateInfo createInfo = {0};
    createInfo.entry = worker;

    for (uint32_t i = 0; i < THREAD_COUNT; i++) {
        createInfo.arg = &contexts[i];

        PalResult result = palCreateThread(&createInfo, &threads[i]);
        if (result != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to create thread");
            return PAL_FALSE;
        }
    }

    for (uint32_t i = 0; i < THREAD_COUNT; i++) {
        PalResult result = palJoinThread(threads[i], nullptr);
        if (result != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to join thread");
            return PAL_FALSE;
        }
    }

    for (uint32_t i = 0; i < THREAD_COUNT; i++) {
        if (!contexts[i].finished) {
            palLog(nullptr, "Thread failed to complete");
            return PAL_FALSE;
        }

        if (contexts[i].actualHandle == nullptr || contexts[i].actualHandle != threads[i]) {
            palLog(nullptr, "palGetCurrentThread() returned mismatched handle");
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static PalBool testSleepAndYield(void)
{
    uint64_t freq = palGetPerformanceFrequency();
    uint64_t start = palGetPerformanceCounter();

    palYield();
    palSleep(30);

    uint64_t end = palGetPerformanceCounter();
    double elapsedMs = ((double)(end - start) / (double)freq) * 1000.0;

    // allow a small 3ms tolerance for OS timer resolution
    if (elapsedMs < 27.0) {
        palLog(nullptr, "palSleep returned too early");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testThreadFeatures(void)
{
    PalThreadFeatures features = palGetThreadFeatures();

    if (features & PAL_THREAD_FEATURE_STACK_SIZE) {
        ThreadContext context = {0};
        PalThreadCreateInfo createInfo = {0};
        createInfo.stackSize = 64 * 1024;
        createInfo.entry = worker;
        createInfo.arg = &context;

        PalThread* thread = nullptr;
        if (palCreateThread(&createInfo, &thread) != PAL_RESULT_SUCCESS) {
            palLog(nullptr, "Failed to create thread with custom stack size");
            return PAL_FALSE;
        }

        palJoinThread(thread, nullptr);
        if (!context.finished) {
            palLog(nullptr, "Custom stack size thread failed to complete");
            return PAL_FALSE;
        }
    }

    PalBool passed = PAL_FALSE;
    PalThreadCreateInfo createInfo = {0};
    createInfo.entry = featureWorker;
    createInfo.arg = &passed;

    PalThread* thread = nullptr;
    if (palCreateThread(&createInfo, &thread) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to create thread for feature checks");
        return PAL_FALSE;
    }

    if (palJoinThread(thread, nullptr) != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Failed to join feature worker thread");
        return PAL_FALSE;
    }

    return passed;
}

int main(void)
{
    palLog(nullptr, "Running thread test...");

    if (!testInvalidInputsAndAllocator()) {
        return -1;
    }

    if (!testThreadCreationAndJoin()) {
        return -1;
    }

    if (!testThreadDetach()) {
        return -1;
    }

    if (!testGetCurrentThread()) {
        return -1;
    }

    if (!testSleepAndYield()) {
        return -1;
    }

    if (!testThreadFeatures()) {
        return -1;
    }

    return 0;
}