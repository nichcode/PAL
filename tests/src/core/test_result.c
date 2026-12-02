#include "pal2/core/log.h"
#include "pal2/core/result.h"
#include <string.h>

#define MAX_RESULTS 4

typedef struct ResultInfo {
    PalResultCode code;
    PalResultSource source;
    uint32_t nativeCode;
} ResultInfo;

static PalBool testMakeAndUnpackResult(void)
{
    PalResult success = palMakeResult(PAL_RESULT_CODE_NONE, PAL_RESULT_SOURCE_NONE, 0);

    if (success != PAL_RESULT_SUCCESS) {
        palLog(nullptr, "Default result does not equal PAL_RESULT_SUCCESS");
        return PAL_FALSE;
    }

    ResultInfo resultInfos[MAX_RESULTS] = {
        {PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0},
        {PAL_RESULT_CODE_INVALID_HANDLE, PAL_RESULT_SOURCE_D3D12, 122},
        {PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 12882},
        {PAL_RESULT_CODE_DEVICE_LOST, PAL_RESULT_SOURCE_VULKAN, 122266}};

    for (int i = 0; i < MAX_RESULTS; i++) {
        ResultInfo* info = &resultInfos[i];
        PalResult result = palMakeResult(info->code, info->source, info->nativeCode);

        PalResultCode code = palGetResultCode(result);
        PalResultSource source = palGetResultSource(result);
        uint32_t nativeCode = palGetResultNativeCode(result);

        if (code != info->code || source != info->source || nativeCode != info->nativeCode) {
            palLog(nullptr, "Result values do not match");
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static PalBool testFormatResult(void)
{
    ResultInfo resultInfos[MAX_RESULTS] = {
        {PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0},
        {PAL_RESULT_CODE_INVALID_HANDLE, PAL_RESULT_SOURCE_D3D12, 122},
        {PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 12882},
        {PAL_RESULT_CODE_DEVICE_LOST, PAL_RESULT_SOURCE_VULKAN, 122266}};

    for (int i = 0; i < MAX_RESULTS; i++) {
        ResultInfo* info = &resultInfos[i];
        PalResult result = palMakeResult(info->code, info->source, info->nativeCode);

        char buffer[256] = {0};
        palFormatResult(result, sizeof(buffer), buffer);
        if (buffer[0] == '\0') {
            palLog(nullptr, "Formatted result string is empty");
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static PalBool testFormatNativeResult(void)
{
#ifdef _WIN32
    PalResult nativeResult = palMakeResult(
        PAL_RESULT_CODE_PLATFORM_FAILURE,
        PAL_RESULT_SOURCE_WIN32,
        5); // ERROR_ACCESS_DENIED
#else
    // clang-format off
    PalResult nativeResult = palMakeResult(
        PAL_RESULT_CODE_PLATFORM_FAILURE, 
        PAL_RESULT_SOURCE_POSIX,
        13); // EACCES
    // clang-format on
#endif // _WIN32

    char buffer[256] = {0};
    palFormatResult(nativeResult, sizeof(buffer), buffer);
    if (buffer[0] == '\0') {
        palLog(nullptr, "Formatted native result string is empty");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testFormatResultTruncation(void)
{
    PalResult result = palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);

    char fullBuffer[256] = {0};
    palFormatResult(result, sizeof(fullBuffer), fullBuffer);
    size_t fullLen = strlen(fullBuffer);

    if (fullLen <= 4) {
        palLog(nullptr, "Formatted result string unexpectedly short");
        return PAL_FALSE;
    }

    char smallBuffer[5];
    memset(smallBuffer, 'X', sizeof(smallBuffer));

    palFormatResult(result, sizeof(smallBuffer), smallBuffer);

    if (smallBuffer[sizeof(smallBuffer) - 1] != '\0') {
        palLog(nullptr, "Truncated result string is not null-terminated");
        return PAL_FALSE;
    }

    if (strlen(smallBuffer) != sizeof(smallBuffer) - 1) {
        palLog(nullptr, "Truncated result string length mismatch");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running result test...");

    if (!testMakeAndUnpackResult()) {
        return -1;
    }

    if (!testFormatResult()) {
        return -1;
    }

    if (!testFormatNativeResult()) {
        return -1;
    }

    if (!testFormatResultTruncation()) {
        return -1;
    }

    return 0;
}