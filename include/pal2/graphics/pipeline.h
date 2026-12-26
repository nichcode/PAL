/**
 * @file pipeline.h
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

#ifndef PAL_GRAPHICS_PIPELINE_H
#define PAL_GRAPHICS_PIPELINE_H

#include "device.h"
#include "format.h"
#include "pal2/core/base.h"
#include "pal2/core/result.h"
#include "vertex.h"

#include "descriptor.h"
#include "sampler.h"
#include "shader.h"

/**
 * @typedef PalPrimitiveTopology
 * @brief Primitive topology.
 *
 * Identifies how vertices are assembled into primitives.
 *
 * All values of this type follow the format `PAL_PRIMITIVE_TOPOLOGY_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalPrimitiveTopology;

/**
 * @typedef PalCullMode
 * @brief Cull mode.
 *
 * Identifies which faces are culled.
 *
 * All values of this type follow the format `PAL_CULL_MODE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalCullMode;

/**
 * @typedef PalFrontFace
 * @brief Front face.
 *
 * Identifies the winding order of front-facing triangles.
 *
 * All values of this type follow the format `PAL_FRONT_FACE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalFrontFace;

/**
 * @typedef PalPolygonMode
 * @brief Polygon mode.
 *
 * Identifies how polygons are rasterized.
 *
 * All values of this type follow the format `PAL_POLYGON_MODE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalPolygonMode;

/**
 * @typedef PalStencilFaceFlags
 * @brief Stencil face flags.
 *
 * Identifies the faces a stencil operation applies to.
 *
 * Multiple stencil face flags can be OR'ed together using bitwise OR operator (`|`).
 *
 * All values of this type follow the format `PAL_STENCIL_FACE_FLAG_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalStencilFaceFlags;

/**
 * @typedef PalStencilOp
 * @brief Stencil operation.
 *
 * Identifies the action taken on a stencil value.
 *
 * All values of this type follow the format `PAL_STENCIL_OP_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalStencilOp;

/**
 * @typedef PalBlendOp
 * @brief Blend operation.
 *
 * Identifies how source and destination colors are combined.
 *
 * All values of this type follow the format `PAL_BLEND_OP_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalBlendOp;

/**
 * @typedef PalBlendFactor
 * @brief Blend factor.
 *
 * Identifies the factor applied to a color during blending.
 *
 * All values of this type follow the format `PAL_BLEND_FACTOR_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalBlendFactor;

/**
 * @typedef PalColorMask
 * @brief Color mask.
 *
 * Identifies the color channels that are written.
 *
 * Multiple color masks can be OR'ed together using bitwise OR operator (`|`).
 *
 * All values of this type follow the format `PAL_COLOR_MASK_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalColorMask;

/**
 * @typedef PalFragmentShadingRate
 * @brief Fragment shading rate.
 *
 * Identifies the size of the pixel area shaded by one fragment.
 *
 * All values of this type follow the format `PAL_FRAGMENT_SHADING_RATE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalFragmentShadingRate;

/**
 * @typedef PalFragmentShadingRateCombinerOp
 * @brief Fragment shading rate combiner operation.
 *
 * Identifies how fragment shading rates are combined.
 *
 * All values of this type follow the format `PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalFragmentShadingRateCombinerOp;

/**
 * @typedef PalRayTracingShaderGroupType
 * @brief Ray tracing shader group type.
 *
 * Identifies the kind of a ray tracing shader group.
 *
 * All values of this type follow the format `PAL_RAY_TRACING_SHADER_GROUP_TYPE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalRayTracingShaderGroupType;

/**
 * @typedef PalResolveMode
 * @brief Resolve mode.
 *
 * Identifies how multisampled attachments are resolved.
 *
 * All values of this type follow the format `PAL_RESOLVE_MODE_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalResolveMode;

/**
 * @typedef PalRenderingFlags
 * @brief Rendering flags.
 *
 * Identifies the behavior of a rendering pass.
 *
 * All values of this type follow the format `PAL_RENDERING_FLAG_*` for API
 * consistency and ease of use.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef uint32_t PalRenderingFlags;

/**
 * @struct PalPipelineLayout
 * @brief Opaque handle to a pipeline layout.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalPipelineLayout PalPipelineLayout;

/**
 * @struct PalPipeline
 * @brief Opaque handle to a pipeline.
 *
 * This is the handle used for all pipeline types (Graphics, Compute, Ray tracing, ...).
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalPipeline PalPipeline;

/**
 * @brief Marks a shader index as unused.
 * @ingroup pal_graphics
 */
#define PAL_UNUSED_SHADER_INDEX UINT32_MAX

/**
 * @defgroup rt_shader_group_types Ray Tracing Shader Group Types
 * @ingroup pal_graphics
 * @{
 */
#define PAL_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL 0        /**< General group (raygen, miss or callable shader). */
#define PAL_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT 1 /**< Procedural hit group (with an intersection shader). */
#define PAL_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT 2  /**< Triangles hit group. */
#define PAL_RAY_TRACING_SHADER_GROUP_TYPE_COUNT 3          /**< Number of ray tracing shader group types. */
/** @} */

/**
 * @defgroup primitive_topologies Primitive Topologies
 * @ingroup pal_graphics
 * @{
 */
#define PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST 0  /**< Separate triangles. */
#define PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP 1 /**< Connected triangle strip. */
#define PAL_PRIMITIVE_TOPOLOGY_LINE_LIST 2      /**< Separate lines. */
#define PAL_PRIMITIVE_TOPOLOGY_LINE_STRIP 3     /**< Connected line strip. */
#define PAL_PRIMITIVE_TOPOLOGY_POINT_LIST 4     /**< Separate points. */
#define PAL_PRIMITIVE_TOPOLOGY_PATCH 5          /**< Patch list for tessellation. */
#define PAL_PRIMITIVE_TOPOLOGY_COUNT 6          /**< Number of primitive topologies. */
/** @} */

/**
 * @defgroup cull_modes Cull Modes
 * @ingroup pal_graphics
 * @{
 */
#define PAL_CULL_MODE_NONE 0  /**< No faces are culled. */
#define PAL_CULL_MODE_FRONT 1 /**< Front faces are culled. */
#define PAL_CULL_MODE_BACK 2  /**< Back faces are culled. */
#define PAL_CULL_MODE_COUNT 3 /**< Number of cull modes. */
/** @} */

/**
 * @defgroup front_faces Front Faces
 * @ingroup pal_graphics
 * @{
 */
#define PAL_FRONT_FACE_CLOCKWISE 0         /**< Clockwise triangles are front facing. */
#define PAL_FRONT_FACE_COUNTER_CLOCKWISE 1 /**< Counter-clockwise triangles are front facing. */
#define PAL_FRONT_FACE_COUNT 2             /**< Number of front faces. */
/** @} */

/**
 * @defgroup polygon_modes Polygon Modes
 * @ingroup pal_graphics
 * @{
 */
#define PAL_POLYGON_MODE_FILL 0  /**< Fill polygons. */
#define PAL_POLYGON_MODE_LINE 1  /**< Draw polygon edges as lines (wireframe). */
#define PAL_POLYGON_MODE_COUNT 2 /**< Number of polygon modes. */
/** @} */

/**
 * @defgroup stencil_face_flags Stencil Face Flags
 * @ingroup pal_graphics
 * @{
 */
#define PAL_STENCIL_FACE_FLAG_FRONT (1U << 0)                                                 /**< Front faces. */
#define PAL_STENCIL_FACE_FLAG_BACK (1U << 1)                                                  /**< Back faces. */
#define PAL_STENCIL_FACE_FLAG_BOTH (PAL_STENCIL_FACE_FLAG_FRONT | PAL_STENCIL_FACE_FLAG_BACK) /**< Both faces. */
/** @} */

/**
 * @defgroup stencil_ops Stencil Operations
 * @ingroup pal_graphics
 * @{
 */
#define PAL_STENCIL_OP_KEEP 0                /**< Keep the current value. */
#define PAL_STENCIL_OP_ZERO 1                /**< Set the value to `0`. */
#define PAL_STENCIL_OP_REPLACE 2             /**< Replace the value with the reference value. */
#define PAL_STENCIL_OP_INCREMENT_AND_CLAMP 3 /**< Increment the value and clamp it to the maximum. */
#define PAL_STENCIL_OP_DECREMENT_AND_CLAMP 4 /**< Decrement the value and clamp it to `0`. */
#define PAL_STENCIL_OP_INVERT 5              /**< Bitwise invert the value. */
#define PAL_STENCIL_OP_INCREMENT_AND_WRAP 6  /**< Increment the value and wrap to `0` on overflow. */
#define PAL_STENCIL_OP_DECREMENT_AND_WRAP 7  /**< Decrement the value and wrap to the maximum on underflow. */
#define PAL_STENCIL_OP_COUNT 8               /**< Number of stencil operations. */
/** @} */

/**
 * @defgroup blend_ops Blend Operations
 * @ingroup pal_graphics
 * @{
 */
#define PAL_BLEND_OP_ADD 0
#define PAL_BLEND_OP_SUBTRACT 1
#define PAL_BLEND_OP_REVERSE_SUBTRACT 2
#define PAL_BLEND_OP_MIN 3
#define PAL_BLEND_OP_MAX 4
#define PAL_BLEND_OP_COUNT 5 /**< Number of blend operations. */
/** @} */

/**
 * @defgroup blend_factors Blend Factors
 * @ingroup pal_graphics
 * @{
 */
#define PAL_BLEND_FACTOR_ZERO 0
#define PAL_BLEND_FACTOR_ONE 1
#define PAL_BLEND_FACTOR_SRC_COLOR 2
#define PAL_BLEND_FACTOR_ONE_MINUS_SRC_COLOR 3
#define PAL_BLEND_FACTOR_DST_COLOR 4
#define PAL_BLEND_FACTOR_ONE_MINUS_DST_COLOR 5
#define PAL_BLEND_FACTOR_SRC_ALPHA 6
#define PAL_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA 7
#define PAL_BLEND_FACTOR_DST_ALPHA 8
#define PAL_BLEND_FACTOR_ONE_MINUS_DST_ALPHA 9
#define PAL_BLEND_FACTOR_CONSTANT_COLOR 10
#define PAL_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR 11
#define PAL_BLEND_FACTOR_CONSTANT_ALPHA 12
#define PAL_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA 13
#define PAL_BLEND_FACTOR_COUNT 14 /**< Number of blend factors. */
/** @} */

/**
 * @defgroup color_masks Color Masks
 * @ingroup pal_graphics
 * @{
 */
#define PAL_COLOR_MASK_NONE 0          /**< No color mask. */
#define PAL_COLOR_MASK_RED (1U << 0)   /**< Red channel. */
#define PAL_COLOR_MASK_GREEN (1U << 1) /**< Green channel. */
#define PAL_COLOR_MASK_BLUE (1U << 2)  /**< Blue channel. */
#define PAL_COLOR_MASK_ALPHA (1U << 3) /**< Alpha channel. */
/** @} */

/**
 * @defgroup resolve_modes Resolve Modes
 * @ingroup pal_graphics
 * @{
 */
#define PAL_RESOLVE_MODE_NONE 0        /**< No resolve mode. */
#define PAL_RESOLVE_MODE_SAMPLE_ZERO 1 /**< Use sample zero. */
#define PAL_RESOLVE_MODE_AVERAGE 2     /**< Use the average of the samples. */
#define PAL_RESOLVE_MODE_MIN 3         /**< Use the minimum of the samples. */
#define PAL_RESOLVE_MODE_MAX 4         /**< Use the maximum of the samples. */
#define PAL_RESOLVE_MODE_COUNT 5       /**< Number of resolve modes. */
/** @} */

/**
 * @defgroup fsrs Fragment Shading Rates
 * @ingroup pal_graphics
 * @{
 */
#define PAL_FRAGMENT_SHADING_RATE_1X1 0
#define PAL_FRAGMENT_SHADING_RATE_1X2 1
#define PAL_FRAGMENT_SHADING_RATE_2X1 2
#define PAL_FRAGMENT_SHADING_RATE_2X2 3
#define PAL_FRAGMENT_SHADING_RATE_2X4 4
#define PAL_FRAGMENT_SHADING_RATE_4X2 5
#define PAL_FRAGMENT_SHADING_RATE_4X4 6
#define PAL_FRAGMENT_SHADING_RATE_COUNT 7 /**< Number of fragment shading rates. */
/** @} */

/**
 * @defgroup fsr_combiner_ops Fragment Shading Rate Combiner Operations
 * @ingroup pal_graphics
 * @{
 */
#define PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP 0    /**< Keep the first operand. */
#define PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE 1 /**< Use the second operand. */
#define PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MIN 2     /**< Use the minimum of the operands. */
#define PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MAX 3     /**< Use the maximum of the operands. */
#define PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MUL 4     /**< Use the product of the operands. */
#define PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_COUNT 5   /**< Number of fragment shading rate combiner operations. */
/** @} */

/**
 * @defgroup rendering_flags Rendering Flags
 * @ingroup pal_graphics
 * @{
 */
#define PAL_RENDERING_FLAG_NONE 0               /**< No rendering flags. */
#define PAL_RENDERING_FLAG_SUSPENDING (1U << 0) /**< The rendering pass is suspended at its end. */
#define PAL_RENDERING_FLAG_RESUMING (1U << 1)   /**< The rendering pass resumes a suspended pass. */
/** @} */

/**
 * @struct PalMultiViewCapabilities
 * @brief Adapter multi view capabilities.
 *
 * Filled in by @ref palQueryMultiViewCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalMultiViewCapabilities {
    uint32_t maxViewCount; /**< Maximum number views of an image. */
} PalMultiViewCapabilities;

/**
 * @struct PalMultiViewportCapabilities
 * @brief Adapter multi viewport capabilities.
 *
 * Filled in by @ref palQueryMultiViewportCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalMultiViewportCapabilities {
    uint32_t maxCount; /**< Maximum number of simultaneous viewports. */
} PalMultiViewportCapabilities;

/**
 * @struct PalRayTracingCapabilities
 * @brief Adapter ray tracing capabilities.
 *
 * Filled in by @ref palQueryRayTracingCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalRayTracingCapabilities {
    uint32_t maxRecursionDepth;      /**< Maximum ray recursion depth. */
    uint32_t maxHitAttributeSize;    /**< Maximum attributes size in bytes. */
    uint32_t maxInstanceCount;       /**< Maximum number of instances. */
    uint32_t maxPrimitiveCount;      /**< Maximum number of primitives. */
    uint32_t maxGeometryCount;       /**< Maximum number of geometries. */
    uint32_t maxPayloadSize;         /**< Maximum payload size in bytes. */
    uint32_t maxDispatchInvocations; /**< Maximum number of dispatch threads. */
} PalRayTracingCapabilities;

/**
 * @struct PalDepthStencilCapabilities
 * @brief Adapter depth stencil capabilities.
 *
 * Filled in by @ref palQueryDepthStencilCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalDepthStencilCapabilities {
    uint32_t supportedDepthResolveModes;    /**< Mask of supported depth resolve modes. */
    uint32_t supportedStencilResolveModes;  /**< Mask of supported stencil resolve modes. */
    PalBool supportsIndependentResolve;     /**< Whether independent resolve modes are supported. */
    PalBool supportsIndependentResolveNone; /**< Whether independent none resolve mode is supported. */
} PalDepthStencilCapabilities;

/**
 * @struct PalFragmentShadingRateCapabilities
 * @brief Adapter fragment shading rate capabilities.
 *
 * Filled in by @ref palQueryFragmentShadingRateCapabilities().
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalFragmentShadingRateCapabilities {
    uint32_t supportedShadingRates; /**< Mask of supported shading rates. */
    uint32_t supportedCombinerOps;  /**< Mask of supported combiner operations. */
    uint32_t minTexelWidth;         /**< Minimum texel width in pixels. */
    uint32_t minTexelHeight;        /**< Minimum texel height in pixels. */
    uint32_t maxTexelWidth;         /**< Maximum texel width in pixels. */
    uint32_t maxTexelHeight;        /**< Maximum texel height in pixels. */
} PalFragmentShadingRateCapabilities;

/**
 * @struct PalRenderingLayoutInfo
 * @brief Rendering layout information.
 *
 * This struct is used to reference an already existing @ref PalRenderingInfo.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalRenderingLayoutInfo {
    PalFormat* colorAttachmentsFormat;             /**< Color attachments formats. */
    uint32_t colorAttachmentCount;                 /**< Number of color attachment formats. */
    uint32_t viewCount;                            /**< Number of views. */
    PalSampleCount sampleCount;                    /**< Number of samples per pixel. */
    PalRenderingFlags flags;                       /**< Rendering flags. */
    PalFormat depthStencilAttachmentFormat;        /**< Depth/stencil attachment format. */
    PalFormat fragmentShadingRateAttachmentFormat; /**< Fragment shading rate attachment format. */
} PalRenderingLayoutInfo;

/**
 * @struct PalRasterizerState
 * @brief Rasterizer state.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalRasterizerState {
    PalBool enableDepthClamp;   /**< Whether to enable depth clamp. */
    PalBool enableDepthBias;    /**< Whether to enable depth bias. */
    float depthBiasConstant;    /**< Depth bias constant. */
    float depthBiasSlope;       /**< Depth bias slope. */
    float depthBiasClamp;       /**< Depth bias clamp. */
    PalPolygonMode polygonMode; /**< Polygon mode. */
    PalCullMode cullMode;       /**< Cull mode. */
    PalFrontFace frontFace;     /**< Front face. */
} PalRasterizerState;

/**
 * @struct PalMultisampleState
 * @brief Multisample state.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalMultisampleState {
    uint64_t sampleMask;           /**< Sample mask, or `0` for the default. */
    PalBool enableSampleShading;   /**< Whether to enable sample shading. */
    PalBool enableAlphaToCoverage; /**< Whether to enable alpha to coverage. */
    PalSampleCount sampleCount;    /**< Number of samples per pixel. */
    float minSampleShading;        /**< Minimum sample shading. */
} PalMultisampleState;

/**
 * @struct PalStencilOpState
 * @brief Stencil operation state.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalStencilOpState {
    PalStencilOp failOp;      /**< Stencil fail operation. */
    PalStencilOp passOp;      /**< Pass operation. */
    PalStencilOp depthFailOp; /**< Depth fail operation. */
    PalCompareOp compareOp;   /**< Compare operation. */
} PalStencilOpState;

/**
 * @struct PalDepthStencilState
 * @brief Depth stencil state.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalDepthStencilState {
    PalBool enableDepthTest;               /**< Whether to enable depth test. */
    PalBool enableDepthWrite;              /**< Whether to enable depth write. */
    PalBool enableStencilTest;             /**< Whether to enable stencil test. */
    PalCompareOp compareOp;                /**< Compare operation. */
    PalStencilOpState frontStencilOpState; /**< Front stencil operation state. */
    PalStencilOpState backStencilOpState;  /**< Back stencil operation state. */
} PalDepthStencilState;

/**
 * @struct PalColorBlendAttachment
 * @brief Color blend attachment.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalColorBlendAttachment {
    PalBool enableBlend;                /**< Whether to enable blending. */
    PalColorMask colorWriteMask;        /**< Color write mask. */
    PalBlendFactor dstColorBlendFactor; /**< Destination color blend factor. */
    PalBlendFactor srcColorBlendFactor; /**< Source color blend factor. */
    PalBlendOp colorBlendOp;            /**< Color blend operation. */
    PalBlendFactor dstAlphaBlendFactor; /**< Destination alpha blend factor. */
    PalBlendFactor srcAlphaBlendFactor; /**< Source alpha blend factor. */
    PalBlendOp alphaBlendOp;            /**< Alpha blend operation. */
} PalColorBlendAttachment;

/**
 * @struct PalFragmentShadingRateState
 * @brief Fragment shading rate state.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalFragmentShadingRateState {
    PalFragmentShadingRate rate;                     /**< Shading rate. */
    PalFragmentShadingRateCombinerOp combinerOps[2]; /**< Combiner operations. */
} PalFragmentShadingRateState;

/**
 * @struct PalPushConstantInfo
 * @brief Push constant information.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalPushConstantInfo {
    uint32_t offset; /**< Offset in bytes. */
    uint32_t size;   /**< Size in bytes. */
} PalPushConstantInfo;

/**
 * @struct PalPipelineLayoutCreateInfo
 * @brief Pipeline layout creation parameters.
 *
 * This struct is used only during @ref palCreatePipelineLayout() and may be
 * discarded after the function returns.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalPipelineLayoutCreateInfo {
    PalDescriptorSetLayout** descriptorSetLayouts; /**< Descriptor set layouts. */
    PalPushConstantInfo pushConstantInfo;          /**< Push constant information. */
    uint32_t descriptorSetLayoutCount;             /**< Number of descriptor set layouts. */
    PalBool usePushConstant;                       /**< Whether to use push constants. */
} PalPipelineLayoutCreateInfo;

/**
 * @struct PalGraphicsPipelineCreateInfo
 * @brief Graphics pipeline creation parameters.
 *
 * This struct is used only during @ref palCreateGraphicsPipeline() and may be
 * discarded after the function returns.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalGraphicsPipelineCreateInfo {
    PalPipelineLayout* pipelineLayout;                     /**< Pipeline layout. */
    PalShader** shaders;                                   /**< Shaders. */
    PalVertexLayout* vertexLayouts;                        /**< Vertex layouts. */
    PalColorBlendAttachment* colorBlendAttachments;        /**< Color blend attachments. */
    PalRasterizerState* rasterizerState;                   /**< Rasterizer state. */
    PalMultisampleState* multisampleState;                 /**< Multisample state. */
    PalDepthStencilState* depthStencilState;               /**< Depth stencil state. */
    PalFragmentShadingRateState* fragmentShadingRateState; /**< Fragment shading rate state. */
    PalRenderingLayoutInfo* renderingLayout;               /**< Rendering layout. */
    PalBool primitiveRestartEnable;                        /**< Whether to enable primitive restart for indexed draw. */
    uint32_t vertexLayoutCount;                            /**< Number of vertex layouts. */
    uint32_t colorBlendAttachmentCount;                    /**< Number of color blend attachments. */
    uint32_t shaderCount;                                  /**< Number of shaders. */
    PalIndexType indexType;                                /**< Primitive restart index type. */
    PalPrimitiveTopology topology;                         /**< Primitive topology. */
} PalGraphicsPipelineCreateInfo;

/**
 * @struct PalComputePipelineCreateInfo
 * @brief Compute pipeline creation parameters.
 *
 * This struct is used only during @ref palCreateComputePipeline() and may be
 * discarded after the function returns.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalComputePipelineCreateInfo {
    PalPipelineLayout* pipelineLayout; /**< Pipeline layout. */
    PalShader* computeShader;          /**< Compute shader. */
} PalComputePipelineCreateInfo;

/**
 * @struct PalRayTracingShaderGroupCreateInfo
 * @brief Ray tracing shader group creation parameters.
 *
 * This struct is used only during @ref palCreateRayTracingPipeline() and may be
 * discarded after the function returns.
 *
 * The shader group array must be in this order [raygen][miss][hitgroup][callable].
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalRayTracingShaderGroupCreateInfo {
    PalRayTracingShaderGroupType type;     /**< Shader group type. */
    uint32_t anyHitShaderIndex;            /**< Index of the anyhit shader. */
    uint32_t anyHitShaderEntryIndex;       /**< Index of the anyhit shader entry. */
    uint32_t closestHitShaderIndex;        /**< Index of the closest hit shader. */
    uint32_t closestHitShaderEntryIndex;   /**< Index of the closest hit shader entry. */
    uint32_t generalShaderIndex;           /**< Index of the general shader. */
    uint32_t generalShaderEntryIndex;      /**< Index of the general shader entry. */
    uint32_t intersectionShaderIndex;      /**< Index of the intersection shader. */
    uint32_t intersectionShaderEntryIndex; /**< Index of the intersection shader entry. */
    uint32_t maxDataSize;                  /**< Size in bytes of extra data associated with the shader group. */
} PalRayTracingShaderGroupCreateInfo;

/**
 * @struct PalRayTracingPipelineCreateInfo
 * @brief Ray tracing pipeline creation parameters.
 *
 * This struct is used only during @ref palCreateRayTracingPipeline() and may be
 * discarded after the function returns.
 *
 * Uninitialized fields may result in undefined behavior.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
typedef struct PalRayTracingPipelineCreateInfo {
    PalPipelineLayout* pipelineLayout;                /**< Pipeline layout. */
    PalRayTracingShaderGroupCreateInfo* shaderGroups; /**< Shader groups. */
    PalShader** shaders;                              /**< Shaders. */
    uint32_t shaderGroupCount;                        /**< Number of shader groups. */
    uint32_t shaderCount;                             /**< Number of shaders. */
    uint32_t maxRecursionDepth;                       /**< Maximum number of ray recursion. */
    uint32_t maxAttributeSize;                        /**< Maximum attributes size in bytes. */
    uint32_t maxPayloadSize;                          /**< Maximum payload size in bytes. */
    uint32_t reserved;                                /**< Must be set to `0`. */
} PalRayTracingPipelineCreateInfo;

/**
 * @brief Creates a pipeline layout. This defines the descriptor set interfaces and push
 * constant info.
 *
 * The created pipeline layout must be destroyed using @ref palDestroyPipelineLayout().
 *
 * Valid Usage:
 * - [DEVICE_CONCURRENT_ACCESS] `device` must not be accessed concurrently by multiple threads.
 *
 * @param[in] device Device that creates the pipeline layout.
 * @param[in] info Pointer to a PalPipelineLayoutCreateInfo struct that specifies parameters.
 * @param[out] layout Pointer to a PalPipelineLayout to receive the created pipeline layout.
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
 * @sa palDestroyPipelineLayout
 */
PAL_API PalResult PAL_CALL palCreatePipelineLayout(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** layout);

/**
 * @brief Destroys a pipeline layout.
 *
 * Valid Usage:
 * - [DEVICE_CONCURRENT_ACCESS] The device used to create `layout` must not be accessed concurrently by multiple
 *   threads.
 *
 * @param[in] layout Pipeline layout to destroy.
 *
 * @thread-safety The device used to create `layout` must be externally synchronized.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palCreatePipelineLayout
 */
PAL_API void PAL_CALL palDestroyPipelineLayout(PalPipelineLayout* layout);

/**
 * @brief Creates a graphics pipeline.
 *
 * The created pipeline must be destroyed using @ref palDestroyPipeline().
 *
 * Valid Usage:
 * - `info` must remain valid for the duration of this call.
 * - [POLYGON_MODE_LINE_NOT_ENABLED] If `info->rasterizerState->polygonMode` is @ref PAL_POLYGON_MODE_LINE, @ref
 *   PAL_ADAPTER_FEATURE_POLYGON_MODE_LINE must be supported and enabled by `device`.
 * - [SAMPLE_RATE_SHADING_NOT_ENABLED] If `info->multisampleState->enableSampleShading` is `PAL_TRUE`, @ref
 *   PAL_ADAPTER_FEATURE_SAMPLE_RATE_SHADING must be supported and enabled by `device`.
 * - [MULTI_VIEW_NOT_ENABLED] If `info->renderingLayout->viewCount > 1`, @ref PAL_ADAPTER_FEATURE_MULTI_VIEW must be
 *   supported and enabled by `device`.
 * - [FRAGMENT_SHADING_RATE_NOT_ENABLED] If `info->fragmentShadingRateState` is not `nullptr`, @ref
 *   PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE must be supported and enabled by `device`.
 * - [GRAPHICS_PIPELINE_DUPLICATE_SHADER_STAGE] Each shader in `info->shaders` must target a unique graphics pipeline
 *   stage.
 * - [DEVICE_CONCURRENT_ACCESS] `device` must not be accessed concurrently by multiple threads.
 * - [SHADER_DESCRIPTOR_SET_OUT_OF_RANGE] Every descriptor set index referenced by the pipeline's shaders must be less
 *   than `info->pipelineLayout`'s `descriptorSetLayoutCount`.
 * - [SHADER_DESCRIPTOR_BINDING_OUT_OF_RANGE] Every descriptor binding index referenced by the pipeline's shaders must
 *   be less than the corresponding descriptor set layout's `bindingCount`.
 * - [SHADER_DESCRIPTOR_TYPE_MISMATCH] Every descriptor binding type referenced by the pipeline's shaders must match
 *   the `descriptorType` declared in `info->pipelineLayout`.
 * - [SHADER_DESCRIPTOR_COUNT_MISMATCH] Every fixed-size descriptor array referenced by the pipeline's shaders must not
 *   exceed the `descriptorCount` declared in `info->pipelineLayout`.
 * - [SHADER_PUSH_CONSTANT_MISMATCH] If any shader in the pipeline uses push constants, `info->pipelineLayout` must
 *   enable `usePushConstant` and its `pushConstantInfo` range must contain the shader's push constant offset and size.
 * - [VERTEX_INPUT_MISSING] Every vertex shader input location must have a corresponding vertex attribute in
 *   `info->vertexLayouts`.
 * - [VERTEX_INPUT_TYPE_MISMATCH] Every vertex shader input type must be compatible with its corresponding vertex
 *   attribute type in `info->vertexLayouts`.
 * - [FRAGMENT_OUTPUT_MISMATCH] Every fragment shader output location must have a valid color attachment format in
 *   `info->renderingLayout`.
 *
 * @param[in] device Device that creates the graphics pipeline.
 * @param[in] info Pointer to a PalGraphicsPipelineCreateInfo struct that specifies parameters.
 * @param[out] pipeline Pointer to a PalPipeline to receive the created pipeline.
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
 * @sa palDestroyPipeline
 */
PAL_API PalResult PAL_CALL palCreateGraphicsPipeline(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** pipeline);

/**
 * @brief Creates a compute pipeline.
 *
 * The created pipeline must be destroyed using @ref palDestroyPipeline().
 *
 * Valid Usage:
 * - [DEVICE_CONCURRENT_ACCESS] `device` must not be accessed concurrently by multiple threads.
 * - [SHADER_DESCRIPTOR_SET_OUT_OF_RANGE] Every descriptor set index referenced by the pipeline's shaders must be less
 *   than `info->pipelineLayout`'s `descriptorSetLayoutCount`.
 * - [SHADER_DESCRIPTOR_BINDING_OUT_OF_RANGE] Every descriptor binding index referenced by the pipeline's shaders must
 *   be less than the corresponding descriptor set layout's `bindingCount`.
 * - [SHADER_DESCRIPTOR_TYPE_MISMATCH] Every descriptor binding type referenced by the pipeline's shaders must match
 *   the `descriptorType` declared in `info->pipelineLayout`.
 * - [SHADER_DESCRIPTOR_COUNT_MISMATCH] Every fixed-size descriptor array referenced by the pipeline's shaders must not
 *   exceed the `descriptorCount` declared in `info->pipelineLayout`.
 * - [SHADER_PUSH_CONSTANT_MISMATCH] If any shader in the pipeline uses push constants, `info->pipelineLayout` must
 *   enable `usePushConstant` and its `pushConstantInfo` range must contain the shader's push constant offset and size.
 *
 * @param[in] device Device that creates the compute pipeline.
 * @param[in] info Pointer to a PalComputePipelineCreateInfo struct that specifies parameters.
 * @param[out] pipeline Pointer to a PalPipeline to receive the created pipeline.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `device` must be externally synchronized.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_PLATFORM_FAILURE
 *
 * @note The first entry of the compute shader will be used.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palDestroyPipeline
 */
PAL_API PalResult PAL_CALL palCreateComputePipeline(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** pipeline);

/**
 * @brief Creates a ray tracing pipeline.
 *
 * The created pipeline must be destroyed using @ref palDestroyPipeline().
 *
 * Valid Usage:
 * - `info` must remain valid for the duration of this call.
 * - [RAY_TRACING_NOT_ENABLED] @ref PAL_ADAPTER_FEATURE_RAY_TRACING must be supported and enabled by `device`.
 * - [RAY_TRACING_SHADER_GROUP_ORDER] `info->shaderGroups` must be ordered as general (raygen, miss), hit groups, and
 *   callable groups.
 * - [DEVICE_CONCURRENT_ACCESS] `device` must not be accessed concurrently by multiple threads.
 * - [SHADER_DESCRIPTOR_SET_OUT_OF_RANGE] Every descriptor set index referenced by the pipeline's shaders must be less
 *   than `info->pipelineLayout`'s `descriptorSetLayoutCount`.
 * - [SHADER_DESCRIPTOR_BINDING_OUT_OF_RANGE] Every descriptor binding index referenced by the pipeline's shaders must
 *   be less than the corresponding descriptor set layout's `bindingCount`.
 * - [SHADER_DESCRIPTOR_TYPE_MISMATCH] Every descriptor binding type referenced by the pipeline's shaders must match
 *   the `descriptorType` declared in `info->pipelineLayout`.
 * - [SHADER_DESCRIPTOR_COUNT_MISMATCH] Every fixed-size descriptor array referenced by the pipeline's shaders must not
 *   exceed the `descriptorCount` declared in `info->pipelineLayout`.
 * - [SHADER_PUSH_CONSTANT_MISMATCH] If any shader in the pipeline uses push constants, `info->pipelineLayout` must
 *   enable `usePushConstant` and its `pushConstantInfo` range must contain the shader's push constant offset and size.
 *
 * @param[in] device Device that creates the ray tracing pipeline.
 * @param[in] info Pointer to a PalRayTracingPipelineCreateInfo struct that specifies parameters.
 * @param[out] pipeline Pointer to a PalPipeline to receive the created pipeline.
 * @return `PAL_RESULT_SUCCESS` on success or result value on failure.
 *         Call @ref palFormatResult() for more information.
 *
 * @thread-safety `device` must be externally synchronized.
 *
 * @result-code @ref PAL_RESULT_CODE_INVALID_ARGUMENT
 * @result-code @ref PAL_RESULT_CODE_OUT_OF_MEMORY
 * @result-code @ref PAL_RESULT_CODE_PLATFORM_FAILURE
 * @result-code @ref PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palDestroyPipeline
 */
PAL_API PalResult PAL_CALL palCreateRayTracingPipeline(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** pipeline);

/**
 * @brief Destroys a pipeline.
 *
 * Valid Usage:
 * - [DEVICE_CONCURRENT_ACCESS] The device used to create `pipeline` must not be accessed concurrently by multiple
 *   threads.
 *
 * @param[in] pipeline Pipeline to destroy.
 *
 * @thread-safety The device used to create `pipeline` must be externally synchronized.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 *
 * @sa palCreateGraphicsPipeline
 * @sa palCreateComputePipeline
 * @sa palCreateRayTracingPipeline
 */
PAL_API void PAL_CALL palDestroyPipeline(PalPipeline* pipeline);

/**
 * @brief Gets multi view feature capabilities of a device.
 *
 * Valid Usage:
 * - [INVALID_ARGUMENT] `device` and `caps` must not be `nullptr`.
 * - [MULTI_VIEW_NOT_ENABLED] @ref PAL_ADAPTER_FEATURE_MULTI_VIEW must be supported and enabled by `device`.
 *
 * @param[in] device Device to get its multi view capabilities.
 * @param[out] caps Output struct to receive the multi view capabilities.
 *
 * @thread-safety `caps` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API void PAL_CALL palQueryMultiViewCapabilities(
    PalDevice* device,
    PalMultiViewCapabilities* caps);

/**
 * @brief Gets multi viewport feature capabilities of a device.
 *
 * Valid Usage:
 * - [INVALID_ARGUMENT] `device` and `caps` must not be `nullptr`.
 * - [MULTI_VIEWPORT_NOT_ENABLED] @ref PAL_ADAPTER_FEATURE_MULTI_VIEWPORT must be supported and enabled by `device`.
 *
 * @param[in] device Device to get its multi viewport capabilities.
 * @param[out] caps Output struct to receive the multi viewport capabilities.
 *
 * @thread-safety `caps` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API void PAL_CALL palQueryMultiViewportCapabilities(
    PalDevice* device,
    PalMultiViewportCapabilities* caps);

/**
 * @brief Gets ray tracing feature capabilities of a device.
 *
 * Valid Usage:
 * - [INVALID_ARGUMENT] `device` and `caps` must not be `nullptr`.
 * - [RAY_TRACING_NOT_ENABLED] @ref PAL_ADAPTER_FEATURE_RAY_TRACING must be supported and enabled by `device`.
 *
 * @param[in] device Device to get its ray tracing capabilities.
 * @param[out] caps Output struct to receive the ray tracing capabilities.
 *
 * @thread-safety `caps` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API void PAL_CALL palQueryRayTracingCapabilities(
    PalDevice* device,
    PalRayTracingCapabilities* caps);

/**
 * @brief Gets depth stencil feature capabilities of a device.
 *
 * Valid Usage:
 * - [INVALID_ARGUMENT] `device` and `caps` must not be `nullptr`.
 * - [DEPTH_STENCIL_RESOLVE_NOT_ENABLED] @ref PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE must be supported and enabled by
 *   `device`.
 *
 * @param[in] device Device to get its depth stencil capabilities.
 * @param[out] caps Output struct to receive the depth stencil capabilities.
 *
 * @thread-safety `caps` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API void PAL_CALL palQueryDepthStencilCapabilities(
    PalDevice* device,
    PalDepthStencilCapabilities* caps);

/**
 * @brief Gets fragment (variable) shading rate feature capabilities of a device.
 *
 * Valid Usage:
 * - [INVALID_ARGUMENT] `device` and `caps` must not be `nullptr`.
 * - [FRAGMENT_SHADING_RATE_NOT_ENABLED] @ref PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE must be supported and enabled by
 *   `device`.
 *
 * @param[in] device Device to get its fragment shading rate capabilities.
 * @param[out] caps Output struct to receive the fragment shading rate capabilities.
 *
 * @thread-safety `caps` must be per thread.
 *
 * @since Added in version 2.0
 * @ingroup pal_graphics
 */
PAL_API void PAL_CALL palQueryFragmentShadingRateCapabilities(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps);

#endif // PAL_GRAPHICS_PIPELINE_H