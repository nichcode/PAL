
#include "helpers.h"
#include "pal2/graphics/vtable3.h"

PalBool graphicsBackendVtable3Struct(void)
{
    FieldInfo fields[] = {
        { "vtable2", {0, 8}, FIELD(PalGraphicsBackendVtable3, vtable2) },
        { "getNativeHandleCapabilities", {8, 8}, FIELD(PalGraphicsBackendVtable3, getNativeHandleCapabilities) },
        { "getNativeHandle", {16, 8}, FIELD(PalGraphicsBackendVtable3, getNativeHandle) },
        { "reflectShader", {24, 8}, FIELD(PalGraphicsBackendVtable3, reflectShader) },
    };

    StructInfo info = {0};
    info.name = "PalGraphicsBackendVtable3";
    info.fields = fields;
    info.fieldCount = ARRAY_SIZE(fields);
    info.expected.align = 8;
    info.expected.size = 32;
    info.expected.padding = 0;
    info.actual = STRUCT(PalGraphicsBackendVtable3);

    return dumpStruct(&info);
}