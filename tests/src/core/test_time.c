#include "pal2/core/log.h"
#include "pal2/core/time.h"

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
    Timer timer = {0};
    timer.frequency = palGetPerformanceFrequency();
    if (timer.frequency == 0) {
        palLog(nullptr, "Performance frequency is 0");
        return PAL_FALSE;
    }

    timer.startTime = palGetPerformanceCounter();

    double startTime = getTime(&timer);
    double lastTime = startTime;
    double elapsed = 0.0;
    uint64_t iterations = 0;

    while (elapsed < 0.05) {
        double now = getTime(&timer);
        if (now < lastTime) {
            palLog(nullptr, "Performance counter moved backwards");
            return PAL_FALSE;
        }

        lastTime = now;
        elapsed = now - startTime;
        iterations++;
    }

    if (iterations == 0) {
        palLog(nullptr, "Performance counter did not advance");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running time test...");

    if (!testPerformanceFrequency()) {
        return -1;
    }

    if (!testPerformanceCounterMonotonic()) {
        return -1;
    }

    return 0;
}