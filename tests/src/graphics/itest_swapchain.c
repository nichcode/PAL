#include "helper.h"
#include "pal2/core/pack.h"
#include "pal2/core/time.h"
#include "pal2/event/driver.h"
#include "pal2/graphics/swapchain.h"
#include "pal2/system/platform.h"
#include "pal2/video/init.h"
#include "pal2/video/keyboard.h"
#include "pal2/video/window.h"

#define COLOR_CHANGE_INTERVAL 1.0
#define MAX_SWAPCHAIN_IMAGES 8

typedef struct Timer {
    uint64_t frequency;
    uint64_t startTime;
} Timer;

static inline double getTime(Timer* timer)
{
    uint64_t now = palGetPerformanceCounter();
    return (double)(now - timer->startTime) / (double)timer->frequency;
}

static PalWindowInstanceType getWindowInstanceType(void)
{
    PalPlatformInfo platformInfo = {0};
    palGetPlatformInfo(&platformInfo);

    PalWindowInstanceType windowInstanceType = PAL_WINDOW_INSTANCE_TYPE_XCB;
    if (platformInfo.apiType == PAL_PLATFORM_API_TYPE_WAYLAND) {
        windowInstanceType = PAL_WINDOW_INSTANCE_TYPE_WAYLAND;
    } else if (platformInfo.apiType == PAL_PLATFORM_API_TYPE_X11) {
        windowInstanceType = PAL_WINDOW_INSTANCE_TYPE_X11;
    } else if (platformInfo.apiType == PAL_PLATFORM_API_TYPE_WIN32) {
        windowInstanceType = PAL_WINDOW_INSTANCE_TYPE_WIN32;
    }

    return windowInstanceType;
}

static PalSurfaceFormat selectSurfaceFormat(uint32_t supportedFormatsMask)
{
    const PalSurfaceFormat candidates[] = {
        PAL_SURFACE_FORMAT_BGRA8_UNORM_SRGB_NONLINEAR,
        PAL_SURFACE_FORMAT_RGBA8_UNORM_SRGB_NONLINEAR,
        PAL_SURFACE_FORMAT_BGRA8_SRGB_NONLINEAR,
        PAL_SURFACE_FORMAT_RGBA16_FLOAT_HDR10,
    };

    const uint32_t count = sizeof(candidates) / sizeof(candidates[0]);
    for (uint32_t i = 0; i < count; i++) {
        if (palIsSupported(supportedFormatsMask, candidates[i])) {
            return candidates[i];
        }
    }

    return PAL_SURFACE_FORMAT_BGRA8_UNORM_SRGB_NONLINEAR;
}

static PalCompositeAlpha selectCompositeAlpha(uint32_t supportedAlphasMask)
{
    const PalCompositeAlpha candidates[] = {
        PAL_COMPOSITE_ALPHA_OPAQUE,
        PAL_COMPOSITE_ALPHA_PRE_MULTIPLIED,
        PAL_COMPOSITE_ALPHA_POST_MULTIPLIED,
    };

    const uint32_t count = sizeof(candidates) / sizeof(candidates[0]);
    for (uint32_t i = 0; i < count; i++) {
        if (palIsSupported(supportedAlphasMask, candidates[i])) {
            return candidates[i];
        }
    }

    return PAL_COMPOSITE_ALPHA_OPAQUE;
}

static PalPresentMode selectPresentMode(uint32_t supportedModesMask)
{
    if (palIsSupported(supportedModesMask, PAL_PRESENT_MODE_MAILBOX)) {
        return PAL_PRESENT_MODE_MAILBOX;
    }

    if (palIsSupported(supportedModesMask, PAL_PRESENT_MODE_FIFO)) {
        return PAL_PRESENT_MODE_FIFO;
    }
    return PAL_PRESENT_MODE_IMMEDIATE;
}

static void destroySwapchainImageViews(
    PalImageView** views,
    uint32_t count)
{
    for (uint32_t i = 0; i < count; i++) {
        if (views[i]) {
            palDestroyImageView(views[i]);
            views[i] = nullptr;
        }
    }
}

static PalBool createSwapchainImageViews(
    PalDevice* device,
    PalSwapchain* swapchain,
    uint32_t imageCount,
    PalImage** outImages,
    PalImageView** outViews)
{
    for (uint32_t i = 0; i < imageCount; i++) {
        outImages[i] = palGetSwapchainImage(swapchain, i);
        if (!outImages[i]) {
            palLog(nullptr, "palGetSwapchainImage returned nullptr for index %u", i);
            destroySwapchainImageViews(outViews, i);
            return PAL_FALSE;
        }

        PalImageInfo imgInfo = {0};
        palGetImageInfo(outImages[i], &imgInfo);

        PalImageViewCreateInfo viewInfo = {0};
        viewInfo.format = imgInfo.format;
        viewInfo.type = PAL_IMAGE_VIEW_TYPE_2D;
        viewInfo.subresourceRange.aspect = PAL_IMAGE_ASPECT_COLOR;
        viewInfo.subresourceRange.startMipLevel = 0;
        viewInfo.subresourceRange.mipLevelCount = 1;
        viewInfo.subresourceRange.startArrayLayer = 0;
        viewInfo.subresourceRange.arrayLayerCount = 1;

        PalResult result = palCreateImageView(device, outImages[i], &viewInfo, &outViews[i]);
        if (result != PAL_RESULT_SUCCESS || !outViews[i]) {
            logResultError("Failed to create swapchain image view", result);
            destroySwapchainImageViews(outViews, i);
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

static void clampSwapchainExtent(
    const PalSurfaceCapabilities* caps,
    uint32_t* width,
    uint32_t* height)
{
    if (*width < caps->minImageWidth) {
        *width = caps->minImageWidth;
    } else if (caps->maxImageWidth > 0 && *width > caps->maxImageWidth) {
        *width = caps->maxImageWidth;
    }

    if (*height < caps->minImageHeight) {
        *height = caps->minImageHeight;
    } else if (caps->maxImageHeight > 0 && *height > caps->maxImageHeight) {
        *height = caps->maxImageHeight;
    }
}

int main(void)
{
    palLog(nullptr, "Running swapchain itest...");

    Timer timer = {0};
    timer.frequency = palGetPerformanceFrequency();
    timer.startTime = palGetPerformanceCounter();
    double lastColorTime = getTime(&timer);

    int ret = 0;
    PalEventDriver* eventDriver = nullptr;
    PalWindow* window = nullptr;
    PalSurface* surface = nullptr;
    PalSwapchain* swapchain = nullptr;
    PalSemaphore* acquireSemaphore = nullptr;
    PalSemaphore* renderFinishedSemaphore = nullptr;
    PalImage* swapchainImages[MAX_SWAPCHAIN_IMAGES] = {0};
    PalImageView* swapchainViews[MAX_SWAPCHAIN_IMAGES] = {0};
    uint32_t imageCount = 0;
    PalBool videoInitialized = PAL_FALSE;

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = PAL_ADAPTER_FEATURE_SWAPCHAIN | PAL_ADAPTER_FEATURE_FENCE_RESET,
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

    PalEventDriverCreateInfo eventDriverInfo = {0};
    PalResult result = palCreateEventDriver(&eventDriverInfo, &eventDriver);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create event driver", result);
        ret = -1;
        goto cleanup;
    }

    result = palInitVideo(nullptr, eventDriver, nullptr);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to initialize video system", result);
        ret = -1;
        goto cleanup;
    }
    videoInitialized = PAL_TRUE;

    PalVideoFeatures videoFeatures = palGetVideoFeatures();
    PalWindowCreateInfo windowInfo = {0};
    windowInfo.monitor = nullptr;
    windowInfo.width = 640;
    windowInfo.height = 480;
    windowInfo.show = PAL_TRUE;
    windowInfo.title = "Swapchain Clear & Present Itest";
    windowInfo.style = PAL_WINDOW_STYLE_RESIZABLE;

    if (!(videoFeatures & PAL_VIDEO_FEATURE_DECORATED_WINDOW)) {
        windowInfo.style |= PAL_WINDOW_STYLE_BORDERLESS;
    }

    result = palCreateWindow(&windowInfo, &window);
    if (result != PAL_RESULT_SUCCESS || !window) {
        logResultError("Failed to create window", result);
        ret = -1;
        goto cleanup;
    }

    PalWindowHandleInfo handleInfo = {0};
    palGetWindowHandleInfo(window, &handleInfo);

    result = palCreateSurface(
        env.device,
        handleInfo.nativeWindow,
        handleInfo.nativeInstance,
        getWindowInstanceType(),
        &surface);

    if (result != PAL_RESULT_SUCCESS || !surface) {
        logResultError("Failed to create presentation surface", result);
        ret = -1;
        goto cleanup;
    }

    uint64_t caps = palGetNativeHandleCapabilities(env.adapter);
    if (caps == 0) {
        return PAL_TRUE;
    }

    if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_SURFACE, surface, "Surface")) {
        ret = -1;
        goto cleanup;
    }

    if (!palCanQueuePresent(env.queue, surface)) {
        palLog(nullptr, "Graphics queue does not support presentation to this surface");
        ret = -1;
        goto cleanup;
    }

    PalSurfaceCapabilities surfaceCaps = {0};
    palGetSurfaceCapabilities(env.device, surface, &surfaceCaps);

    imageCount = surfaceCaps.minImageCount + 1;
    if (surfaceCaps.maxImageCount > 0 && imageCount > surfaceCaps.maxImageCount) {
        imageCount = surfaceCaps.maxImageCount;
    }
    if (imageCount > MAX_SWAPCHAIN_IMAGES) {
        imageCount = MAX_SWAPCHAIN_IMAGES;
    }

    uint32_t currentWidth = 640;
    uint32_t currentHeight = 480;
    if (videoFeatures & PAL_VIDEO_FEATURE_WINDOW_GET_SIZE) {
        palGetWindowSize(window, &currentWidth, &currentHeight);
    }
    clampSwapchainExtent(&surfaceCaps, &currentWidth, &currentHeight);

    PalSwapchainCreateInfo swapchainInfo = {0};
    swapchainInfo.clipped = PAL_TRUE;
    swapchainInfo.width = currentWidth;
    swapchainInfo.height = currentHeight;
    swapchainInfo.imageCount = imageCount;
    swapchainInfo.imageArrayLayerCount = 1;
    swapchainInfo.presentMode = selectPresentMode(surfaceCaps.supportedPresentModes);
    swapchainInfo.compositeAlpha = selectCompositeAlpha(surfaceCaps.supportedCompositeAlphas);
    swapchainInfo.format = selectSurfaceFormat(surfaceCaps.supportedFormats);

    result = palCreateSwapchain(env.device, env.queue, surface, &swapchainInfo, &swapchain);
    if (result != PAL_RESULT_SUCCESS || !swapchain) {
        logResultError("Failed to create swapchain", result);
        ret = -1;
        goto cleanup;
    }

    if (!verifyNativeHandle(caps, PAL_NATIVE_HANDLE_TYPE_SWAPCHAIN, swapchain, "Swapchain")) {
        ret = -1;
        goto cleanup;
    }

    if (!createSwapchainImageViews(env.device, swapchain, imageCount, swapchainImages, swapchainViews)) {
        ret = -1;
        goto cleanup;
    }

    result = palCreateSemaphore(env.device, PAL_FALSE, &acquireSemaphore);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create acquire semaphore", result);
        ret = -1;
        goto cleanup;
    }

    result = palCreateSemaphore(env.device, PAL_FALSE, &renderFinishedSemaphore);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create render finished semaphore", result);
        ret = -1;
        goto cleanup;
    }

    palSetEventDispatchMode(eventDriver, PAL_EVENT_TYPE_WINDOW_CLOSE, PAL_DISPATCH_MODE_POLL);
    palSetEventDispatchMode(eventDriver, PAL_EVENT_TYPE_WINDOW_SIZE, PAL_DISPATCH_MODE_POLL);
    palSetEventDispatchMode(eventDriver, PAL_EVENT_TYPE_KEYDOWN, PAL_DISPATCH_MODE_POLL);

    const float clearColors[4][4] = {
        {0.85f, 0.20f, 0.20f, 1.0f},
        {0.20f, 0.75f, 0.30f, 1.0f},
        {0.20f, 0.40f, 0.85f, 1.0f},
        {0.85f, 0.70f, 0.15f, 1.0f},
    };

    uint32_t colorIndex = 0;
    PalBool needsResize = PAL_FALSE;
    PalBool running = PAL_TRUE;

    while (running) {
        palUpdateVideo();

        PalEvent event;
        while (palPollEvent(eventDriver, &event)) {
            switch (event.type) {
            case PAL_EVENT_TYPE_WINDOW_CLOSE: {
                running = PAL_FALSE;
                break;
            }

            case PAL_EVENT_TYPE_WINDOW_SIZE: {
                uint32_t newW = 0;
                uint32_t newH = 0;
                palUnpackUint32(event.data, &newW, &newH);
                if (newW > 0 && newH > 0) {
                    currentWidth = newW;
                    currentHeight = newH;
                    needsResize = PAL_TRUE;
                }
                break;
            }

            case PAL_EVENT_TYPE_KEYDOWN: {
                PalKeycode keycode = 0;
                palUnpackUint32(event.data, &keycode, nullptr);
                if (keycode == PAL_KEYCODE_ESCAPE) {
                    running = PAL_FALSE;
                }
                break;
            }
            }
        }

        if (!running) {
            break;
        }

        if (needsResize) {
            if (videoFeatures & PAL_VIDEO_FEATURE_WINDOW_GET_SIZE) {
                palGetWindowSize(window, &currentWidth, &currentHeight);
            }

            if (currentWidth == 0 || currentHeight == 0) {
                continue;
            }

            palGetSurfaceCapabilities(env.device, surface, &surfaceCaps);
            clampSwapchainExtent(&surfaceCaps, &currentWidth, &currentHeight);

            palWaitQueue(env.queue);
            destroySwapchainImageViews(swapchainViews, imageCount);

            result = palResizeSwapchain(swapchain, currentWidth, currentHeight);
            if (result != PAL_RESULT_SUCCESS) {
                logResultError("Failed to resize swapchain", result);
                ret = -1;
                goto cleanup;
            }

            if (!createSwapchainImageViews(env.device, swapchain, imageCount, swapchainImages, swapchainViews)) {
                ret = -1;
                goto cleanup;
            }

            needsResize = PAL_FALSE;
        }

        double now = getTime(&timer);
        if (now - lastColorTime >= COLOR_CHANGE_INTERVAL) {
            colorIndex = (colorIndex + 1) % 4;
            lastColorTime = now;
        }

        PalSwapchainNextImageInfo nextImageInfo = {0};
        nextImageInfo.timeout = PAL_INFINITE;
        nextImageInfo.signalSemaphore = acquireSemaphore;
        nextImageInfo.fence = nullptr;

        uint32_t imageIndex = 0;
        result = palGetNextSwapchainImage(swapchain, &nextImageInfo, &imageIndex);
        if (palGetResultCode(result) == PAL_RESULT_CODE_OUT_OF_DATE) {
            needsResize = PAL_TRUE;
            continue;
        }

        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to acquire next swapchain image", result);
            ret = -1;
            goto cleanup;
        }

        if (!beginOneTimeCommands(&env)) {
            ret = -1;
            goto cleanup;
        }

        PalImageSubresourceRange subresourceRange = {0};
        subresourceRange.aspect = PAL_IMAGE_ASPECT_COLOR;
        subresourceRange.startMipLevel = 0;
        subresourceRange.mipLevelCount = 1;
        subresourceRange.startArrayLayer = 0;
        subresourceRange.arrayLayerCount = 1;

        PalBarrierInfo toColorBarrier = {0};
        toColorBarrier.oldState = PAL_USAGE_STATE_UNDEFINED;
        toColorBarrier.newState = PAL_USAGE_STATE_COLOR_ATTACHMENT_WRITE;
        toColorBarrier.srcStages = PAL_PIPELINE_STAGE_NONE;
        toColorBarrier.dstStages = PAL_PIPELINE_STAGE_COLOR_ATTACHMENT;
        palCmdImageBarrier(env.cmdBuffer, swapchainImages[imageIndex], &subresourceRange, &toColorBarrier);

        PalAttachmentDesc colorAttachment = {0};
        colorAttachment.imageView = swapchainViews[imageIndex];
        colorAttachment.loadOp = PAL_LOAD_OP_CLEAR;
        colorAttachment.storeOp = PAL_STORE_OP_STORE;
        colorAttachment.clearValue.color[0] = clearColors[colorIndex][0];
        colorAttachment.clearValue.color[1] = clearColors[colorIndex][1];
        colorAttachment.clearValue.color[2] = clearColors[colorIndex][2];
        colorAttachment.clearValue.color[3] = clearColors[colorIndex][3];

        PalRenderingInfo renderingInfo = {0};
        renderingInfo.colorAttachments = &colorAttachment;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.renderArea.x = 0;
        renderingInfo.renderArea.y = 0;
        renderingInfo.renderArea.width = currentWidth;
        renderingInfo.renderArea.height = currentHeight;
        renderingInfo.viewCount = 1;
        renderingInfo.arrayLayerCount = 1;

        palCmdBeginRendering(env.cmdBuffer, &renderingInfo);
        palCmdEndRendering(env.cmdBuffer);

        PalBarrierInfo toPresentBarrier = {0};
        toPresentBarrier.oldState = PAL_USAGE_STATE_COLOR_ATTACHMENT_WRITE;
        toPresentBarrier.newState = PAL_USAGE_STATE_PRESENT;
        toPresentBarrier.srcStages = PAL_PIPELINE_STAGE_COLOR_ATTACHMENT;
        toPresentBarrier.dstStages = PAL_PIPELINE_STAGE_NONE;
        palCmdImageBarrier(env.cmdBuffer, swapchainImages[imageIndex], &subresourceRange, &toPresentBarrier);

        result = palCmdEnd(env.cmdBuffer);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to end swapchain command buffer", result);
            ret = -1;
            goto cleanup;
        }

        PalCommandBufferSubmitInfo submitInfo = {0};
        submitInfo.cmdBuffer = env.cmdBuffer;
        submitInfo.waitSemaphore = acquireSemaphore;
        submitInfo.waitStages = PAL_PIPELINE_STAGE_COLOR_ATTACHMENT;
        submitInfo.signalSemaphore = renderFinishedSemaphore;
        submitInfo.signalStages = PAL_PIPELINE_STAGE_COLOR_ATTACHMENT;
        submitInfo.fence = env.fence;

        result = palSubmitCommandBuffer(env.queue, &submitInfo);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to submit swapchain command buffer", result);
            ret = -1;
            goto cleanup;
        }

        result = palPresentSwapchain(swapchain, imageIndex, renderFinishedSemaphore);
        if (palGetResultCode(result) == PAL_RESULT_CODE_OUT_OF_DATE) {
            needsResize = PAL_TRUE;
        } else if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to present swapchain image", result);
            ret = -1;
            goto cleanup;
        }

        result = palWaitFence(env.fence, PAL_INFINITE);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed waiting on frame fence", result);
            ret = -1;
            goto cleanup;
        }

        result = palResetFence(env.fence);
        if (result != PAL_RESULT_SUCCESS) {
            logResultError("Failed to reset frame fence", result);
            ret = -1;
            goto cleanup;
        }

        PalAdapterFeatures enabledFeatures = palGetAdapterFeatures(env.adapter);
        if (enabledFeatures & PAL_ADAPTER_FEATURE_FENCE_RESET) {
            palResetFence(env.fence);
        }
    }

cleanup:
    if (env.queue) {
        palWaitQueue(env.queue);
    }

    if (renderFinishedSemaphore) {
        palDestroySemaphore(renderFinishedSemaphore);
    }

    if (acquireSemaphore) {
        palDestroySemaphore(acquireSemaphore);
    }

    destroySwapchainImageViews(swapchainViews, imageCount);

    if (swapchain) {
        palDestroySwapchain(swapchain);
    }

    if (surface) {
        palDestroySurface(surface);
    }

    if (window) {
        palDestroyWindow(window);
    }

    if (videoInitialized) {
        palShutdownVideo();
    }

    if (eventDriver) {
        palDestroyEventDriver(eventDriver);
    }

    destroyGraphicsTestEnv(&env);
    return ret;
}