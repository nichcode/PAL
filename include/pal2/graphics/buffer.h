/**
 * @file buffer.h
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

#ifndef PAL_GRAPHICS_BUFFER_H
#define PAL_GRAPHICS_BUFFER_H

#include "device.h"
#include "memory.h"
#include "pal2/core/base.h"
#include "pal2/core/result.h"

/**
 * @typedef PalDeviceAddress
 * @brief Device address.
 *
 * Identifies the address of a buffer in GPU memory.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint64_t PalDeviceAddress;

/**
 * @typedef PalBufferUsages
 * @brief Buffer usages.
 *
 * Identifies how a buffer may be used.
 *
 * Multiple buffer usages can be OR'ed together using bitwise OR operator (`|`).
 *
 * All values of this type follow the format `PAL_BUFFER_USAGE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalBufferUsages;

/**
 * @typedef PalBufferMemoryUsage
 * @brief Buffer memory usage.
 *
 * Identifies how memory is provided for a buffer.
 *
 * All values of this type follow the format `PAL_BUFFER_MEMORY_USAGE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalBufferMemoryUsage;

/**
 * @struct PalBuffer
 * @brief Opaque handle to a buffer.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalBuffer PalBuffer;

/**
 * @defgroup buffer_usages Buffer Usages
 * @ingroup pal_graphics
 * @{
 */
#define PAL_BUFFER_USAGE_VERTEX (1U << 0)                         /**< Vertex buffer. */
#define PAL_BUFFER_USAGE_INDEX (1U << 1)                          /**< Index buffer. */
#define PAL_BUFFER_USAGE_UNIFORM (1U << 2)                        /**< Uniform buffer. */
#define PAL_BUFFER_USAGE_STORAGE (1U << 3)                        /**< Storage buffer. */
#define PAL_BUFFER_USAGE_TRANSFER_SRC (1U << 4)                   /**< Source of a transfer (copy) operation. */
#define PAL_BUFFER_USAGE_TRANSFER_DST (1U << 5)                   /**< Destination of a transfer (copy) operation. */
#define PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE (1U << 6)         /**< Acceleration structure storage. */
#define PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH (1U << 7) /**< Build scratch memory. */
#define PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_READ_ONLY_INPUT (1U << 8) /**< Read-only build input. */
#define PAL_BUFFER_USAGE_DEVICE_ADDRESS (1U << 9)                         /**< Buffer device address queries. */
#define PAL_BUFFER_USAGE_INDIRECT (1U << 10)                              /**< Indirect draw or dispatch arguments. */
/** @} */

/**
 * @defgroup buffer_memory_usages Buffer Memory Usages
 * @ingroup pal_graphics
 * @{
 */
#define PAL_BUFFER_MEMORY_USAGE_MANUAL 0            /**< PAL should not allocate memory for the buffer. */
#define PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY 1     /**< PAL allocates GPU memory for the buffer. */
#define PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD 2   /**< PAL allocates CPU upload memory for the buffer. */
#define PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_READBACK 3 /**< PAL allocates CPU readback memory for the buffer. */
#define PAL_BUFFER_MEMORY_USAGE_COUNT 4             /**< Number of buffer memory usages. */
/** @} */

/**
 * @struct PalBufferCopyInfo
 * @brief Buffer copy information.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalBufferCopyInfo {
    uint64_t size;      /**< Number of bytes to copy. */
    uint64_t dstOffset; /**< Offset in bytes in destination buffer. */
    uint64_t srcOffset; /**< Offset in bytes in source buffer. */
} PalBufferCopyInfo;

/**
 * @struct PalBufferCreateInfo
 * @brief Buffer creation parameters.
 *
 * `memoryUsage` may be one of the following:
 * - PAL_BUFFER_MEMORY_USAGE_MANUAL - PAL does not allocate
 *   memory for the buffer. Call @ref palGetBufferMemoryRequirements() to get the
 *   memory requirement of the buffer and allocate memory with @ref palAllocateMemory()
 *   after the buffer has been created. Users are required to free the allocated
 *   memory with @ref palFreeMemory() when no longer needed.
 * - PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY - PAL allocates GPU
 *   only memory for the buffer after creation.
 * - PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD - PAL allocates CPU
 *   upload memory for the buffer after creation.
 * - PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_READBACK - PAL allocates CPU
 *   readback memory for the buffer after creation.
 *
 * This struct is used only during @ref palCreateBuffer() and may be
 * discarded after the function returns.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalBufferCreateInfo {
    uint64_t size;                    /**< Size in bytes. */
    PalBufferUsages usages;           /**< Bitmask of supported buffer usages. */
    PalBufferMemoryUsage memoryUsage; /**< Buffer memory usage. */
} PalBufferCreateInfo;

/**
 * @brief Creates a buffer.
 *
 * The created buffer must be destroyed using @ref palDestroyBuffer().
 *
 * Valid Usage:
 * - `info` must remain valid for the duration of this call.
 * - [BUFFER_DEVICE_ADDRESS_NOT_ENABLED] If `info->usages` includes @ref PAL_BUFFER_USAGE_DEVICE_ADDRESS, @ref
 *   PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS must be supported and enabled by `device`.
 * - [RAY_TRACING_NOT_ENABLED] If `info->usages` includes @ref PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE, @ref
 *   PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH, or @ref PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_READ_ONLY_INPUT,
 *   @ref PAL_ADAPTER_FEATURE_RAY_TRACING must be supported and enabled by `device`.
 * - [INDIRECT_DRAW_OR_DISPATCH_NOT_ENABLED] If `info->usages` includes @ref PAL_BUFFER_USAGE_INDIRECT, @ref
 *   PAL_ADAPTER_FEATURE_INDIRECT_DRAW or @ref PAL_ADAPTER_FEATURE_INDIRECT_DISPATCH must be supported and enabled by
 *   `device`.
 * - [DEVICE_CONCURRENT_ACCESS] `device` must not be accessed concurrently by multiple threads.
 *
 * @param[in] device Device that creates the buffer.
 * @param[in] info Pointer to a PalBufferCreateInfo struct that specifies parameters.
 * @param[out] buffer Pointer to a PalBuffer to receive the created buffer.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `device` must be externally synchronized.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_PLATFORM_FAILURE
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palDestroyBuffer
 */
PAL_API PalResult PAL_CALL palCreateBuffer(
    PalDevice* device,
    const PalBufferCreateInfo* info,
    PalBuffer** buffer);

/**
 * @brief Destroys a buffer.
 *
 * Valid Usage:
 * - [DEVICE_CONCURRENT_ACCESS] The device used to create `buffer` must not be accessed concurrently by multiple
 *   threads.
 *
 * @param[in] buffer Buffer to destroy.
 *
 * @thread-safety The device used to create `buffer` must be externally synchronized.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palCreateBuffer
 */
PAL_API void PAL_CALL palDestroyBuffer(PalBuffer* buffer);

/**
 * @brief Gets memory requirements for the provided buffer.
 *
 * Valid Usage:
 * - [INVALID_ARGUMENT] `buffer` and `requirements` must not be `nullptr`.
 *
 * @param[in] buffer Buffer to query memory requirements on.
 * @param[out] requirements Pointer to a PalMemoryRequirements to fill.
 *
 * @thread-safety `requirements` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API void PAL_CALL palGetBufferMemoryRequirements(
    PalBuffer* buffer,
    PalMemoryRequirements* requirements);

/**
 * @brief Binds an allocated memory to a buffer.
 *
 * Get the requirements with @ref palGetBufferMemoryRequirements().
 *
 * Valid Usage:
 * - [BUFFER_ALREADY_BOUND] `buffer` must not already have memory bound.
 * - [BUFFER_MEMORY_TYPE_MISMATCH] `memory` must have been allocated with a memory type supported by `buffer`.
 * - [BUFFER_MEMORY_BIND_SIZE] `memory` size minus `offset` must be at least the size required by `buffer`.
 * - [BUFFER_MEMORY_BIND_ALIGNMENT] `offset` must be a multiple of the alignment required by `buffer`.
 * - [BUFFER_CONCURRENT_ACCESS] `buffer` must not be accessed concurrently by multiple threads.
 *
 * @param[in] buffer Buffer to bind memory to.
 * @param[in] memory Memory to bind.
 * @param[in] offset Starting point within the memory.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `buffer` must be externally synchronized.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_PLATFORM_FAILURE
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palGetBufferMemoryRequirements
 */
PAL_API PalResult PAL_CALL palBindBufferMemory(
    PalBuffer* buffer,
    PalMemory* memory,
    uint64_t offset);

/**
 * @brief Maps buffer to CPU visible address space.
 *
 * Only `PAL_MEMORY_TYPE_CPU_UPLOAD` and `PAL_MEMORY_TYPE_CPU_READBACK` can be mapped to
 * CPU visible space. Mapping `PAL_MEMORY_TYPE_GPU_ONLY` will fail and return
 * `PAL_RESULT_CODE_INVALID_OPERATION`.
 *
 * Valid Usage:
 * - [BUFFER_NOT_BOUND] `buffer` must have memory bound before this call.
 * - [BUFFER_ALREADY_MAPPED] `buffer` must not already be mapped.
 * - [BUFFER_MAP_RANGE] `offset + size` must not exceed the size of `buffer`.
 * - [BUFFER_CONCURRENT_ACCESS] `buffer` must not be accessed concurrently by multiple threads.
 *
 * @param[in] buffer Pointer to buffer to map. Memory must be bound.
 * @param[in] offset Starting point within the buffer.
 * @param[in] size Number of bytes to map from the offset.
 * @param[out] ptr Pointer to a void* to receive the mapped memory.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `buffer` must be externally synchronized.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_PLATFORM_FAILURE
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palUnmapBuffer
 */
PAL_API PalResult PAL_CALL palMapBuffer(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    void** ptr);

/**
 * @brief Unmaps buffer from CPU visible address space.
 *
 * After this call, the CPU pointer must not be used anymore.
 *
 * Valid Usage:
 * - [BUFFER_NOT_MAPPED] `buffer` must be currently mapped before this call.
 * - [BUFFER_CONCURRENT_ACCESS] `buffer` must not be accessed concurrently by multiple threads.
 *
 * @param[in] buffer Pointer to buffer to unmap.
 *
 * @thread-safety `buffer` must be externally synchronized.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palMapBuffer
 */
PAL_API void PAL_CALL palUnmapBuffer(PalBuffer* buffer);

/**
 * @brief Gets the device address of the provided buffer.
 *
 * Valid Usage:
 * - [BUFFER_MISSING_DEVICE_ADDRESS_USAGE] `buffer` must have been created with @ref PAL_BUFFER_USAGE_DEVICE_ADDRESS.
 *
 * @param[in] buffer Buffer to get its device address.
 * @return Buffer device address on success or `0` on failure.
 *
 * @thread-safety `buffer` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API PalDeviceAddress PAL_CALL palGetBufferDeviceAddress(PalBuffer* buffer);

#endif // PAL_GRAPHICS_BUFFER_H