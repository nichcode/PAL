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

#include "debug_helper.h"
#include "pal2/graphics/format.h"

void PAL_CALL enumerateFormatsDebug(
    PalAdapter* adapter,
    uint32_t* count,
    PalFormatInfo* formats)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    PalAdapter* inner = adapterDebug->base.inner;
    inner->backend->vtbl1->enumerateFormats(inner, count, formats);
}

PalBool PAL_CALL isFormatSupportedDebug(
    PalAdapter* adapter,
    PalFormat format)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    PalAdapter* inner = adapterDebug->base.inner;
    return inner->backend->vtbl1->isFormatSupported(inner, format);
}

PalImageUsages PAL_CALL queryFormatImageUsagesDebug(
    PalAdapter* adapter,
    PalFormat format)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    PalAdapter* inner = adapterDebug->base.inner;
    return inner->backend->vtbl1->queryFormatImageUsages(inner, format);
}

PalSampleCount PAL_CALL queryFormatSampleCountDebug(
    PalAdapter* adapter,
    PalFormat format)
{
    AdapterDebug* adapterDebug = (AdapterDebug*)adapter;
    PalAdapter* inner = adapterDebug->base.inner;
    return inner->backend->vtbl1->queryFormatSampleCount(inner, format);
}