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
    nullptr
};

const GraphicsBackend* const* graphicsGetBackends(uint32_t* count)
{
    *count = (uint32_t)(ARRAY_SIZE(backends) - 1);
    return backends;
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
    // TODO:
}