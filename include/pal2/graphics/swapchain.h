/**
 * @file swapchain.h
 *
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

#ifndef PAL_GRAPHICS_SWAPCHAIN_H
#define PAL_GRAPHICS_SWAPCHAIN_H

#include "device.h"
#include "pal2/core/base.h"
#include "pal2/core/result.h"
#include "queue.h"
#include "surface.h"

#include "image.h"
#include "sync.h"

/**
 * @struct PalSwapchain
 * @brief Opaque handle to a swapchain.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalSwapchain PalSwapchain;

/**
 * @struct PalSwapchainNextImageInfo
 * @brief Swapchain next image information.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalSwapchainNextImageInfo {
    uint64_t timeout;              /**< Timeout in milliseconds. */
    PalSemaphore* signalSemaphore; /**< Semaphore to signal when the image is acquired. */
    PalFence* fence;               /**< Fence to signal when the image is acquired. */
} PalSwapchainNextImageInfo;

/**
 * @struct PalSwapchainCreateInfo
 * @brief Swapchain creation parameters.
 *
 * This struct is used only during @ref palCreateSwapchain() and may be
 * discarded after the function returns.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalSwapchainCreateInfo {
    PalBool clipped;                  /**< Whether to discard pixels that are not visible. */
    uint32_t width;                   /**< Width in pixels. */
    uint32_t height;                  /**< Height in pixels. */
    uint32_t imageCount;              /**< Number of images or back buffers. */
    uint32_t imageArrayLayerCount;    /**< Number of array layers. */
    PalPresentMode presentMode;       /**< Present mode. */
    PalCompositeAlpha compositeAlpha; /**< Composite alpha. */
    PalSurfaceFormat format;          /**< Swapchain format. */
} PalSwapchainCreateInfo;

/**
 * @brief Creates a swapchain.
 *
 * The created swapchain must be destroyed using @ref palDestroySwapchain().
 *
 * This function creates a swapchain using the specified creation parameters.
 * PAL does not copy its contents.
 *
 * Valid Usage:
 * - `info` must remain valid for the duration of this call.
 * - [SWAPCHAIN_NOT_ENABLED] @ref PAL_ADAPTER_FEATURE_SWAPCHAIN must be supported and enabled by `device`.
 * - [SWAPCHAIN_QUEUE_NOT_GRAPHICS] `queue` must be a graphics queue (@ref PAL_QUEUE_TYPE_GRAPHICS).
 * - [DEVICE_CONCURRENT_ACCESS] `device` must not be accessed concurrently by multiple threads.
 *
 * @param[in] device Device that creates the swapchain.
 * @param[in] queue Queue to create swapchain with.
 * @param[in] surface Surface to create swapchain with.
 * @param[in] info Swapchain creation parameters.
 * @param[out] swapchain Output handle to receive the created swapchain.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `device` must be externally synchronized.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palDestroySwapchain
 */
PAL_API PalResult PAL_CALL palCreateSwapchain(
    PalDevice* device,
    PalQueue* queue,
    PalSurface* surface,
    const PalSwapchainCreateInfo* info,
    PalSwapchain** swapchain);

/**
 * @brief Destroys a swapchain.
 *
 * Valid Usage:
 * - [DEVICE_CONCURRENT_ACCESS] The device used to create `swapchain` must not be accessed concurrently by multiple
 *   threads.
 *
 * @param[in] swapchain Swapchain to destroy.
 *
 * @thread-safety The device used to create `swapchain` must be externally synchronized.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palCreateSwapchain
 */
PAL_API void PAL_CALL palDestroySwapchain(PalSwapchain* swapchain);

/**
 * @brief Gets a swapchain image by index.
 *
 * Valid Usage:
 * - [SWAPCHAIN_IMAGE_INDEX_OUT_OF_BOUNDS] `imageIndex` must be less than the image count of `swapchain`.
 *
 * @param[in] swapchain Swapchain to get image from.
 * @param[in] imageIndex Index of the swapchain image.
 * @return A pointer to the image on success otherwise `nullptr` on failure.
 *
 * @thread-safety Thread safe.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palGetNextSwapchainImage
 */
PAL_API PalImage* PAL_CALL palGetSwapchainImage(
    PalSwapchain* swapchain,
    uint32_t imageIndex);

/**
 * @brief Acquires the next available image from the swapchain.
 *
 * Valid Usage:
 * - [SWAPCHAIN_ACQUIRE_SEMAPHORE_NOT_BINARY] If `info->signalSemaphore` is not `nullptr`, it must be a binary
 *   semaphore.
 * - [SWAPCHAIN_CONCURRENT_ACCESS] `swapchain` must not be accessed concurrently by multiple threads.
 *
 * @param[in] swapchain Swapchain to get image index from.
 * @param[in] info Next image acquisition parameters.
 * @param[out] index Output to receive the next image index.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `swapchain` must be externally synchronized.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_TIMEOUT
 * @result-code @ref PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palGetSwapchainImage
 */
PAL_API PalResult PAL_CALL palGetNextSwapchainImage(
    PalSwapchain* swapchain,
    const PalSwapchainNextImageInfo* info,
    uint32_t* index);

/**
 * @brief Presents a swapchain image.
 *
 * Valid Usage:
 * - [SWAPCHAIN_IMAGE_INDEX_OUT_OF_BOUNDS] `imageIndex` must be less than the image count of `swapchain`.
 * - [SWAPCHAIN_IMAGE_NOT_ACQUIRED] `imageIndex` must refer to a currently acquired swapchain image.
 * - [NOT_MAIN_THREAD] Must be called from the main thread (the thread that called `palInitGraphics`).
 *
 * @param[in] swapchain Swapchain containing the image to present.
 * @param[in] imageIndex Index of the swapchain image to present.
 * @param[in] waitSemaphore Semaphore to wait on before presenting the image.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety Must be called from the main thread.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API PalResult PAL_CALL palPresentSwapchain(
    PalSwapchain* swapchain,
    uint32_t imageIndex,
    PalSemaphore* waitSemaphore);

/**
 * @brief Resizes the specified swapchain.
 *
 * Valid Usage:
 * - [SWAPCHAIN_IMAGES_IN_USE] Swapchain images must not be in use when this call is made.
 * - [SWAPCHAIN_IMAGE_VIEWS_ALIVE] Image views referencing the old swapchain images must be destroyed before this call.
 * - [SWAPCHAIN_CONCURRENT_ACCESS] `swapchain` must not be accessed concurrently by multiple threads.
 *
 * @param[in] swapchain Swapchain to resize.
 * @param[in] newWidth New swapchain width.
 * @param[in] newHeight New swapchain height.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `swapchain` must be externally synchronized.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_DEVICE_LOST.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API PalResult PAL_CALL palResizeSwapchain(
    PalSwapchain* swapchain,
    uint32_t newWidth,
    uint32_t newHeight);

#endif // PAL_GRAPHICS_SWAPCHAIN_H