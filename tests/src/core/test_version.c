#include "pal2/core/log.h"
#include "pal2/core/version.h"
#include <stdio.h>
#include <string.h>

static PalBool testVersionConsistency(void)
{
    PalVersion version = {0};
    palGetVersion(&version);

    const char* versionStr = palGetVersionString();
    if (!versionStr || versionStr[0] == '\0') {
        palLog(nullptr, "Version string is null or empty");
        return PAL_FALSE;
    }

    char expected[64] = {0};
    snprintf(expected, sizeof(expected), "%u.%u.%u", version.major, version.minor, version.build);

    if (strcmp(versionStr, expected) != 0) {
        palLog(nullptr, "Version string does not match struct version");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running version test...");

    if (!testVersionConsistency()) {
        return -1;
    }

    return 0;
}