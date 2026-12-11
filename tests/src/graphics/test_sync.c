#include "helper.h"

static PalBool testFenceLifecycleAndSignaling(GraphicsTestEnv* env)
{
    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);

    // create unsignaled fence
    PalFence* unsignaledFence = nullptr;
    PalResult result = palCreateFence(env->device, PAL_FALSE, &unsignaledFence);
    if (result != PAL_RESULT_SUCCESS || !unsignaledFence) {
        logResultError("Failed to create unsignaled fence", result);
        return PAL_FALSE;
    }

    if (palIsFenceSignaled(unsignaledFence)) {
        palLog(nullptr, "Newly created unsignaled fence reported signaled");
        palDestroyFence(unsignaledFence);
        return PAL_FALSE;
    }

    // waiting with 0ms timeout on an unsignaled fence must return PAL_RESULT_CODE_TIMEOUT
    result = palWaitFence(unsignaledFence, 0);
    if (palGetResultCode(result) != PAL_RESULT_CODE_TIMEOUT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_TIMEOUT when waiting 0ms on unsignaled fence");
        palDestroyFence(unsignaledFence);
        return PAL_FALSE;
    }

    // signal the fence by submitting an empty command buffer
    if (!beginOneTimeCommands(env)) {
        palDestroyFence(unsignaledFence);
        return PAL_FALSE;
    }

    result = palCmdEnd(env->cmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to end command buffer", result);
        palDestroyFence(unsignaledFence);
        return PAL_FALSE;
    }

    PalCommandBufferSubmitInfo submitInfo = {0};
    submitInfo.cmdBuffer = env->cmdBuffer;
    submitInfo.fence = unsignaledFence;

    result = palSubmitCommandBuffer(env->queue, &submitInfo);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to submit command buffer with fence", result);
        palDestroyFence(unsignaledFence);
        return PAL_FALSE;
    }

    result = palWaitFence(unsignaledFence, PAL_INFINITE);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed waiting on signaled fence", result);
        palDestroyFence(unsignaledFence);
        return PAL_FALSE;
    }

    if (!palIsFenceSignaled(unsignaledFence)) {
        palLog(nullptr, "Fence did not report signaled after palWaitFence succeeded");
        palDestroyFence(unsignaledFence);
        return PAL_FALSE;
    }

    if (features & PAL_ADAPTER_FEATURE_FENCE_RESET) {
        result = palResetFence(unsignaledFence);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to reset signaled fence", result);
            palDestroyFence(unsignaledFence);
            return PAL_FALSE;
        }

        if (palIsFenceSignaled(unsignaledFence)) {
            palLog(nullptr, "Fence still reported signaled after palResetFence");
            palDestroyFence(unsignaledFence);
            return PAL_FALSE;
        }
    }

    palDestroyFence(unsignaledFence);

    // create pre-signaled fence
    PalFence* signaledFence = nullptr;
    result = palCreateFence(env->device, PAL_TRUE, &signaledFence);
    if (result != PAL_RESULT_SUCCESS || !signaledFence) {
        logResultError("Failed to create signaled fence", result);
        return PAL_FALSE;
    }

    if (!palIsFenceSignaled(signaledFence)) {
        palLog(nullptr, "Pre-signaled fence did not report signaled");
        palDestroyFence(signaledFence);
        return PAL_FALSE;
    }

    if (features & PAL_ADAPTER_FEATURE_FENCE_RESET) {
        result = palResetFence(signaledFence);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to reset pre-signaled fence", result);
            palDestroyFence(signaledFence);
            return PAL_FALSE;
        }

        if (palIsFenceSignaled(signaledFence)) {
            palLog(nullptr, "Pre-signaled fence still reported signaled after reset");
            palDestroyFence(signaledFence);
            return PAL_FALSE;
        }
    }

    palDestroyFence(signaledFence);
    return PAL_TRUE;
}

static PalBool testBinarySemaphoreLifecycle(GraphicsTestEnv* env)
{
    PalSemaphore* semaphore = nullptr;
    PalResult result = palCreateSemaphore(env->device, PAL_FALSE, &semaphore);
    if (result != PAL_RESULT_SUCCESS || !semaphore) {
        logResultError("Failed to create binary semaphore", result);
        return PAL_FALSE;
    }

    palDestroySemaphore(semaphore);
    return PAL_TRUE;
}

static PalBool testTimelineSemaphoreOperations(GraphicsTestEnv* env)
{
    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);
    if (!(features & PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE)) {
        return PAL_TRUE;
    }

    PalSemaphore* timeline = nullptr;
    PalResult result = palCreateSemaphore(env->device, PAL_TRUE, &timeline);
    if (result != PAL_RESULT_SUCCESS || !timeline) {
        logResultError("Failed to create timeline semaphore", result);
        return PAL_FALSE;
    }

    uint64_t initialValue = 999;
    result = palGetSemaphoreValue(timeline, &initialValue);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to get initial timeline semaphore value", result);
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    if (initialValue != 0) {
        palLog(
            nullptr,
            "Expected initial timeline semaphore value to be 0, got %llu",
            (unsigned long long)initialValue);

        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    // waiting with 0ms timeout for a future value must return PAL_RESULT_CODE_TIMEOUT
    result = palWaitSemaphore(timeline, 1, 0);
    if (palGetResultCode(result) != PAL_RESULT_CODE_TIMEOUT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_TIMEOUT when waiting 0ms for unsignaled timeline value");
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    // 1. Signal timeline semaphore to value 1 from host (queue == nullptr)
    result = palSignalSemaphore(timeline, nullptr, 1);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to signal timeline semaphore from host", result);
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    result = palWaitSemaphore(timeline, 1, PAL_INFINITE);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed waiting on host-signaled timeline semaphore", result);
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    uint64_t signaledValue = 0;
    result = palGetSemaphoreValue(timeline, &signaledValue);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to get signaled timeline semaphore value", result);
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    if (signaledValue < 1) {
        palLog(
            nullptr,
            "Expected timeline semaphore value >= 1 after host signal, got %llu",
            (unsigned long long)signaledValue);

        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    // 2. Signal timeline semaphore to value 2 from queue (queue == env->queue)
    result = palSignalSemaphore(timeline, env->queue, 2);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to signal timeline semaphore from queue", result);
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    result = palWaitSemaphore(timeline, 2, PAL_INFINITE);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed waiting on queue-signaled timeline semaphore", result);
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    // 3. Signal timeline semaphore via command buffer submission from 2 to 3
    if (!beginOneTimeCommands(env)) {
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    result = palCmdEnd(env->cmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to end command buffer for timeline submit", result);
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    PalCommandBufferSubmitInfo submitInfo = {0};
    submitInfo.cmdBuffer = env->cmdBuffer;
    submitInfo.waitSemaphore = timeline;
    submitInfo.waitValue = 2;
    submitInfo.waitStages = PAL_PIPELINE_STAGE_TRANSFER;
    submitInfo.signalSemaphore = timeline;
    submitInfo.signalValue = 3;
    submitInfo.signalStages = PAL_PIPELINE_STAGE_TRANSFER;

    result = palSubmitCommandBuffer(env->queue, &submitInfo);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to submit command buffer with timeline semaphore", result);
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    result = palWaitSemaphore(timeline, 3, PAL_INFINITE);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed waiting for timeline semaphore value 3", result);
        palDestroySemaphore(timeline);
        return PAL_FALSE;
    }

    palDestroySemaphore(timeline);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalFence* fence = nullptr;

    PalResult result = palCreateFence(nullptr, PAL_FALSE, &fence);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateFence");
        return PAL_FALSE;
    }

    result = palCreateFence(env->device, PAL_FALSE, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr fence output");
        return PAL_FALSE;
    }

    result = palWaitFence(nullptr, 0);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr fence in palWaitFence");
        return PAL_FALSE;
    }

    result = palResetFence(nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr fence in palResetFence");
        return PAL_FALSE;
    }

    PalSemaphore* semaphore = nullptr;

    result = palCreateSemaphore(nullptr, PAL_FALSE, &semaphore);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateSemaphore");
        return PAL_FALSE;
    }

    result = palCreateSemaphore(env->device, PAL_FALSE, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr semaphore output");
        return PAL_FALSE;
    }

    result = palWaitSemaphore(nullptr, 1, 0);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr semaphore in palWaitSemaphore");
        return PAL_FALSE;
    }

    result = palSignalSemaphore(nullptr, nullptr, 1);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr semaphore in palSignalSemaphore");
        return PAL_FALSE;
    }

    uint64_t value = 0;
    result = palGetSemaphoreValue(nullptr, &value);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr semaphore in palGetSemaphoreValue");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running sync test...");

    const PalAdapterFeatures desiredFeatures = PAL_ADAPTER_FEATURE_FENCE_RESET | PAL_ADAPTER_FEATURE_TIMELINE_SEMAPHORE;

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = 0,
        .preferredQueueType = PAL_QUEUE_TYPE_GRAPHICS,
        .createCommandResources = PAL_TRUE,
        .enableDebugging = PAL_FALSE,
    };

    GraphicsTestEnv env = {0};
    if (!createGraphicsTestEnv(&createInfo, &env)) {
        return -1;
    }

    if (!env.supported) {
        return 0;
    }

    PalAdapterFeatures supportedFeatures = palGetAdapterFeatures(env.adapter) & desiredFeatures;
    if (supportedFeatures != 0) {
        destroyGraphicsTestEnv(&env);

        createInfo.requiredFeatures = supportedFeatures;
        if (!createGraphicsTestEnv(&createInfo, &env)) {
            return -1;
        }

        if (!env.supported) {
            return 0;
        }
    }

    int ret = 0;

    if (!testFenceLifecycleAndSignaling(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testBinarySemaphoreLifecycle(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testTimelineSemaphoreOperations(&env)) {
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