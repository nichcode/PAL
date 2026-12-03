#include "helper.h"

static PalBool testCreateResetDestroyCommandPool(GraphicsTestEnv* env)
{
    PalCommandPool* pool = nullptr;
    PalResult result = palCreateCommandPool(env->device, env->queue, &pool);
    if (result != PAL_RESULT_SUCCESS || !pool) {
        logResultError("Failed to create command pool", result);
        return PAL_FALSE;
    }

    PalCommandBuffer* primary = nullptr;
    result = palAllocateCommandBuffer(env->device, pool, PAL_COMMAND_BUFFER_TYPE_PRIMARY, &primary);
    if (result != PAL_RESULT_SUCCESS || !primary) {
        logResultError("Failed to allocate primary command buffer", result);
        palDestroyCommandPool(pool);
        return PAL_FALSE;
    }

    PalCommandBuffer* secondary = nullptr;
    result = palAllocateCommandBuffer(env->device, pool, PAL_COMMAND_BUFFER_TYPE_SECONDARY, &secondary);
    if (result != PAL_RESULT_SUCCESS || !secondary) {
        logResultError("Failed to allocate secondary command buffer", result);
        palFreeCommandBuffer(primary);
        palDestroyCommandPool(pool);
        return PAL_FALSE;
    }

    result = palResetCommandPool(pool);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to reset command pool", result);
        palFreeCommandBuffer(secondary);
        palFreeCommandBuffer(primary);
        palDestroyCommandPool(pool);
        return PAL_FALSE;
    }

    // All command buffers allocated from the pool must be freed before palDestroyCommandPool
    palFreeCommandBuffer(secondary);
    palFreeCommandBuffer(primary);
    palDestroyCommandPool(pool);
    return PAL_TRUE;
}

static PalBool testResetAndSubmitCommandBuffer(GraphicsTestEnv* env)
{
    PalResult result = palCmdBegin(env->cmdBuffer, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to begin command buffer", result);
        return PAL_FALSE;
    }

    result = palCmdEnd(env->cmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to end command buffer", result);
        return PAL_FALSE;
    }

    result = palResetCommandBuffer(env->cmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to reset command buffer", result);
        return PAL_FALSE;
    }

    result = palCmdBegin(env->cmdBuffer, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to re-begin command buffer after reset", result);
        return PAL_FALSE;
    }

    result = palCmdEnd(env->cmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to end command buffer before submit", result);
        return PAL_FALSE;
    }

    PalSemaphore* signalSemaphore = nullptr;
    result = palCreateSemaphore(env->device, PAL_FALSE, &signalSemaphore);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create signal semaphore", result);
        return PAL_FALSE;
    }

    PalCommandBufferSubmitInfo submitInfo = {0};
    submitInfo.cmdBuffer = env->cmdBuffer;
    submitInfo.signalSemaphore = signalSemaphore;
    submitInfo.signalStages = PAL_PIPELINE_STAGE_TRANSFER;
    submitInfo.fence = env->fence;

    result = palSubmitCommandBuffer(env->queue, &submitInfo);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to submit command buffer", result);
        palDestroySemaphore(signalSemaphore);
        return PAL_FALSE;
    }

    result = palWaitFence(env->fence, PAL_INFINITE);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed waiting on submission fence", result);
        palDestroySemaphore(signalSemaphore);
        return PAL_FALSE;
    }

    // consume the signaled binary semaphore with a second empty submission
    PalCommandBuffer* waitCmdBuffer = nullptr;
    result = palAllocateCommandBuffer(env->device, env->cmdPool, PAL_COMMAND_BUFFER_TYPE_PRIMARY, &waitCmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to allocate second command buffer", result);
        palDestroySemaphore(signalSemaphore);
        return PAL_FALSE;
    }

    result = palCmdBegin(waitCmdBuffer, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to begin second command buffer", result);
        palFreeCommandBuffer(waitCmdBuffer);
        palDestroySemaphore(signalSemaphore);
        return PAL_FALSE;
    }

    result = palCmdEnd(waitCmdBuffer);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to end second command buffer", result);
        palFreeCommandBuffer(waitCmdBuffer);
        palDestroySemaphore(signalSemaphore);
        return PAL_FALSE;
    }

    PalCommandBufferSubmitInfo waitSubmitInfo = {0};
    waitSubmitInfo.cmdBuffer = waitCmdBuffer;
    waitSubmitInfo.waitSemaphore = signalSemaphore;
    waitSubmitInfo.waitStages = PAL_PIPELINE_STAGE_TRANSFER;

    result = palSubmitCommandBuffer(env->queue, &waitSubmitInfo);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to submit command buffer waiting on semaphore", result);
        palFreeCommandBuffer(waitCmdBuffer);
        palDestroySemaphore(signalSemaphore);
        return PAL_FALSE;
    }

    result = palWaitQueue(env->queue);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed waiting on queue", result);
        palFreeCommandBuffer(waitCmdBuffer);
        palDestroySemaphore(signalSemaphore);
        return PAL_FALSE;
    }

    palFreeCommandBuffer(waitCmdBuffer);
    palDestroySemaphore(signalSemaphore);
    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalCommandPool* pool = nullptr;

    PalResult result = palCreateCommandPool(nullptr, env->queue, &pool);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateCommandPool");
        return PAL_FALSE;
    }

    result = palCreateCommandPool(env->device, nullptr, &pool);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr queue in palCreateCommandPool");
        return PAL_FALSE;
    }

    result = palCreateCommandPool(env->device, env->queue, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr pool output");
        return PAL_FALSE;
    }

    result = palResetCommandPool(nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr pool in palResetCommandPool");
        return PAL_FALSE;
    }

    PalCommandBuffer* cmdBuffer = nullptr;
    result = palAllocateCommandBuffer(nullptr, env->cmdPool, PAL_COMMAND_BUFFER_TYPE_PRIMARY, &cmdBuffer);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palAllocateCommandBuffer");
        return PAL_FALSE;
    }

    result = palAllocateCommandBuffer(env->device, nullptr, PAL_COMMAND_BUFFER_TYPE_PRIMARY, &cmdBuffer);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr pool in palAllocateCommandBuffer");
        return PAL_FALSE;
    }

    result = palAllocateCommandBuffer(env->device, env->cmdPool, PAL_COMMAND_BUFFER_TYPE_PRIMARY, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr cmdBuffer output");
        return PAL_FALSE;
    }

    result = palResetCommandBuffer(nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr cmdBuffer in palResetCommandBuffer");
        return PAL_FALSE;
    }

    PalCommandBufferSubmitInfo submitInfo = {0};
    submitInfo.cmdBuffer = env->cmdBuffer;

    result = palSubmitCommandBuffer(nullptr, &submitInfo);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr queue in palSubmitCommandBuffer");
        return PAL_FALSE;
    }

    result = palSubmitCommandBuffer(env->queue, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palSubmitCommandBuffer");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running command buffer test...");

    GraphicsTestEnv env;
    if (!createGraphicsTestEnv(0, PAL_QUEUE_TYPE_GRAPHICS, PAL_TRUE, &env)) {
        return -1;
    }

    if (!env.supported) {
        return 0;
    }

    int ret = 0;

    if (!testCreateResetDestroyCommandPool(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testResetAndSubmitCommandBuffer(&env)) {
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