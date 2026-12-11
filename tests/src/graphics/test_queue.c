#include "helper.h"

typedef struct QueueConfig {
    PalQueueType type;
    uint32_t maxCount;
    const char* name;
} QueueConfig;

static PalBool testCreateDestroyAndWaitQueues(GraphicsTestEnv* env)
{
    PalAdapterCapabilities caps = {0};
    palGetAdapterCapabilities(env->adapter, &caps);

    const QueueConfig queueConfigs[] = {
        {
            .type = PAL_QUEUE_TYPE_GRAPHICS,
            .maxCount = caps.maxGraphicsQueues,
            .name = "Graphics",
        },
        {
            .type = PAL_QUEUE_TYPE_COMPUTE,
            .maxCount = caps.maxComputeQueues,
            .name = "Compute",
        },
        {
            .type = PAL_QUEUE_TYPE_COPY,
            .maxCount = caps.maxCopyQueues,
            .name = "Copy",
        },
    };

    const uint32_t configCount = sizeof(queueConfigs) / sizeof(queueConfigs[0]);

    for (uint32_t i = 0; i < configCount; i++) {
        if (queueConfigs[i].maxCount == 0) {
            continue;
        }

        PalQueue* queue = nullptr;
        PalResult result = palCreateQueue(env->device, queueConfigs[i].type, &queue);
        if (result != PAL_RESULT_SUCCESS || !queue) {
            palLog(nullptr, "Failed to create %s queue", queueConfigs[i].name);
            logResultError("palCreateQueue failed", result);
            return PAL_FALSE;
        }

        result = palWaitQueue(queue);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("palWaitQueue failed on idle queue", result);
            palDestroyQueue(queue);
            return PAL_FALSE;
        }

        palDestroyQueue(queue);
    }

    return PAL_TRUE;
}

static PalBool testVtable2QueueQueries(GraphicsTestEnv* env)
{
    PalAdapterInfo info = {0};
    palGetAdapterInfo(env->adapter, &info);

    if (info.vtableVersion < PAL_GRAPHICS_BACKEND_VTABLE_VERSION_2) {
        return PAL_TRUE;
    }

    PalAdapterCapabilities caps = {0};
    palGetAdapterCapabilities(env->adapter, &caps);

    PalQueueType primaryType = PAL_QUEUE_TYPE_GRAPHICS;
    if (caps.maxGraphicsQueues == 0) {
        primaryType = (caps.maxComputeQueues > 0) ? PAL_QUEUE_TYPE_COMPUTE : PAL_QUEUE_TYPE_COPY;
    }

    PalQueue* queueA = nullptr;
    PalResult result = palCreateQueue(env->device, primaryType, &queueA);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create primary queue for vtable2 queries", result);
        return PAL_FALSE;
    }

    // same queue must share ownership with itself
    if (!palCanQueueShareOwnership(queueA, queueA)) {
        palLog(nullptr, "Expected palCanQueueShareOwnership to return PAL_TRUE for identical queue");
        palDestroyQueue(queueA);
        return PAL_FALSE;
    }

    // query ownership sharing against a different queue type if supported
    PalQueueType secondaryType = PAL_QUEUE_TYPE_COUNT;
    if (primaryType != PAL_QUEUE_TYPE_COMPUTE && caps.maxComputeQueues > 0) {
        secondaryType = PAL_QUEUE_TYPE_COMPUTE;
    } else if (primaryType != PAL_QUEUE_TYPE_COPY && caps.maxCopyQueues > 0) {
        secondaryType = PAL_QUEUE_TYPE_COPY;
    }

    if (secondaryType != PAL_QUEUE_TYPE_COUNT) {
        PalQueue* queueB = nullptr;
        result = palCreateQueue(env->device, secondaryType, &queueB);
        if (result == PAL_RESULT_SUCCESS && queueB) {
            PalBool canShare = palCanQueueShareOwnership(queueA, queueB);
            (void)canShare;
            palDestroyQueue(queueB);
        }
    }

    // query usage state and pipeline stage support on queueA
    const PalUsageState testStates[] = {
        PAL_USAGE_STATE_TRANSFER_READ,
        PAL_USAGE_STATE_TRANSFER_WRITE,
        PAL_USAGE_STATE_SHADER_READ,
        PAL_USAGE_STATE_COLOR_ATTACHMENT_WRITE,
    };

    const uint32_t stateCount = sizeof(testStates) / sizeof(testStates[0]);
    for (uint32_t i = 0; i < stateCount; i++) {
        PalBool supported = palCanQueueUseUsageState(queueA, testStates[i]);
        if (primaryType == PAL_QUEUE_TYPE_GRAPHICS && !supported) {
            palLog(nullptr, "Expected graphics queue to support usage state %u", testStates[i]);
            palDestroyQueue(queueA);
            return PAL_FALSE;
        }
    }

    const PalPipelineStages testStages[] = {
        PAL_PIPELINE_STAGE_TRANSFER,
        PAL_PIPELINE_STAGE_COMPUTE_SHADER,
        PAL_PIPELINE_STAGE_COLOR_ATTACHMENT,
    };

    const uint32_t stageCount = sizeof(testStages) / sizeof(testStages[0]);
    for (uint32_t i = 0; i < stageCount; i++) {
        PalBool supported = palCanQueueUsePipelineStages(queueA, testStages[i]);
        if (primaryType == PAL_QUEUE_TYPE_GRAPHICS && !supported) {
            palLog(nullptr, "Expected graphics queue to support pipeline stage 0x%x", testStages[i]);
            palDestroyQueue(queueA);
            return PAL_FALSE;
        }
    }

    palDestroyQueue(queueA);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalQueue* queue = nullptr;

    PalResult result = palCreateQueue(nullptr, PAL_QUEUE_TYPE_GRAPHICS, &queue);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateQueue");
        return PAL_FALSE;
    }

    result = palCreateQueue(env->device, PAL_QUEUE_TYPE_GRAPHICS, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr queue output");
        return PAL_FALSE;
    }

    result = palCreateQueue(env->device, PAL_QUEUE_TYPE_COUNT, &queue);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for invalid queue type");
        return PAL_FALSE;
    }

    result = palWaitQueue(nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr queue in palWaitQueue");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running queue test...");

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = 0,
        .preferredQueueType = PAL_QUEUE_TYPE_GRAPHICS,
        .createCommandResources = PAL_FALSE,
        .enableDebugging = PAL_FALSE,
    };

    GraphicsTestEnv env = {0};
    if (!createGraphicsTestEnv(&createInfo, &env)) {
        return -1;
    }

    if (!env.supported) {
        return 0;
    }

    int ret = 0;

    if (!testCreateDestroyAndWaitQueues(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testVtable2QueueQueries(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testInvalidArguments(&env)) {
        ret = -1;
        goto cleanup;
    }

cleanup:
    destroyGraphicsTestEnv(&env);
    return ret;
}