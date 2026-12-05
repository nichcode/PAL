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

#include "d3d12_helper.h"
#include "pal2/graphics/shader.h"

#if PAL_HAS_D3D12_BACKEND

/* =========================================================================
 * Helper
 * ========================================================================= */

static void convertToWchar(
    const char* src,
    wchar_t dst[PAL_SHADER_ENTRY_NAME_SIZE])
{
    int i = 0;
    for (; i < PAL_SHADER_ENTRY_NAME_SIZE - 1 && src[i]; i++) {
        dst[i] = (wchar_t)src[i];
    }
    dst[i] = L'\0';
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createShaderD3D12(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** shader)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    ShaderD3D12* shaderDx = nullptr;
    void* bytecode = nullptr;

    if (!checkShaderStageSupport(deviceDx->features, info)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    shaderDx = palAllocate(g_D3D12.allocator, sizeof(ShaderD3D12), 0);
    if (!shaderDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(shaderDx, 0, sizeof(ShaderD3D12));

    bytecode = palAllocate(g_D3D12.allocator, info->codeSize, 0);
    if (!bytecode) {
        palFree(g_D3D12.allocator, shaderDx);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    shaderDx->entries = palAllocate(g_D3D12.allocator, sizeof(ShaderEntry) * info->entryCount, 0);
    if (!shaderDx->entries) {
        palFree(g_D3D12.allocator, bytecode);
        palFree(g_D3D12.allocator, shaderDx);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    for (uint32_t i = 0; i < info->entryCount; i++) {
        ShaderEntry* entry = &shaderDx->entries[i];
        convertToWchar(info->entries[i].entryName, entry->entryName);
        entry->patchControlPoints = info->entries[i].patchControlPoints;
        entry->stage = info->entries[i].stage;
    }

    memcpy(bytecode, info->code, info->codeSize);
    shaderDx->byteCode.pShaderBytecode = bytecode;
    shaderDx->byteCode.BytecodeLength = info->codeSize;

    shaderDx->entryCount = info->entryCount;
    *shader = (PalShader*)shaderDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyShaderD3D12(PalShader* shader)
{
    ShaderD3D12* shaderDx = (ShaderD3D12*)shader;
    palFree(g_D3D12.allocator, (void*)shaderDx->byteCode.pShaderBytecode);
    palFree(g_D3D12.allocator, shaderDx->entries);
    palFree(g_D3D12.allocator, shaderDx);
}

void PAL_CALL queryMeshShaderCapabilitiesD3D12(
    PalDevice* device,
    PalMeshShaderCapabilities* caps)
{
    (void)device;

    caps->maxOutputPrimitives = 256;
    caps->maxOutputVertices = 256;
    caps->maxWorkGroupInvocations = 128;
    caps->maxTaskWorkGroupInvocations = 128;

    caps->maxWorkGroupCount[0] = 65535;
    caps->maxWorkGroupCount[1] = 65535;
    caps->maxWorkGroupCount[2] = 65535;

    caps->maxTaskWorkGroupCount[0] = 65535;
    caps->maxTaskWorkGroupCount[1] = 65535;
    caps->maxTaskWorkGroupCount[2] = 65535;
}

#endif // PAL_HAS_D3D12_BACKEND