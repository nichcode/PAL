
#include "opengl.h"
#include "pal2/opengl/init.h"

static PalBool openglInfoStruct(void)
{
    FieldInfo fields[] = {
        {"extensions", {0, 8}, FIELD(PalGLInfo, extensions)},
        {"major", {8, 4}, FIELD(PalGLInfo, major)},
        {"minor", {12, 4}, FIELD(PalGLInfo, minor)},
        {"backend", {16, 4}, FIELD(PalGLInfo, backend)},
        {"api", {20, 4}, FIELD(PalGLInfo, api)},
        {"vendor", {24, 32}, FIELD(PalGLInfo, vendor)},
        {"graphicsCard", {56, 64}, FIELD(PalGLInfo, graphicsCard)},
        {"version", {120, 64}, FIELD(PalGLInfo, version)},
    };

    StructInfo info = {0};
    info.name = "PalGLInfo";
    info.fields = fields;
    info.fieldCount = ARRAY_SIZE(fields);
    info.expected.align = 8;
    info.expected.size = 184;
    info.expected.padding = 0;
    info.actual = STRUCT(PalGLInfo);

    return dumpStruct(&info);
}

PalBool openglStructs(void)
{
    if (!(g_DumpFlags & ABI_DUMP_QUICK)) {
        palLog(nullptr, "");
        palLog(nullptr, "===========================================");
        palLog(nullptr, "Opengl ABI Dump");
        palLog(nullptr, "===========================================");
        palLog(nullptr, "");
    }

    PalBool status = openglInfoStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    status = openglFBConfigStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    status = openglWindowStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    return contextCreateInfoStruct();
}