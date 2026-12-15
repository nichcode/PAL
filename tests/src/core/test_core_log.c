#include "pal2/core/log.h"
#include <string.h>

#define MAX_LOGGERS 4

typedef struct LoggerContext {
    PalBool triggered;
    char lastMsg[PAL_LOG_MSG_SIZE];
    PalLogger* recursiveLogger;
    PalBool logToDefaultInCallback;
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

    if (context->logToDefaultInCallback) {
        palLog(nullptr, "Default log inside custom callback");
    }

    if (context->recursiveLogger) {
        palLog(context->recursiveLogger, "Recursive log message");
    }
}

static PalBool testInvalidInputs(void)
{
    LoggerContext context = {0};
    PalLogger validLogger = {
        .callback = onLogger,
        .userData = &context,
    };

    /* Null format string must not crash or trigger callback */
    palLog(nullptr, nullptr);
    palLog(&validLogger, nullptr);

    if (context.triggered) {
        palLog(nullptr, "Logger should not be triggered when fmt is nullptr");
        return PAL_FALSE;
    }

    /* logger with null callback must not crash */
    PalLogger emptyLogger = {
        .callback = nullptr,
        .userData = nullptr,
    };

    palLog(&emptyLogger, "Message to null callback");

    return PAL_TRUE;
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

static PalBool testFormattedAndEmptyMessage(void)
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

    /* empty string format should still invoke the callback with "" */
    context.triggered = PAL_FALSE;
    context.lastMsg[0] = 'X';
    palLog(&logger, "");

    if (!context.triggered || context.lastMsg[0] != '\0') {
        palLog(nullptr, "Empty formatted message failed");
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
    LoggerContext contextA = {0};
    LoggerContext contextB = {0};

    PalLogger loggerA = {
        .callback = onLogger,
        .userData = &contextA,
    };

    PalLogger loggerB = {
        .callback = onLogger,
        .userData = &contextB,
    };

    /* self-recursion must be discarded */
    contextA.recursiveLogger = &loggerA;
    palLog(&loggerA, "Outer log message");

    if (contextA.callCount != 1) {
        palLog(nullptr, "Self-recursive custom logger was not discarded");
        return PAL_FALSE;
    }

    /* cross-logger recursion (A -> B) must also be discarded */
    contextA.callCount = 0;
    contextA.recursiveLogger = &loggerB;
    palLog(&loggerA, "Cross-recursive log message");

    if (contextA.callCount != 1 || contextB.callCount != 0) {
        palLog(nullptr, "Cross-recursive custom logger was not discarded");
        return PAL_FALSE;
    }

    /* default logger inside a custom callback must be allowed */
    contextA.callCount = 0;
    contextA.recursiveLogger = nullptr;
    contextA.logToDefaultInCallback = PAL_TRUE;
    palLog(&loggerA, "Custom log with nested default log");

    if (contextA.callCount != 1) {
        palLog(nullptr, "Custom logger failed when nesting default logger");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running core log test...");

    if (!testInvalidInputs()) {
        return -1;
    }

    if (!testCustomLoggers()) {
        return -1;
    }

    if (!testFormattedAndEmptyMessage()) {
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