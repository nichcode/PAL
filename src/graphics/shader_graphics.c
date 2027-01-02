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

#include "backend_graphics.h"
#include "pal2/core/library.h"
#include "pal2/graphics/shader.h"

#ifdef _WIN32
#define DXIL_LIB_NAME "dxcompiler.dll"
#define DXBC_LIB_NAME "d3dcompiler_47.dll"
#else
#define DXIL_LIB_NAME "libdxcompiler.so"
#define DXBC_LIB_NAME ""
#endif // _WIN32

PalResult PAL_CALL palCreateShader(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** shader)
{
    if (!device || !info || !shader) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!info->code || info->codeSize == 0 || info->entryCount == 0 || !info->entries) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    for (uint32_t i = 0; i < info->entryCount; i++) {
        if (!info->entries[i].entryName || info->entries[i].entryName[0] == '\0' ||
            info->entries[i].stage == PAL_SHADER_STAGE_UNDEFINED || info->entries[i].stage >= PAL_SHADER_STAGE_COUNT) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }
    }

    PalShader* backendShader = nullptr;
    PalResult result = PAL_RESULT_SUCCESS;
    result = device->backend->vtbl1->createShader(device, info, &backendShader);
    if (result != PAL_RESULT_SUCCESS) {
        return result;
    }

    backendShader->backend = device->backend;
    *shader = backendShader;

    return PAL_RESULT_SUCCESS;
}

void PAL_CALL palDestroyShader(PalShader* shader)
{
    if (!shader) {
        return;
    }

    shader->backend->vtbl1->destroyShader(shader);
}

void PAL_CALL palQueryMeshShaderCapabilities(
    PalDevice* device,
    PalMeshShaderCapabilities* caps)
{
    device->backend->vtbl1->queryMeshShaderCapabilities(device, caps);
}

PalBool PAL_CALL palHasBuiltinShaderReflector(PalShaderFormats format)
{
    if (!g_GraphicsInitialized || format == 0 || (format & (format - 1)) != 0) {
        return PAL_FALSE;
    }

    if (format == PAL_SHADER_FORMAT_SPIRV) {
        return PAL_TRUE;
    }

    if (format == PAL_SHADER_FORMAT_DXIL) {
        PalLibrary* tmp = palLoadLibrary(DXIL_LIB_NAME);
        if (tmp) {
            palFreeLibrary(tmp);
            return PAL_TRUE;
        }
        return PAL_FALSE;
    }

    if (format == PAL_SHADER_FORMAT_DXBC) {
        PalLibrary* tmp = palLoadLibrary(DXBC_LIB_NAME);
        if (tmp) {
            palFreeLibrary(tmp);
            return PAL_TRUE;
        }
        return PAL_FALSE;
    }

    return PAL_FALSE;
}

PalResult PAL_CALL palReflectShader(
    PalAdapter* adapter,
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info)
{
    if (!g_GraphicsInitialized) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!adapter || !code || !entryName || !info || codeSize == 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (stage == PAL_SHADER_STAGE_UNDEFINED || stage >= PAL_SHADER_STAGE_COUNT) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = builtinShaderReflector(code, codeSize, entryName, stage, info);
    if (result != palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0)) {
        return result;
    }

    if (!adapter->backend->vtbl3 || !adapter->backend->vtbl3->reflectShader) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    return adapter->backend->vtbl3->reflectShader(adapter, code, codeSize, entryName, stage, info);
}