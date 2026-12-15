/**
 * Copyright (C) 2025-2026 Nicholas Agbo <agbonicholas04@gmail.com>
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include "pal2/core/memory.h"
#include "backend_core.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void PAL_CALL palLog(
    const PalLogger* logger,
    const char* fmt,
    ...)
{
    if (!fmt) {
        return;
    }

    if (logger && !logger->callback) {
        return;
    }

    backendCreateLogTLS();

    LogTLSData* data = backendGetLogTLSData();
    if (!data) {
        data = palAllocate(nullptr, sizeof(LogTLSData), 0);
        if (!data) {
            return;
        }
        memset(data, 0, sizeof(LogTLSData));
        if (!backendSetLogTLSData(data)) {
            palFree(nullptr, data);
            return;
        }
    }

    if (logger) {
        if (data->isLogging) {
            return;
        }

        va_list argPtr;
        va_start(argPtr, fmt);
        formatMsgArgs(fmt, argPtr, data->tmp, PAL_LOG_MSG_SIZE);
        va_end(argPtr);

        data->isLogging = PAL_TRUE;
        logger->callback(logger->userData, data->tmp);
        data->isLogging = PAL_FALSE;

    } else {
        char fallbackBuf[PAL_LOG_MSG_SIZE];
        char* outBuf = data->isLogging ? fallbackBuf : data->tmp;

        va_list argPtr;
        va_start(argPtr, fmt);
        formatMsgArgs(fmt, argPtr, outBuf, PAL_LOG_MSG_SIZE);
        va_end(argPtr);

        (void)fprintf(stdout, "%s\n", outBuf);
        (void)fflush(stdout);
    }
}