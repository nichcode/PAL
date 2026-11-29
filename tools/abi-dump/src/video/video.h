
#ifndef ABI_DUMP_VIDEO_H
#define ABI_DUMP_VIDEO_H

#include "helpers.h"

PalBool monitorInfoStruct(void);
PalBool monitorModeStruct(void);
PalBool flashInfoStruct(void);
PalBool iconCreateInfoStruct(void);
PalBool cursorCreateInfoStruct(void);

PalBool windowHandleInfoStruct(void);
PalBool windowCreateInfoStruct(void);
PalBool videoDriverStruct(void);

#endif // ABI_DUMP_VIDEO_H