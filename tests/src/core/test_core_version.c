#include "pal2/core/log.h"
#include "pal2/core/version.h"
#include <stdio.h>
#include <string.h>

static PalBool testNullInput(void)
{
    /* should safely no-op without crashing */
    palGetVersion(nullptr);
    return PAL_TRUE;
}

static PalBool testVersionConsistency(void)
{
    PalVersion version = {UINT32_MAX, UINT32_MAX, UINT32_MAX};
    palGetVersion(&version);

    if (version.major < 2) {
        palLog(nullptr, "Unexpected major version (expected >= 2)");
        return PAL_FALSE;
    }

    const char* versionStr1 = palGetVersionString();
    const char* versionStr2 = palGetVersionString();
    if (!versionStr1 || versionStr1[0] == '\0') {
        palLog(nullptr, "Version string is null or empty");
        return PAL_FALSE;
    }

    if (versionStr1 != versionStr2 && strcmp(versionStr1, versionStr2) != 0) {
        palLog(nullptr, "palGetVersionString returned inconsistent strings");
        return PAL_FALSE;
    }

    char expected[64] = {0};
    snprintf(expected, sizeof(expected), "%u.%u.%u", version.major, version.minor, version.build);

    if (strcmp(versionStr1, expected) != 0) {
        palLog(nullptr, "Version string does not match struct version");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running core version test...");

    if (!testNullInput()) {
        return -1;
    }

    if (!testVersionConsistency()) {
        return -1;
    }

    return 0;
}