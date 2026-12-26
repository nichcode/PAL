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

#define PAL_SPIRV_MAGIC 0x07230203u
#define PAL_DXBC_FOURCC 0x43425844u // "DXBC"
#define PAL_DXIL_FOURCC 0x4C495844u // "DXIL"
#define PAL_ILDB_FOURCC 0x42444C49u // "ILDB"

#if PAL_HAS_VULKAN_BACKEND
extern const GraphicsBackend g_VkBackend;
#endif // PAL_HAS_VULKAN_BACKEND
#if PAL_HAS_D3D12_BACKEND
extern const GraphicsBackend g_D3D12Backend;
#endif // PAL_HAS_D3D12_BACKEND

static const GraphicsBackend* backends[] = {
#if PAL_HAS_VULKAN_BACKEND
    &g_VkBackend,
#endif // PAL_HAS_VULKAN_BACKEND
#if PAL_HAS_D3D12_BACKEND
    &g_D3D12Backend,
#endif // PAL_HAS_D3D12_BACKEND
    nullptr};

PalResult PAL_CALL reflectShaderSpirv(
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info);

PalResult PAL_CALL reflectShaderDxbc(
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info);

PalResult PAL_CALL reflectShaderDxil(
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info);

const GraphicsBackend* const* graphicsGetBackends(uint32_t* count)
{
    *count = (uint32_t)(ARRAY_SIZE(backends) - 1);
    return backends;
}

static inline uint32_t readMagicNumber(const uint8_t* ptr)
{
    return ((uint32_t)ptr[0]) | ((uint32_t)ptr[1] << 8) | ((uint32_t)ptr[2] << 16) | ((uint32_t)ptr[3] << 24);
}

static PalBool isDxilContainer(
    const uint8_t* bytes, 
    uint64_t codeSize) {
    // DXBC container header:
    // [0..3]   FourCC ("DXBC")
    // [4..19]  16-byte MD5 digest
    // [20..23] Version (1)
    // [24..27] Total size in bytes
    // [28..31] Chunk count
    // [32..]   uint32_t chunkOffsets[chunkCount]
    if (codeSize < 32) {
        return PAL_FALSE;
    }

    uint32_t chunkCount = readMagicNumber(bytes + 28);
    uint64_t tableEnd = 32 + (uint64_t)chunkCount * 4;
    if (tableEnd > codeSize) {
        return PAL_FALSE;
    }

    for (uint32_t i = 0; i < chunkCount; ++i) {
        uint32_t chunkOffset = readMagicNumber(bytes + 32 + i * 4);
        if ((uint64_t)chunkOffset + 8 <= codeSize) {
            uint32_t chunkFourCC = readMagicNumber(bytes + chunkOffset);
            if (chunkFourCC == PAL_DXIL_FOURCC || chunkFourCC == PAL_ILDB_FOURCC) {
                return PAL_TRUE;
            }
        }
    }

    return PAL_FALSE;
}

PalBool checkShaderStageSupport(
    PalAdapterFeatures features,
    const PalShaderCreateInfo* info)
{
    for (uint32_t i = 0; i < info->entryCount; i++) {
        PalShaderEntryInfo* entry = &info->entries[i];

        switch (entry->stage) {
        case PAL_SHADER_STAGE_GEOMETRY: {
            if (!(features & PAL_ADAPTER_FEATURE_GEOMETRY_SHADER)) {
                return PAL_FALSE;
            }
            break;
        }

        case PAL_SHADER_STAGE_MESH:
        case PAL_SHADER_STAGE_TASK: {
            if (!(features & PAL_ADAPTER_FEATURE_MESH_SHADER)) {
                return PAL_FALSE;
            }
            break;
        }

        case PAL_SHADER_STAGE_TESSELLATION_CONTROL:
        case PAL_SHADER_STAGE_TESSELLATION_EVALUATION: {
            if (!(features & PAL_ADAPTER_FEATURE_TESSELLATION_SHADER)) {
                return PAL_FALSE;
            }
            break;
        }

        case PAL_SHADER_STAGE_RAYGEN:
        case PAL_SHADER_STAGE_CLOSEST_HIT:
        case PAL_SHADER_STAGE_ANY_HIT:
        case PAL_SHADER_STAGE_MISS:
        case PAL_SHADER_STAGE_INTERSECTION:
        case PAL_SHADER_STAGE_CALLABLE: {
            if (!(features & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
                return PAL_FALSE;
            }
            break;
        }
        }
    }

    return PAL_TRUE;
}

PalResult PAL_CALL builtinShaderReflector(
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info)
{
    const uint8_t* bytes = (const uint8_t*)code;
    uint32_t magic = readMagicNumber(bytes);

    if (magic == PAL_SPIRV_MAGIC) {
        if (codeSize < 20 || (codeSize % 4) != 0) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }
        return reflectShaderSpirv(code, codeSize, entryName, stage, info);
    }

    if (magic == PAL_DXBC_FOURCC) {
        if (isDxilContainer(bytes, codeSize)) {
            return reflectShaderDxil(code, codeSize, entryName, stage, info);
        }
        return reflectShaderDxbc(code, codeSize, entryName, stage, info);
    }

    return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
}