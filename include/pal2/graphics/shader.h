/**
 * @file shader.h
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

#ifndef PAL_GRAPHICS_SHADER_H
#define PAL_GRAPHICS_SHADER_H

#include "descriptor.h"
#include "device.h"
#include "pal2/core/base.h"
#include "pal2/core/result.h"
#include "vertex.h"

/**
 * @typedef PalShaderStage
 * @brief Shader stage.
 *
 * Identifies the pipeline stage a shader runs in.
 *
 * All values of this type follow the format `PAL_SHADER_STAGE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalShaderStage;

/**
 * @struct PalShader
 * @brief Opaque handle to a shader.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalShader PalShader;

/**
 * @brief Maximum size of a shader entry name, including the NULL terminator.
 * @ingroup pal_graphics
 */
#define PAL_SHADER_ENTRY_NAME_SIZE 32

/**
 * @defgroup shader_stages Shader Stages
 * @ingroup pal_graphics
 * @{
 */
#define PAL_SHADER_STAGE_UNDEFINED 0 /**< Invalid shader stage. */
#define PAL_SHADER_STAGE_VERTEX 1
#define PAL_SHADER_STAGE_FRAGMENT 2
#define PAL_SHADER_STAGE_COMPUTE 3
#define PAL_SHADER_STAGE_GEOMETRY 4
#define PAL_SHADER_STAGE_MESH 5
#define PAL_SHADER_STAGE_TASK 6
#define PAL_SHADER_STAGE_TESSELLATION_CONTROL 7
#define PAL_SHADER_STAGE_TESSELLATION_EVALUATION 8
#define PAL_SHADER_STAGE_RAYGEN 9
#define PAL_SHADER_STAGE_CLOSEST_HIT 10
#define PAL_SHADER_STAGE_ANY_HIT 11
#define PAL_SHADER_STAGE_MISS 12
#define PAL_SHADER_STAGE_INTERSECTION 13
#define PAL_SHADER_STAGE_CALLABLE 14
#define PAL_SHADER_STAGE_COUNT 15 /**< Number of shader stages. */
/** @} */

/**
 * @struct PalMeshShaderCapabilities
 * @brief Adapter mesh shader capabilities.
 *
 * Filled in by @ref palQueryMeshShaderCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalMeshShaderCapabilities {
    uint32_t maxOutputPrimitives;         /**< Maximum number of primitives per mesh workgroup. */
    uint32_t maxOutputVertices;           /**< Maximum number of vertices per mesh workgroup. */
    uint32_t maxWorkGroupInvocations;     /**< Maximum mesh invocations across all workgroups. */
    uint32_t maxTaskWorkGroupInvocations; /**< Maximum task invocations across all workgroups. */
    uint32_t maxWorkGroupCount[3];        /**< Maximum mesh workgroups per dimension. */
    uint32_t maxTaskWorkGroupCount[3];    /**< Maximum task workgroups per dimension. */
} PalMeshShaderCapabilities;

/**
 * @struct PalShaderEntryInfo
 * @brief Shader entry information.
 *
 * `entryName` must not be greater than `PAL_SHADER_ENTRY_NAME_SIZE`.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalShaderEntryInfo {
    const char* entryName;       /**< Shader entry name (NULL-terminated). */
    PalShaderStage stage;        /**< Shader entry stage. */
    uint32_t patchControlPoints; /**< Patch control points for tessellation shaders. */
} PalShaderEntryInfo;

/**
 * @struct PalShaderBindingInfo
 * @brief Shader descriptor binding reflection information.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef struct PalShaderBindingInfo {
    uint32_t set;             /**< Descriptor set index. */
    uint32_t binding;         /**< Binding slot index within the descriptor set. */
    PalDescriptorType type;   /**< Descriptor type. */
    uint32_t descriptorCount; /**< Number of descriptors. */
    uint32_t blockSize;       /**< Padded byte size for buffer descriptors. */
} PalShaderBindingInfo;

/**
 * @struct PalShaderVariable
 * @brief Shader stage input or output variable reflection.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef struct PalShaderVariable {
    uint32_t location;  /**< Location index. */
    PalVertexType type; /**< Data type. */
} PalShaderVariable;

/**
 * @struct PalShaderReflectionInfo
 * @brief Shader reflection information.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 */
typedef struct PalShaderReflectionInfo {
    PalShaderBindingInfo* bindings; /**< Descriptor bindings. */
    PalShaderVariable* inputs;      /**< Stage input variables. */
    PalShaderVariable* outputs;     /**< Stage output variables. */
    uint32_t bindingCount;          /**< Number of descriptor bindings. */
    uint32_t inputCount;            /**< Number of stage input variables. */
    uint32_t outputCount;           /**< Number of stage output variables. */
    uint32_t pushConstantOffset;    /**< Push constant offset in bytes. */
    uint32_t pushConstantSize;      /**< Push constant size in bytes. */
    uint32_t localSize[3];          /**< Compute, mesh or task workgroup size (`x`, `y`, `z`). */
} PalShaderReflectionInfo;

/**
 * @struct PalShaderCreateInfo
 * @brief Shader creation parameters.
 *
 * This struct is used only during @ref palCreateShader() and may be
 * discarded after the function returns.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalShaderCreateInfo {
    const void* code;            /**< Shader code or bytecode. */
    PalShaderEntryInfo* entries; /**< Shader entries. */
    uint32_t codeSize;           /**< Size of shader code or bytecode in bytes. */
    uint32_t entryCount;         /**< Number of shader entries. */
} PalShaderCreateInfo;

/**
 * @brief Creates a shader.
 *
 * The created shader must be destroyed using @ref palDestroyShader().
 *
 * This function creates a shader using the specified creation parameters.
 * PAL does not copy its contents.
 *
 * Valid Usage:
 * - `info` must remain valid for the duration of this call.
 * - [SHADER_ENTRY_NAME_TOO_LONG] `entryName` length (including the NULL terminator) must not exceed @ref
 *   PAL_SHADER_ENTRY_NAME_SIZE.
 * - [GEOMETRY_SHADER_NOT_ENABLED] If any entry uses @ref PAL_SHADER_STAGE_GEOMETRY, @ref
 *   PAL_ADAPTER_FEATURE_GEOMETRY_SHADER must be supported and enabled by `device`.
 * - [MESH_SHADER_NOT_ENABLED] If any entry uses @ref PAL_SHADER_STAGE_MESH or @ref PAL_SHADER_STAGE_TASK, @ref
 *   PAL_ADAPTER_FEATURE_MESH_SHADER must be supported and enabled by `device`.
 * - [TESSELLATION_SHADER_NOT_ENABLED] If any entry uses @ref PAL_SHADER_STAGE_TESSELLATION_CONTROL or @ref
 *   PAL_SHADER_STAGE_TESSELLATION_EVALUATION, @ref PAL_ADAPTER_FEATURE_TESSELLATION_SHADER must be supported and
 *   enabled by `device`.
 * - [RAY_TRACING_NOT_ENABLED] If any entry uses a ray tracing stage, @ref PAL_ADAPTER_FEATURE_RAY_TRACING must be
 *   supported and enabled by `device`.
 * - [DEVICE_CONCURRENT_ACCESS] `device` must not be accessed concurrently by multiple threads.
 * - [SHADER_ENTRY_POINT_NOT_FOUND] Each `entryName` and `stage` in `info->entries` must exist in `info->code`.
 *
 * @param[in] device Device that creates the shader.
 * @param[in] info Shader creation parameters.
 * @param[out] shader Output handle to receive the created shader.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `device` must be externally synchronized.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED
 * @result-code @ref PAL_RESULT_CODE_INVALID_OPERATION
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palDestroyShader
 */
PAL_API PalResult PAL_CALL palCreateShader(
    PalDevice* device,
    const PalShaderCreateInfo* info,
    PalShader** shader);

/**
 * @brief Destroys a shader.
 *
 * Valid Usage:
 * - [DEVICE_CONCURRENT_ACCESS] The device used to create `shader` must not be accessed concurrently by multiple
 *   threads.
 *
 * @param[in] shader Shader to destroy.
 *
 * @thread-safety The device used to create `shader` must be externally synchronized.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palCreateShader
 */
PAL_API void PAL_CALL palDestroyShader(PalShader* shader);

/**
 * @brief Gets mesh shader feature capabilities of a device.
 *
 * Valid Usage:
 * - [INVALID_ARGUMENT] `device` and `caps` must not be `nullptr`.
 * - [MESH_SHADER_NOT_ENABLED] @ref PAL_ADAPTER_FEATURE_MESH_SHADER must be supported and enabled by `device`.
 *
 * @param[in] device Device to get its mesh shader capabilities.
 * @param[out] caps Output struct to receive the mesh shader capabilities.
 *
 * @thread-safety `caps` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API void PAL_CALL palQueryMeshShaderCapabilities(
    PalDevice* device,
    PalMeshShaderCapabilities* caps);

/**
 * @brief Checks if PAL has a built-in shader reflector for the specified shader format.
 * 
 * Valid Usage:
 * - The graphics system must be initialized before this call.
 * - format must have a single bit set
 *
 * @param[in] format Shader format to query.
 * @return `PAL_TRUE` if a built-in shader reflector exists for `format`, otherwise `PAL_FALSE`.
 *
 * @thread-safety This function is thread-safe.
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 *
 * @sa palReflectShader
 */
PAL_API PalBool PAL_CALL palHasBuiltinShaderReflector(PalShaderFormats format);

/**
 * @brief Reflects shader metadata.
 *
 * This function reflects metadata using built-in or custom shader reflectors.
 * This is a two-call function, set `info->bindings`, `info->inputs`, and `info->outputs`
 * to `nullptr` and `info->bindingCount`, `info->inputCount`, and `info->outputCount` to
 * `0` to get the number of available resources. Allocate the arrays and call this
 * function again with the array pointers set to the allocated arrays and their counts
 * set to the capacity of each array.
 *
 * If a specified count is less than the number of available resources, only the items
 * that fit in the array will be written.
 *
 * Valid Usage:
 * - The graphics system must be initialized before this call.
 * - [SHADER_ENTRY_NAME_TOO_LONG] `entryName` length (including the NULL terminator) must not exceed @ref
 *   PAL_SHADER_ENTRY_NAME_SIZE.
 * - [SHADER_REFLECTION_NOT_SUPPORTED] The shader format of `code` must be supported by a built-in reflector, check with
 *   @ref palHasBuiltinShaderReflector() or or @ref PAL_ADAPTER_FEATURE_SHADER_REFLECTION
 *   must be supported by `adapter`.
 *
 * @param[in] adapter Adapter to reflect the shader for.
 * @param[in] code Shader code or bytecode.
 * @param[in] codeSize Size of shader code or bytecode in bytes.
 * @param[in] entryName Shader entry name (NULL-terminated).
 * @param[in] stage Shader stage of the entry point.
 * @param[in, out] info Pointer to a PalShaderReflectionInfo struct to receive the reflected metadata.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `info` must be per thread.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED
 * @result-code @ref PAL_RESULT_CODE_PLATFORM_FAILURE
 *
 * @since Added in version 2.2
 * @ingroup pal_graphics
 *
 * @sa palHasBuiltinShaderReflector
 */
PAL_API PalResult PAL_CALL palReflectShader(
    PalAdapter* adapter,
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info);

#endif // PAL_GRAPHICS_SHADER_H