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

#include "pal2/graphics/sbt.h"
#include "platform.h"

PalResult PAL_CALL palCreateShaderBindingTable(
    PalDevice* device,
    const PalShaderBindingTableCreateInfo* info,
    PalShaderBindingTable** sbt)
{
    if (!device || !info || !sbt || !info->rayTracingPipeline || info->recordCount == 0 || !info->records) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!device->backend->vtbl1->createShaderBindingTable) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = PAL_RESULT_SUCCESS;
    PalShaderBindingTable* backendSbt = nullptr;
    result = device->backend->vtbl1->createShaderBindingTable(device, info, &backendSbt);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendSbt->backend = device->backend;
    *sbt = backendSbt;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyShaderBindingTable(PalShaderBindingTable* sbt)
{
    if (!sbt) {
        return;
    }

    sbt->backend->vtbl1->destroyShaderBindingTable(sbt);
}

void PAL_CALL palUpdateShaderBindingTable(
    PalShaderBindingTable* sbt,
    uint32_t count,
    const PalShaderBindingTableRecordInfo* infos)
{
    ASSERT(sbt != nullptr, "sbt parameter is nullptr");
    ASSERT(infos != nullptr, "infos parameter is nullptr");

    if (count == 0) {
        return;
    }

    sbt->backend->vtbl1->updateShaderBindingTable(sbt, count, infos);
}