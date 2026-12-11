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

#include "pal2/graphics/format.h"
#include "platform.h"

void PAL_CALL palEnumerateFormats(
    PalAdapter* adapter,
    uint32_t* count,
    PalFormatInfo* formats)
{
    ASSERT(adapter != nullptr, "adapter parameter is nullptr");
    ASSERT(count != nullptr, "count parameter is nullptr");
    ASSERT(formats == nullptr || *count > 0, "formats parameter is not nullptr but *count is 0");

    adapter->backend->vtbl1->enumerateFormats(adapter, count, formats);
}

PalBool PAL_CALL palIsFormatSupported(
    PalAdapter* adapter,
    PalFormat format)
{
    ASSERT(adapter != nullptr, "adapter parameter is nullptr");

    if (format == PAL_FORMAT_UNDEFINED || format >= PAL_FORMAT_COUNT) {
        return PAL_FALSE;
    }

    return adapter->backend->vtbl1->isFormatSupported(adapter, format);
}

PalImageUsages PAL_CALL palQueryFormatImageUsages(
    PalAdapter* adapter,
    PalFormat format)
{
    ASSERT(adapter != nullptr, "adapter parameter is nullptr");

    if (format == PAL_FORMAT_UNDEFINED || format >= PAL_FORMAT_COUNT) {
        return 0;
    }

    return adapter->backend->vtbl1->queryFormatImageUsages(adapter, format);
}

PalSampleCount PAL_CALL palQueryFormatSampleCount(
    PalAdapter* adapter,
    PalFormat format)
{
    ASSERT(adapter != nullptr, "adapter parameter is nullptr");

    if (format == PAL_FORMAT_UNDEFINED || format >= PAL_FORMAT_COUNT) {
        return PAL_SAMPLE_COUNT_1;
    }

    return adapter->backend->vtbl1->queryFormatSampleCount(adapter, format);
}