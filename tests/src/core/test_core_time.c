#define _POSIX_C_SOURCE 200112L

#include "pal2/core/log.h"
#include "pal2/core/time.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static void sleepMs(uint32_t ms)
{
    Sleep(ms);
}
#else
#include <time.h>
static void sleepMs(uint32_t ms)
{
    struct timespec ts = {0};
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, nullptr);
}
#endif // _WIN32

typedef struct Timer {
    uint64_t frequency;
    uint64_t startTime;
} Timer;

static inline double getTime(Timer* timer)
{
    uint64_t now = palGetPerformanceCounter();
    return (double)(now - timer->startTime) / (double)timer->frequency;
}

static PalBool testPerformanceFrequency(void)
{
    uint64_t frequency1 = palGetPerformanceFrequency();
    if (frequency1 == 0) {
        palLog(nullptr, "Performance frequency is 0");
        return PAL_FALSE;
    }

    uint64_t frequency2 = palGetPerformanceFrequency();
    if (frequency1 != frequency2) {
        palLog(nullptr, "Performance frequency is not constant");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testPerformanceCounterMonotonic(void)
{
    uint64_t frequency = palGetPerformanceFrequency();
    if (frequency == 0) {
        palLog(nullptr, "Performance frequency is 0");
        return PAL_FALSE;
    }

    /* Back-to-back calls must never go backwards */
    uint64_t rawStart = palGetPerformanceCounter();
    uint64_t rawLast = palGetPerformanceCounter();
    if (rawLast < rawStart) {
        palLog(nullptr, "Raw performance counter moved backwards on consecutive calls");
        return PAL_FALSE;
    }

    Timer timer = {0};
    timer.frequency = frequency;
    timer.startTime = rawStart;

    double elapsed = 0.0;
    uint64_t iterations = 0;

    while (elapsed < 0.05) {
        uint64_t rawNow = palGetPerformanceCounter();
        if (rawNow < rawLast) {
            palLog(nullptr, "Raw performance counter moved backwards");
            return PAL_FALSE;
        }

        rawLast = rawNow;
        elapsed = (double)(rawNow - timer.startTime) / (double)timer.frequency;
        iterations++;
    }

    if (rawLast <= rawStart || iterations == 0) {
        palLog(nullptr, "Performance counter did not advance");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testCounterFrequencyUnitAlignment(void)
{
    uint64_t frequency = palGetPerformanceFrequency();
    if (frequency == 0) {
        palLog(nullptr, "Performance frequency is 0");
        return PAL_FALSE;
    }

    Timer timer = {0};
    timer.frequency = frequency;
    timer.startTime = palGetPerformanceCounter();

    /* sleep 50ms to verify counter ticks and frequency share the same time unit */
    sleepMs(50);
    double measured = getTime(&timer);

    if (measured < 0.025 || measured > 0.500) {
        palLog(nullptr, "Performance counter unit does not match frequency");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running core time test...");

    if (!testPerformanceFrequency()) {
        return -1;
    }

    if (!testPerformanceCounterMonotonic()) {
        return -1;
    }

    if (!testCounterFrequencyUnitAlignment()) {
        return -1;
    }

    return 0;
}