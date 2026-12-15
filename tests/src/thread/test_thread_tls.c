#include "pal2/core/log.h"
#include "pal2/thread/thread.h"
#include "pal2/thread/tls.h"

#define THREAD_COUNT 4

typedef struct ThreadData {
    PalBool tlsDestructorCalled;
    PalBool getMatched;
    PalTLSId tlsId;
} ThreadData;

typedef struct TLSData {
    ThreadData* threadData;
} TLSData;

static void PAL_CALL tlsDestructor(void* userData)
{
    if (!userData) {
        return;
    }

    TLSData* data = userData;
    data->threadData->tlsDestructorCalled = PAL_TRUE;
    palFree(nullptr, data);
}

static void PAL_CALL nullCheckDestructor(void* userData)
{
    if (userData) {
        PalBool* called = userData;
        *called = PAL_TRUE;
    }
}

static void* PAL_CALL worker(void* arg)
{
    ThreadData* threadData = arg;

    if (palGetTLS(threadData->tlsId) != nullptr) {
        return nullptr;
    }

    TLSData* tlsData = palAllocate(nullptr, sizeof(TLSData), 0);
    if (!tlsData) {
        palLog(nullptr, "Failed to allocate memory");
        return nullptr;
    }

    tlsData->threadData = threadData;
    palSetTLS(threadData->tlsId, tlsData);

    if (palGetTLS(threadData->tlsId) == tlsData) {
        threadData->getMatched = PAL_TRUE;
    }

    return nullptr;
}

static PalBool testInvalidAndNullDestructor(void)
{
    int dummy = 42;

    /* PalTLSId(0) is invalid and must safely return nullptr / no-op */
    if (palGetTLS(0) != nullptr) {
        palLog(nullptr, "Expected nullptr from palGetTLS(0)");
        return PAL_FALSE;
    }

    palSetTLS(0, &dummy);
    palDestroyTLS(0);

    /* Creating a TLS slot with nullptr destructor must succeed and work cleanly */
    PalTLSId tlsID = palCreateTLS(nullptr);
    if (tlsID == 0) {
        palLog(nullptr, "Failed to create TLS with nullptr destructor");
        return PAL_FALSE;
    }

    if (palGetTLS(tlsID) != nullptr) {
        palDestroyTLS(tlsID);
        palLog(nullptr, "Expected initial TLS value to be nullptr");
        return PAL_FALSE;
    }

    palSetTLS(tlsID, &dummy);
    if (palGetTLS(tlsID) != &dummy) {
        palDestroyTLS(tlsID);
        palLog(nullptr, "palGetTLS did not return expected value for null-destructor TLS");
        return PAL_FALSE;
    }

    palSetTLS(tlsID, nullptr);
    palDestroyTLS(tlsID);
    return PAL_TRUE;
}

static PalBool testTlsSetAndGet(void)
{
    PalTLSId tlsID = palCreateTLS(tlsDestructor);
    if (tlsID == 0) {
        palLog(nullptr, "Failed to create TLS");
        return PAL_FALSE;
    }

    PalThread* threads[THREAD_COUNT] = {0};
    ThreadData* threadData = palAllocate(nullptr, sizeof(ThreadData) * THREAD_COUNT, 0);
    if (!threadData) {
        palDestroyTLS(tlsID);
        palLog(nullptr, "Failed to allocate memory");
        return PAL_FALSE;
    }

    PalThreadCreateInfo createInfo = {0};
    createInfo.entry = worker;

    for (uint32_t i = 0; i < THREAD_COUNT; i++) {
        threadData[i].tlsId = tlsID;
        threadData[i].tlsDestructorCalled = PAL_FALSE;
        threadData[i].getMatched = PAL_FALSE;
        createInfo.arg = &threadData[i];

        if (palCreateThread(&createInfo, &threads[i]) != PAL_RESULT_SUCCESS) {
            palFree(nullptr, threadData);
            palDestroyTLS(tlsID);
            palLog(nullptr, "Failed to create thread");
            return PAL_FALSE;
        }
    }

    for (uint32_t i = 0; i < THREAD_COUNT; i++) {
        if (palJoinThread(threads[i], nullptr) != PAL_RESULT_SUCCESS) {
            palFree(nullptr, threadData);
            palDestroyTLS(tlsID);
            palLog(nullptr, "Failed to join thread");
            return PAL_FALSE;
        }
    }

    palDestroyTLS(tlsID);

    for (uint32_t i = 0; i < THREAD_COUNT; i++) {
        if (!threadData[i].getMatched) {
            palFree(nullptr, threadData);
            palLog(nullptr, "palGetTLS() did not return expected value");
            return PAL_FALSE;
        }

        if (!threadData[i].tlsDestructorCalled) {
            palFree(nullptr, threadData);
            palLog(nullptr, "TLS destructor was not called");
            return PAL_FALSE;
        }
    }

    palFree(nullptr, threadData);
    return PAL_TRUE;
}

static PalBool testTlsNullValue(void)
{
    PalBool destructorCalled = PAL_FALSE;
    PalTLSId tlsID = palCreateTLS(nullCheckDestructor);
    if (tlsID == 0) {
        palLog(nullptr, "Failed to create TLS");
        return PAL_FALSE;
    }

    palSetTLS(tlsID, &destructorCalled);
    palSetTLS(tlsID, nullptr);
    palDestroyTLS(tlsID);

    if (destructorCalled) {
        palLog(nullptr, "TLS destructor was called for nullptr value");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running thread tls test...");

    if (!testInvalidAndNullDestructor()) {
        return -1;
    }

    if (!testTlsSetAndGet()) {
        return -1;
    }

    if (!testTlsNullValue()) {
        return -1;
    }

    return 0;
}