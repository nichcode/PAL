#include "pal2/core/log.h"
#include <string.h>

#define MAX_LOGGERS 4

typedef struct LoggerContext {
    PalBool triggered;
    char lastMsg[PAL_LOG_MSG_SIZE];
    PalLogger* recursiveLogger;
    uint32_t callCount;
} LoggerContext;

static void PAL_CALL onLogger(
    void* userData,
    const char* msg)
{
    LoggerContext* context = (LoggerContext*)userData;
    context->triggered = PAL_TRUE;
    context->callCount++;

    if (msg) {
        size_t len = strlen(msg);
        if (len >= PAL_LOG_MSG_SIZE) {
            len = PAL_LOG_MSG_SIZE - 1;
        }

        memcpy(context->lastMsg, msg, len);
        context->lastMsg[len] = '\0';
    }

    if (context->recursiveLogger) {
        palLog(context->recursiveLogger, "Recursive log message");
    }
}

static PalBool testCustomLoggers(void)
{
    LoggerContext contexts[MAX_LOGGERS] = {0};
    PalLogger loggers[MAX_LOGGERS] = {0};

    for (uint32_t i = 0; i < MAX_LOGGERS; i++) {
        contexts[i].triggered = PAL_FALSE;
        loggers[i].callback = onLogger;
        loggers[i].userData = &contexts[i];
    }

    for (uint32_t i = 0; i < MAX_LOGGERS; i++) {
        palLog(&loggers[i], "This is directed to a logger");
    }

    for (uint32_t i = 0; i < MAX_LOGGERS; i++) {
        if (!contexts[i].triggered) {
            palLog(nullptr, "A logger was not triggered");
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static PalBool testFormattedMessage(void)
{
    LoggerContext context = {0};
    PalLogger logger = {
        .callback = onLogger,
        .userData = &context,
    };

    palLog(&logger, "Value: %d, Text: %s", 42, "ok");

    if (!context.triggered) {
        palLog(nullptr, "Logger was not triggered");
        return PAL_FALSE;
    }

    if (strcmp(context.lastMsg, "Value: 42, Text: ok") != 0) {
        palLog(nullptr, "Formatted log message mismatch");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testMessageTruncation(void)
{
    LoggerContext context = {0};
    PalLogger logger = {
        .callback = onLogger,
        .userData = &context,
    };

    char oversized[PAL_LOG_MSG_SIZE + 128];
    memset(oversized, 'A', sizeof(oversized) - 1);
    oversized[sizeof(oversized) - 1] = '\0';

    palLog(&logger, "%s", oversized);

    if (!context.triggered) {
        palLog(nullptr, "Logger was not triggered");
        return PAL_FALSE;
    }

    if (strlen(context.lastMsg) != PAL_LOG_MSG_SIZE - 1) {
        palLog(nullptr, "Oversized log message was not truncated to PAL_LOG_MSG_SIZE");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testRecursiveCustomLoggerGuard(void)
{
    LoggerContext context = {0};
    PalLogger logger = {
        .callback = onLogger,
        .userData = &context,
    };
    context.recursiveLogger = &logger;

    palLog(&logger, "Outer log message");

    if (context.callCount != 1) {
        palLog(nullptr, "Recursive custom logger was not discarded");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running log test...");

    if (!testCustomLoggers()) {
        return -1;
    }

    if (!testFormattedMessage()) {
        return -1;
    }

    if (!testMessageTruncation()) {
        return -1;
    }

    if (!testRecursiveCustomLoggerGuard()) {
        return -1;
    }

    return 0;
}