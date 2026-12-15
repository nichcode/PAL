
#include "helpers.h"
#include "video.h"
#include "pal2/video/init.h"

static PalBool videoDriverStruct(void)
{
    FieldInfo fields[] = {
        {"features", {0, 8}, FIELD(PalVideoDriver, features)},
        {"type", {8, 4}, FIELD(PalVideoDriver, type)},
        {"id", {12, 4}, FIELD(PalVideoDriver, id)},
    };

    StructInfo info = {0};
    info.name = "PalVideoDriver";
    info.fields = fields;
    info.fieldCount = ARRAY_SIZE(fields);
    info.expected.align = 8;
    info.expected.size = 16;
    info.expected.padding = 0;
    info.actual = STRUCT(PalVideoDriver);

    return dumpStruct(&info);
}

PalBool videoStructs(void)
{
    if (!(g_DumpFlags & ABI_DUMP_QUICK)) {
        palLog(nullptr, "");
        palLog(nullptr, "===========================================");
        palLog(nullptr, "Video ABI Dump");
        palLog(nullptr, "===========================================");
        palLog(nullptr, "");
    }

    PalBool status = monitorInfoStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    status = monitorModeStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    status = flashInfoStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    status = iconCreateInfoStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    status = cursorCreateInfoStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    status = windowHandleInfoStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    status = windowCreateInfoStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    return videoDriverStruct();
}