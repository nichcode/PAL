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

#include "pal2/opengl/fbconfig.h"
#include "backend_opengl.h"
#include <stdlib.h>

PalResult PAL_CALL palEnumerateGLFBConfigs(
    uint32_t* count,
    PalGLFBConfig* configs)
{
    if (!g_GLInitialized) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    if (!count || (configs && *count == 0)) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return g_GLBackend->enumerateFBConfigs(count, configs);
}

const PalGLFBConfig* PAL_CALL palGetClosestGLFBConfig(
    const PalGLFBConfig* configs,
    uint32_t count,
    const PalGLFBConfig* desired)
{
    if (!configs || count == 0 || !desired) {
        return nullptr;
    }

    int32_t score = 0;
    int32_t bestScore = 0x7FFFFFFF;
    const PalGLFBConfig* best = nullptr;
    for (uint32_t i = 0; i < count; i++) {
        const PalGLFBConfig* tmp = &configs[i];

        // filter out hard constraints
        if (desired->doubleBuffer && !tmp->doubleBuffer) {
            continue;
        }

        if (desired->stereo && !tmp->stereo) {
            continue;
        }

        score = 0;

        // score color bits
        score += abs((int32_t)tmp->redBits - (int32_t)desired->redBits);
        score += abs((int32_t)tmp->greenBits - (int32_t)desired->greenBits);
        score += abs((int32_t)tmp->blueBits - (int32_t)desired->blueBits);
        score += abs((int32_t)tmp->alphaBits - (int32_t)desired->alphaBits);
        score += abs((int32_t)tmp->depthBits - (int32_t)desired->depthBits);
        score += abs((int32_t)tmp->stencilBits - (int32_t)desired->stencilBits);

        // score soft constraints
        if (desired->samples != tmp->samples) {
            score += 1000;
        }

        if (desired->sRGB != tmp->sRGB) {
            score += 500;
        }

        if (score < bestScore) {
            bestScore = score;
            best = &configs[i];
        }
    }

    return best;
}