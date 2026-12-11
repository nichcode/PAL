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

#include "pal2/graphics/queue.h"
#include "vulkan_helper.h"

#if PAL_HAS_VULKAN_BACKEND

PalResult PAL_CALL createQueueVk(
    PalDevice* device,
    PalQueueType type,
    PalQueue** queue)
{
    DeviceVk* deviceVk = (DeviceVk*)device;
    if (deviceVk->phyQueueCount == 0) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    VkQueueFlags queueFlag = 0;
    PalPipelineStages stages = 0;

    switch (type) {
    case PAL_QUEUE_TYPE_COMPUTE: {
        queueFlag = VK_QUEUE_COMPUTE_BIT;
        stages = PAL_PIPELINE_STAGE_TRANSFER;
        stages |= PAL_PIPELINE_STAGE_COMPUTE_SHADER;
        stages |= PAL_PIPELINE_STAGE_INDIRECT_INPUT;

        stages |= PAL_PIPELINE_STAGE_HOST;
        stages |= PAL_PIPELINE_STAGE_RAY_TRACING_SHADER;
        stages |= PAL_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD;
        break;
    }

    case PAL_QUEUE_TYPE_GRAPHICS: {
        queueFlag = VK_QUEUE_GRAPHICS_BIT;
        stages = PAL_PIPELINE_STAGE_TRANSFER;
        stages |= PAL_PIPELINE_STAGE_VERTEX_SHADER;
        stages |= PAL_PIPELINE_STAGE_FRAGMENT_SHADER;

        stages |= PAL_PIPELINE_STAGE_GEOMETRY_SHADER;
        stages |= PAL_PIPELINE_STAGE_TESSELLATION_CONTROL_SHADER;
        stages |= PAL_PIPELINE_STAGE_TESSELLATION_EVALUATION_SHADER;
        stages |= PAL_PIPELINE_STAGE_TASK_SHADER;

        stages |= PAL_PIPELINE_STAGE_MESH_SHADER;
        stages |= PAL_PIPELINE_STAGE_VERTEX_INPUT;
        stages |= PAL_PIPELINE_STAGE_INDEX_INPUT;
        stages |= PAL_PIPELINE_STAGE_EARLY_DEPTH_STENCIL;

        stages |= PAL_PIPELINE_STAGE_LATE_DEPTH_STENCIL;
        stages |= PAL_PIPELINE_STAGE_COLOR_ATTACHMENT;
        stages |= PAL_PIPELINE_STAGE_FRAGMENT_SHADING_RATE_ATTACHMENT;
        stages |= PAL_PIPELINE_STAGE_INDIRECT_INPUT;

        stages |= PAL_PIPELINE_STAGE_HOST;
        stages |= PAL_PIPELINE_STAGE_COMPUTE_SHADER;
        stages |= PAL_PIPELINE_STAGE_RAY_TRACING_SHADER;
        stages |= PAL_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD;
        break;
    }

    case PAL_QUEUE_TYPE_COPY: {
        queueFlag = VK_QUEUE_TRANSFER_BIT;
        stages = PAL_PIPELINE_STAGE_TRANSFER;
        break;
    }
    }

    PhysicalQueue* phyQueue = nullptr;
    uint32_t count = deviceVk->phyQueueCount;
    uint32_t start = deviceVk->phyQueueIndex;

    for (uint32_t offset = 0; offset < count; offset++) {
        uint32_t idx = (start + offset) % count;
        PhysicalQueue* pq = &deviceVk->phyQueues[idx];

        if ((pq->usages & queueFlag) && !(pq->usedUsages & queueFlag)) {
            phyQueue = pq;
            deviceVk->phyQueueIndex = (idx + 1) % count;
            break;
        }
    }

    if (!phyQueue) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    QueueVk* queueVk = palAllocate(g_Vk.allocator, sizeof(QueueVk), 0);
    if (!queueVk) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_VULKAN, 0);
    }

    phyQueue->usedUsages |= queueFlag;
    queueVk->phyQueue = phyQueue;
    queueVk->usage = queueFlag;
    queueVk->device = deviceVk;
    queueVk->supportedStages = stages;

    *queue = (PalQueue*)queueVk;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyQueueVk(PalQueue* queue)
{
    QueueVk* queueVk = (QueueVk*)queue;
    PhysicalQueue* phyQueue = queueVk->phyQueue;
    phyQueue->usedUsages &= ~queueVk->usage;
    palFree(g_Vk.allocator, queueVk);
}

PalBool PAL_CALL canQueuePresentVk(
    PalQueue* queue,
    PalSurface* surface)
{
    QueueVk* queueVk = (QueueVk*)queue;
    PhysicalQueue* phyQueue = queueVk->phyQueue;
    SurfaceVk* surfaceVk = (SurfaceVk*)surface;

    if (!g_Vk.checkSurfaceSupport || queueVk->usage != VK_QUEUE_GRAPHICS_BIT) {
        return PAL_FALSE;
    }

    VkBool32 supported = VK_FALSE;
    VkResult result = g_Vk.checkSurfaceSupport(
        phyQueue->phyDevice,
        phyQueue->familyIndex,
        surfaceVk->handle,
        &supported);

    return (result == VK_SUCCESS && supported) ? PAL_TRUE : PAL_FALSE;
}

PalBool PAL_CALL canQueueShareOwnershipVk(
    PalQueue* a,
    PalQueue* b)
{
    QueueVk* queueImplA = (QueueVk*)a;
    QueueVk* queueImplB = (QueueVk*)b;
    return queueImplA->phyQueue->familyIndex == queueImplB->phyQueue->familyIndex;
}

PalBool PAL_CALL canQueueUseUsageStateVk(
    PalQueue* queue,
    PalUsageState state)
{
    QueueVk* queueVk = (QueueVk*)queue;
    if (queueVk->usage == VK_QUEUE_TRANSFER_BIT) {
        switch (state) {
        case PAL_USAGE_STATE_TRANSFER_READ:
        case PAL_USAGE_STATE_TRANSFER_WRITE: {
            return PAL_TRUE;
        }
        }

        return PAL_FALSE;

    } else if (queueVk->usage == VK_QUEUE_COMPUTE_BIT) {
        switch (state) {
        case PAL_USAGE_STATE_TRANSFER_READ:
        case PAL_USAGE_STATE_TRANSFER_WRITE:
        case PAL_USAGE_STATE_HOST_READ:
        case PAL_USAGE_STATE_HOST_WRITE:
        case PAL_USAGE_STATE_INDIRECT_READ:
        case PAL_USAGE_STATE_UNIFORM_READ:
        case PAL_USAGE_STATE_SHADER_READ:
        case PAL_USAGE_STATE_SHADER_WRITE:
        case PAL_USAGE_STATE_STORAGE_READ:
        case PAL_USAGE_STATE_STORAGE_WRITE:
        case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_READ:
        case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_WRITE: {
            return PAL_TRUE;
        }
        }

        return PAL_FALSE;

    } else if (queueVk->usage == VK_QUEUE_GRAPHICS_BIT) {
        switch (state) {
        case PAL_USAGE_STATE_TRANSFER_READ:
        case PAL_USAGE_STATE_TRANSFER_WRITE:
        case PAL_USAGE_STATE_HOST_READ:
        case PAL_USAGE_STATE_HOST_WRITE:
        case PAL_USAGE_STATE_INDIRECT_READ:
        case PAL_USAGE_STATE_UNIFORM_READ:
        case PAL_USAGE_STATE_SHADER_READ:
        case PAL_USAGE_STATE_SHADER_WRITE:
        case PAL_USAGE_STATE_STORAGE_READ:
        case PAL_USAGE_STATE_STORAGE_WRITE:
        case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_READ:
        case PAL_USAGE_STATE_ACCELERATION_STRUCTURE_WRITE:
        case PAL_USAGE_STATE_PRESENT:
        case PAL_USAGE_STATE_COLOR_ATTACHMENT_WRITE:
        case PAL_USAGE_STATE_DEPTH_ATTACHMENT_READ:
        case PAL_USAGE_STATE_DEPTH_ATTACHMENT_WRITE:
        case PAL_USAGE_STATE_STENCIL_ATTACHMENT_READ:
        case PAL_USAGE_STATE_STENCIL_ATTACHMENT_WRITE:
        case PAL_USAGE_STATE_FRAGMENT_SHADING_RATE_ATTACHMENT_READ:
        case PAL_USAGE_STATE_VERTEX_READ:
        case PAL_USAGE_STATE_INDEX_READ: {
            return PAL_TRUE;
        }
        }

        return PAL_FALSE;
    }

    return PAL_FALSE;
}

PalBool PAL_CALL canQueueUsePipelineStagesVk(
    PalQueue* queue,
    PalPipelineStages stages)
{
    QueueVk* queueVk = (QueueVk*)queue;
    return (queueVk->supportedStages & stages) == stages;
}

PalResult PAL_CALL waitQueueVk(PalQueue* queue)
{
    QueueVk* queueVk = (QueueVk*)queue;
    VkResult result = g_Vk.waitQueue(queueVk->phyQueue->handle);
    if (result != VK_SUCCESS) {
        return makeResultVk(result);
    }

    return PAL_RESULT_SUCCESS;
}

#endif // PAL_HAS_VULKAN_BACKEND