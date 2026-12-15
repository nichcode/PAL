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
#include "pal2/graphics/pipeline.h"

PalResult PAL_CALL createPipelineLayoutDebug(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** layout)
{
    (void)device;
    (void)info;
    (void)layout;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyPipelineLayoutDebug(PalPipelineLayout* layout)
{
    (void)layout;
}

PalResult PAL_CALL createGraphicsPipelineDebug(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    (void)device;
    (void)info;
    (void)pipeline;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL createComputePipelineDebug(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    (void)device;
    (void)info;
    (void)pipeline;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL createRayTracingPipelineDebug(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    (void)device;
    (void)info;
    (void)pipeline;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyPipelineDebug(PalPipeline* pipeline)
{
    (void)pipeline;
}

void PAL_CALL queryMultiViewCapabilitiesDebug(
    PalDevice* device,
    PalMultiViewCapabilities* caps)
{
    (void)device;
    (void)caps;
}

void PAL_CALL queryMultiViewportCapabilitiesDebug(
    PalDevice* device,
    PalMultiViewportCapabilities* caps)
{
    (void)device;
    (void)caps;
}

void PAL_CALL queryRayTracingCapabilitiesDebug(
    PalDevice* device,
    PalRayTracingCapabilities* caps)
{
    (void)device;
    (void)caps;
}

void PAL_CALL queryDepthStencilCapabilitiesDebug(
    PalDevice* device,
    PalDepthStencilCapabilities* caps)
{
    (void)device;
    (void)caps;
}

void PAL_CALL queryFragmentShadingRateCapabilitiesDebug(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps)
{
    (void)device;
    (void)caps;
}