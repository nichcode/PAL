#include "pal2/core/log.h"
#include "pal2/system/platform.h"
#include <string.h>

static const char* platformTypeToString(PalPlatformType type)
{
    switch (type) {
    case PAL_PLATFORM_TYPE_WINDOWS:
        return "Windows";

    case PAL_PLATFORM_TYPE_LINUX:
        return "Linux";

    case PAL_PLATFORM_TYPE_MACOS:
        return "MacOS";

    case PAL_PLATFORM_TYPE_ANDROID:
        return "Android";

    case PAL_PLATFORM_TYPE_IOS:
        return "iOS";
    }

    return "Unknown";
}

static const char* platformAPITypeToString(PalPlatformApiType type)
{
    switch (type) {
    case PAL_PLATFORM_API_TYPE_WIN32:
        return "Win32";

    case PAL_PLATFORM_API_TYPE_WAYLAND:
        return "Wayland";

    case PAL_PLATFORM_API_TYPE_X11:
        return "X11";

    case PAL_PLATFORM_API_TYPE_COCOA:
        return "Cocoa";

    case PAL_PLATFORM_API_TYPE_ANDRIOD:
        return "Android";

    case PAL_PLATFORM_API_TYPE_UIKIT:
        return "UIKit";

    case PAL_PLATFORM_API_TYPE_HEADLESS:
        return "Headless";
    }

    return "Unknown";
}

static PalBool testNullInput(void)
{
    /* Should safely no-op without crashing */
    palGetPlatformInfo(nullptr);
    return PAL_TRUE;
}

static PalBool testInspectPlatformInfo(void)
{
    PalPlatformInfo info;
    memset(&info, 0xFF, sizeof(PalPlatformInfo));

    palGetPlatformInfo(&info);

    /* Log human-readable specs first so maintainers can visually verify even on failure */
    palLog(nullptr, "Platform: %s", platformTypeToString(info.type));
    palLog(nullptr, " Name: %s", info.name);
    palLog(nullptr, " API: %s", platformAPITypeToString(info.apiType));
    palLog(nullptr, " Total RAM: %u MB", info.totalRAM);
    palLog(nullptr, " Total Disk: %u GB", info.totalMemory);

    palLog(nullptr, " Version: (%u.%u.%u)", info.version.major, info.version.minor, info.version.build);

    /* Structural sanity assertions after printing so logs remain visible */
    if (info.type == PAL_PLATFORM_TYPE_UNKNOWN || info.type >= PAL_PLATFORM_TYPE_COUNT) {
        palLog(nullptr, "Invalid or unknown platform type");
        return PAL_FALSE;
    }

    if (info.apiType >= PAL_PLATFORM_API_TYPE_COUNT) {
        palLog(nullptr, "Invalid platform API type");
        return PAL_FALSE;
    }

    if (info.totalRAM == 0 || info.totalMemory == 0) {
        palLog(nullptr, "Total RAM or total disk space reported as 0");
        return PAL_FALSE;
    }

    if (memchr(info.name, '\0', sizeof(info.name)) == nullptr || info.name[0] == '\0') {
        palLog(nullptr, "Platform name is empty or not null-terminated");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running system platform itest...");

    if (!testNullInput()) {
        return -1;
    }

    if (!testInspectPlatformInfo()) {
        return -1;
    }

    return 0;
}