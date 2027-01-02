
#include "event.h"
#include "helpers.h"
#include "pal2/event/event.h"

static PalBool eventStruct(void)
{
    FieldInfo fields[] = {
        {"data", {0, 8}, FIELD(PalEvent, data)},
        {"data2", {8, 8}, FIELD(PalEvent, data2)},
        {"userId", {16, 4}, FIELD(PalEvent, userId)},
        {"type", {20, 4}, FIELD(PalEvent, type)},
    };

    StructInfo info = {0};
    info.name = "PalEvent";
    info.fields = fields;
    info.fieldCount = ARRAY_SIZE(fields);
    info.expected.align = 8;
    info.expected.size = 24;
    info.expected.padding = 0;
    info.actual = STRUCT(PalEvent);

    return dumpStruct(&info);
}

PalBool eventStructs(void)
{
    if (!(g_DumpFlags & ABI_DUMP_QUICK)) {
        palLog(nullptr, "");
        palLog(nullptr, "===========================================");
        palLog(nullptr, "Event ABI Dump");
        palLog(nullptr, "===========================================");
        palLog(nullptr, "");
    }

    PalBool status = eventStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    status = eventQueueStruct();
    if (status == PAL_FALSE) {
        return PAL_FALSE;
    }

    return eventDriverCreateInfoStruct();
}