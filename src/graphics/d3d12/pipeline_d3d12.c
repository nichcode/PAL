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

#include "d3d12_helper.h"
#include "pal2/graphics/pipeline.h"

#if PAL_HAS_D3D12_BACKEND

#if INTPTR_MAX == INT64_MAX
#define PTR_SIZE 8
#else
#define PTR_SIZE 4
#endif // INTPTR_MAX

#if defined(_MSC_VER)
#define ALIGN_STREAM __declspec(align(PTR_SIZE))
#elif defined(__GNUC__) || defined(__clang__)
#define ALIGN_STREAM __attribute__((aligned(PTR_SIZE)))
#else
#define ALIGN_STREAM
#endif // _MSC_VER

typedef ALIGN_STREAM struct RootSignatureStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    ID3D12RootSignature* root;
} RootSignatureStream;

typedef ALIGN_STREAM struct InputLayoutStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    D3D12_INPUT_LAYOUT_DESC desc;
} InputLayoutStream;

typedef ALIGN_STREAM struct TopologyStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    D3D12_PRIMITIVE_TOPOLOGY_TYPE topology;
} TopologyStream;

typedef ALIGN_STREAM struct IBStripCutStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    D3D12_INDEX_BUFFER_STRIP_CUT_VALUE value;
} IBStripCutStream;

typedef ALIGN_STREAM struct RasterizerStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    D3D12_RASTERIZER_DESC desc;
} RasterizerStream;

typedef ALIGN_STREAM struct SampleDescStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    DXGI_SAMPLE_DESC desc;
} SampleDescStream;

typedef ALIGN_STREAM struct SampleMaskStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    UINT mask;
} SampleMaskStream;

typedef ALIGN_STREAM struct DepthStencilStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    D3D12_DEPTH_STENCIL_DESC desc;
} DepthStencilStream;

typedef ALIGN_STREAM struct BlendStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    D3D12_BLEND_DESC desc;
} BlendStream;

typedef ALIGN_STREAM struct RTVStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    struct D3D12_RT_FORMAT_ARRAY data;
} RTVStream;

typedef ALIGN_STREAM struct DSVStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    DXGI_FORMAT format;
} DSVStream;

typedef ALIGN_STREAM struct ShaderStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    D3D12_SHADER_BYTECODE desc;
} ShaderStream;

typedef ALIGN_STREAM struct ViewInstancingStream {
    D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
    D3D12_VIEW_INSTANCING_DESC desc;
} ViewInstancingStream;

typedef struct GraphicsPipelineStreamDesc {
    RootSignatureStream layout;
    InputLayoutStream inputLayout;
    TopologyStream topology;
    IBStripCutStream ibStripCut;
    RasterizerStream rasterizer;
    SampleDescStream sampleDesc;
    SampleMaskStream sampleMask;
    DepthStencilStream depthStencil;
    BlendStream blend;
    RTVStream RTV;
    DSVStream DSV;
    ViewInstancingStream viewInstancing;
    ShaderStream shaders[7];
} GraphicsPipelineStreamDesc;

typedef struct RayTracingBuild {
    D3D12_EXPORT_DESC* exportDescs;
    D3D12_DXIL_LIBRARY_DESC* libraryDescs;
    RayHitGroup* hitGroups;
    D3D12_STATE_SUBOBJECT* subObjects;
    const wchar_t** localExports;
    ID3DBlob* blob;
} RayTracingBuild;

/* =========================================================================
 * Helper
 * ========================================================================= */

static D3D12_STENCIL_OP stencilOpToD3D12(PalStencilOp op)
{
    switch (op) {
    case PAL_STENCIL_OP_KEEP:
        return D3D12_STENCIL_OP_KEEP;

    case PAL_STENCIL_OP_ZERO:
        return D3D12_STENCIL_OP_ZERO;

    case PAL_STENCIL_OP_REPLACE:
        return D3D12_STENCIL_OP_REPLACE;

    case PAL_STENCIL_OP_INCREMENT_AND_CLAMP:
        return D3D12_STENCIL_OP_INCR_SAT;

    case PAL_STENCIL_OP_DECREMENT_AND_CLAMP:
        return D3D12_STENCIL_OP_DECR_SAT;

    case PAL_STENCIL_OP_INVERT:
        return D3D12_STENCIL_OP_INVERT;

    case PAL_STENCIL_OP_INCREMENT_AND_WRAP:
        return D3D12_STENCIL_OP_INCR;

    case PAL_STENCIL_OP_DECREMENT_AND_WRAP:
        return D3D12_STENCIL_OP_DECR;
    }

    return D3D12_STENCIL_OP_KEEP;
}

static D3D12_BLEND_OP blendOpToD3D12(PalBlendOp op)
{
    switch (op) {
    case PAL_BLEND_OP_ADD:
        return D3D12_BLEND_OP_ADD;

    case PAL_BLEND_OP_SUBTRACT:
        return D3D12_BLEND_OP_SUBTRACT;

    case PAL_BLEND_OP_REVERSE_SUBTRACT:
        return D3D12_BLEND_OP_REV_SUBTRACT;

    case PAL_BLEND_OP_MIN:
        return D3D12_BLEND_OP_MIN;

    case PAL_BLEND_OP_MAX:
        return D3D12_BLEND_OP_MAX;
    }

    return D3D12_BLEND_OP_ADD;
}

static D3D12_BLEND blendFactorToD3D12(PalBlendFactor op)
{
    switch (op) {
    case PAL_BLEND_FACTOR_ZERO:
        return D3D12_BLEND_ZERO;

    case PAL_BLEND_FACTOR_ONE:
        return D3D12_BLEND_ONE;

    case PAL_BLEND_FACTOR_SRC_COLOR:
        return D3D12_BLEND_SRC_COLOR;

    case PAL_BLEND_FACTOR_ONE_MINUS_SRC_COLOR:
        return D3D12_BLEND_INV_SRC_COLOR;

    case PAL_BLEND_FACTOR_DST_COLOR:
        return D3D12_BLEND_DEST_COLOR;

    case PAL_BLEND_FACTOR_ONE_MINUS_DST_COLOR:
        return D3D12_BLEND_INV_DEST_COLOR;

    case PAL_BLEND_FACTOR_SRC_ALPHA:
        return D3D12_BLEND_SRC_ALPHA;

    case PAL_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA:
        return D3D12_BLEND_INV_SRC_ALPHA;

    case PAL_BLEND_FACTOR_DST_ALPHA:
        return D3D12_BLEND_DEST_ALPHA;

    case PAL_BLEND_FACTOR_ONE_MINUS_DST_ALPHA:
        return D3D12_BLEND_INV_DEST_ALPHA;

    case PAL_BLEND_FACTOR_CONSTANT_COLOR:
    case PAL_BLEND_FACTOR_CONSTANT_ALPHA:
        return D3D12_BLEND_BLEND_FACTOR;

    case PAL_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR:
    case PAL_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA:
        return D3D12_BLEND_INV_BLEND_FACTOR;
    }

    return D3D12_BLEND_ZERO;
}

static D3D_PRIMITIVE_TOPOLOGY getPatchTopology(uint32_t patch)
{
    if (patch >= 1 && patch <= 32) {
        return (D3D_PRIMITIVE_TOPOLOGY)(D3D_PRIMITIVE_TOPOLOGY_1_CONTROL_POINT_PATCHLIST + (patch - 1));
    }

    return D3D_PRIMITIVE_TOPOLOGY_1_CONTROL_POINT_PATCHLIST;
}

static uint32_t getVertexTypeSizeD3D12(PalVertexType type)
{
    // count x sizeof type returned as size
    switch (type) {
    case PAL_VERTEX_TYPE_INT8_2:
    case PAL_VERTEX_TYPE_UINT8_2:
    case PAL_VERTEX_TYPE_INT8_2NORM:
    case PAL_VERTEX_TYPE_UINT8_2NORM: {
        return 2;
    }

    case PAL_VERTEX_TYPE_INT32:
    case PAL_VERTEX_TYPE_UINT32:
    case PAL_VERTEX_TYPE_INT8_4:
    case PAL_VERTEX_TYPE_INT8_4NORM:
    case PAL_VERTEX_TYPE_UINT8_4:
    case PAL_VERTEX_TYPE_UINT8_4NORM:
    case PAL_VERTEX_TYPE_INT16_2NORM:
    case PAL_VERTEX_TYPE_INT16_2:
    case PAL_VERTEX_TYPE_UINT16_2:
    case PAL_VERTEX_TYPE_UINT16_2NORM:
    case PAL_VERTEX_TYPE_FLOAT:
    case PAL_VERTEX_TYPE_HALF_FLOAT16_2: {
        return 4;
    }

    case PAL_VERTEX_TYPE_INT32_2:
    case PAL_VERTEX_TYPE_UINT32_2:
    case PAL_VERTEX_TYPE_INT16_4:
    case PAL_VERTEX_TYPE_UINT16_4:
    case PAL_VERTEX_TYPE_UINT16_4NORM:
    case PAL_VERTEX_TYPE_INT16_4NORM:
    case PAL_VERTEX_TYPE_FLOAT2:
    case PAL_VERTEX_TYPE_HALF_FLOAT16_4: {
        return 8;
    }

    case PAL_VERTEX_TYPE_INT32_3:
    case PAL_VERTEX_TYPE_UINT32_3:
    case PAL_VERTEX_TYPE_FLOAT3: {
        return 12;
    }

    case PAL_VERTEX_TYPE_INT32_4:
    case PAL_VERTEX_TYPE_UINT32_4:
    case PAL_VERTEX_TYPE_FLOAT4: {
        return 16;
    }
    }

    return 0;
}

static void getHitGroupName(
    uint32_t index,
    wchar_t dst[PAL_SHADER_ENTRY_NAME_SIZE])
{
    wcscpy(dst, L"HitGroup");
    _itow((int)index, dst + 8, 10);
}

static const char* semanticIdToString(PalVertexSemanticID id)
{
    switch (id) {
    case PAL_VERTEX_SEMANTIC_ID_POSITION:
        return "POSITION";

    case PAL_VERTEX_SEMANTIC_ID_COLOR:
        return "COLOR";

    case PAL_VERTEX_SEMANTIC_ID_TEXCOORD:
        return "TEXCOORD";

    case PAL_VERTEX_SEMANTIC_ID_NORMAL:
        return "NORMAL";

    case PAL_VERTEX_SEMANTIC_ID_TANGENT:
        return "TANGENT";
    }
    return nullptr;
}

static PalResult fillGraphicsInputLayoutD3D12(
    const PalGraphicsPipelineCreateInfo* info,
    uint32_t vertexCount,
    PipelineD3D12* pipelineDx,
    InputLayoutStream* inputLayoutStream,
    D3D12_INPUT_ELEMENT_DESC** outElementDescs)
{
    uint32_t vertexLayoutCount = info->vertexLayoutCount;
    pipelineDx->strides = palAllocate(g_D3D12.allocator, sizeof(uint32_t) * vertexLayoutCount, 0);
    if (!pipelineDx->strides) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(pipelineDx->strides, 0, sizeof(uint32_t) * vertexLayoutCount);

    D3D12_INPUT_ELEMENT_DESC* elementDescs = palAllocate(
        g_D3D12.allocator,
        sizeof(D3D12_INPUT_ELEMENT_DESC) * vertexCount,
        0);

    if (!elementDescs) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(elementDescs, 0, sizeof(D3D12_INPUT_ELEMENT_DESC) * vertexCount);

    uint32_t positionIndex = 0;
    uint32_t colorIndex = 0;

    uint32_t texCoordIndex = 0;
    uint32_t normalIndex = 0;
    uint32_t tangentIndex = 0;
    uint32_t elementIndex = 0;

    for (uint32_t i = 0; i < vertexLayoutCount; i++) {
        const PalVertexLayout* vertexLayout = &info->vertexLayouts[i];
        uint32_t stride = 0;
        uint32_t offset = 0;

        for (uint32_t j = 0; j < vertexLayout->attributeCount; j++) {
            const PalVertexAttribute* vertexAttrib = &vertexLayout->attributes[j];
            D3D12_INPUT_ELEMENT_DESC* elementDesc = &elementDescs[elementIndex++];
            elementDesc->Format = vertexTypeToD3D12(vertexAttrib->type);
            elementDesc->InputSlot = vertexLayout->binding;
            elementDesc->SemanticName = semanticIdToString(vertexAttrib->semanticID);

            if (vertexAttrib->semanticID == PAL_VERTEX_SEMANTIC_ID_POSITION) {
                elementDesc->SemanticIndex = positionIndex++;

            } else if (vertexAttrib->semanticID == PAL_VERTEX_SEMANTIC_ID_COLOR) {
                elementDesc->SemanticIndex = colorIndex++;

            } else if (vertexAttrib->semanticID == PAL_VERTEX_SEMANTIC_ID_TEXCOORD) {
                elementDesc->SemanticIndex = texCoordIndex++;

            } else if (vertexAttrib->semanticID == PAL_VERTEX_SEMANTIC_ID_NORMAL) {
                elementDesc->SemanticIndex = normalIndex++;

            } else {
                elementDesc->SemanticIndex = tangentIndex++;
            }

            if (vertexLayout->type == PAL_VERTEX_LAYOUT_TYPE_PER_INSTANCE) {
                elementDesc->InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA;
                elementDesc->InstanceDataStepRate = 1;
            } else {
                elementDesc->InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
                elementDesc->InstanceDataStepRate = 0;
            }

            uint32_t size = getVertexTypeSizeD3D12(vertexAttrib->type);
            elementDesc->AlignedByteOffset = offset;
            offset += size;
            stride += size;
        }
        pipelineDx->strides[i] = stride;
    }

    inputLayoutStream->desc.NumElements = vertexCount;
    inputLayoutStream->desc.pInputElementDescs = elementDescs;
    *outElementDescs = elementDescs;

    return PAL_RESULT_SUCCESS;
}

static void fillGraphicsPipelineStatesD3D12(
    const PalGraphicsPipelineCreateInfo* info,
    uint32_t patchControlPoints,
    D3D12_VIEW_INSTANCE_LOCATION* viewLocations,
    GraphicsPipelineStreamDesc* graphicsStreamDesc,
    PipelineD3D12* pipelineDx,
    uint32_t* totalSize,
    D3D_PRIMITIVE_TOPOLOGY* outTopology)
{
    PalBool alphaToCoverageEnable = PAL_FALSE;
    D3D12_PRIMITIVE_TOPOLOGY_TYPE topologyType = 0;
    D3D_PRIMITIVE_TOPOLOGY topology = 0;

    switch (info->topology) {
    case PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST: {
        topologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP: {
        topologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_LINE_LIST: {
        topologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
        topology = D3D_PRIMITIVE_TOPOLOGY_LINELIST;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_LINE_STRIP: {
        topologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
        topology = D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_POINT_LIST: {
        topologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
        topology = D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
        break;
    }

    case PAL_PRIMITIVE_TOPOLOGY_PATCH: {
        topologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH;
        topology = getPatchTopology(patchControlPoints);
        break;
    }
    }

    TopologyStream* topologyStream = &graphicsStreamDesc->topology;
    *totalSize += sizeof(TopologyStream);
    topologyStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY;
    topologyStream->topology = topologyType;

    IBStripCutStream* ibStripCutStream = &graphicsStreamDesc->ibStripCut;
    *totalSize += sizeof(IBStripCutStream);
    ibStripCutStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_IB_STRIP_CUT_VALUE;

    if (info->primitiveRestartEnable == PAL_FALSE) {
        ibStripCutStream->value = D3D12_INDEX_BUFFER_STRIP_CUT_VALUE_DISABLED;
    } else if (info->indexType == PAL_INDEX_TYPE_UINT16) {
        ibStripCutStream->value = D3D12_INDEX_BUFFER_STRIP_CUT_VALUE_0xFFFF;
    } else {
        ibStripCutStream->value = D3D12_INDEX_BUFFER_STRIP_CUT_VALUE_0xFFFFFFFF;
    }

    RasterizerStream* rasterizerStream = &graphicsStreamDesc->rasterizer;
    *totalSize += sizeof(RasterizerStream);
    rasterizerStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER;
    rasterizerStream->desc.CullMode = D3D12_CULL_MODE_NONE;
    rasterizerStream->desc.FillMode = D3D12_FILL_MODE_SOLID;
    rasterizerStream->desc.FrontCounterClockwise = FALSE;
    rasterizerStream->desc.DepthClipEnable = TRUE;

    if (info->rasterizerState) {
        PalRasterizerState* state = info->rasterizerState;
        if (state->cullMode == PAL_CULL_MODE_NONE) {
            rasterizerStream->desc.CullMode = D3D12_CULL_MODE_NONE;
        } else if (state->cullMode == PAL_CULL_MODE_BACK) {
            rasterizerStream->desc.CullMode = D3D12_CULL_MODE_BACK;
        } else if (state->cullMode == PAL_CULL_MODE_FRONT) {
            rasterizerStream->desc.CullMode = D3D12_CULL_MODE_FRONT;
        }

        if (state->polygonMode == PAL_POLYGON_MODE_FILL) {
            rasterizerStream->desc.FillMode = D3D12_FILL_MODE_SOLID;
        } else {
            rasterizerStream->desc.FillMode = D3D12_FILL_MODE_WIREFRAME;
        }

        rasterizerStream->desc.FrontCounterClockwise = (state->frontFace != PAL_FRONT_FACE_CLOCKWISE) ? TRUE : FALSE;
        rasterizerStream->desc.DepthClipEnable = !state->enableDepthClamp;
        rasterizerStream->desc.DepthBias = (INT)state->depthBiasConstant;
        rasterizerStream->desc.SlopeScaledDepthBias = state->depthBiasSlope;
        rasterizerStream->desc.DepthBiasClamp = state->depthBiasClamp;
    }

    SampleDescStream* sampleDescStream = &graphicsStreamDesc->sampleDesc;
    *totalSize += sizeof(SampleDescStream);
    sampleDescStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_DESC;
    sampleDescStream->desc.Quality = 0;
    sampleDescStream->desc.Count = 1;

    SampleMaskStream* sampleMaskStream = &graphicsStreamDesc->sampleMask;
    *totalSize += sizeof(SampleMaskStream);
    sampleMaskStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_MASK;
    sampleMaskStream->mask = UINT_MAX;

    if (info->multisampleState) {
        PalMultisampleState* state = info->multisampleState;
        if (state->sampleMask) {
            sampleMaskStream->mask = (UINT)state->sampleMask;
        }
        sampleDescStream->desc.Count = samplesToD3D12(state->sampleCount);
        alphaToCoverageEnable = state->enableAlphaToCoverage;
    }

    DepthStencilStream* depthStencilStream = &graphicsStreamDesc->depthStencil;
    *totalSize += sizeof(DepthStencilStream);
    depthStencilStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL;
    depthStencilStream->desc.DepthEnable = FALSE;
    depthStencilStream->desc.StencilEnable = FALSE;

    if (info->depthStencilState) {
        PalDepthStencilState* state = info->depthStencilState;
        PalStencilOpState* back = &state->backStencilOpState;
        PalStencilOpState* front = &state->frontStencilOpState;
        D3D12_DEPTH_STENCILOP_DESC* backDesc = &depthStencilStream->desc.BackFace;
        D3D12_DEPTH_STENCILOP_DESC* frontDesc = &depthStencilStream->desc.FrontFace;

        backDesc->StencilFunc = compareOpToD3D12(back->compareOp);
        backDesc->StencilDepthFailOp = stencilOpToD3D12(back->depthFailOp);
        backDesc->StencilFailOp = stencilOpToD3D12(back->failOp);
        backDesc->StencilPassOp = stencilOpToD3D12(back->passOp);
        frontDesc->StencilFunc = compareOpToD3D12(front->compareOp);

        frontDesc->StencilDepthFailOp = stencilOpToD3D12(front->depthFailOp);
        frontDesc->StencilFailOp = stencilOpToD3D12(front->failOp);
        frontDesc->StencilPassOp = stencilOpToD3D12(front->passOp);
        depthStencilStream->desc.DepthFunc = compareOpToD3D12(state->compareOp);
        depthStencilStream->desc.DepthEnable = (WINBOOL)state->enableDepthTest;

        depthStencilStream->desc.StencilEnable = (WINBOOL)state->enableStencilTest;
        depthStencilStream->desc.DepthWriteMask = state->enableDepthWrite ? D3D12_DEPTH_WRITE_MASK_ALL
                                                                          : D3D12_DEPTH_WRITE_MASK_ZERO;
    }

    BlendStream* blendStream = &graphicsStreamDesc->blend;
    *totalSize += sizeof(BlendStream);
    blendStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND;
    blendStream->desc.IndependentBlendEnable = TRUE;
    blendStream->desc.AlphaToCoverageEnable = (WINBOOL)alphaToCoverageEnable;

    for (uint32_t i = 0; i < info->colorBlendAttachmentCount; i++) {
        D3D12_RENDER_TARGET_BLEND_DESC* tmp = &blendStream->desc.RenderTarget[i];
        PalColorBlendAttachment* desc = &info->colorBlendAttachments[i];
        tmp->BlendEnable = (WINBOOL)desc->enableBlend;
        tmp->BlendOpAlpha = blendOpToD3D12(desc->alphaBlendOp);
        tmp->BlendOp = blendOpToD3D12(desc->colorBlendOp);

        tmp->SrcBlendAlpha = blendFactorToD3D12(desc->srcAlphaBlendFactor);
        tmp->SrcBlend = blendFactorToD3D12(desc->srcColorBlendFactor);
        tmp->DestBlendAlpha = blendFactorToD3D12(desc->dstAlphaBlendFactor);
        tmp->DestBlend = blendFactorToD3D12(desc->dstColorBlendFactor);

        tmp->RenderTargetWriteMask = 0;
        if (desc->colorWriteMask & PAL_COLOR_MASK_RED) {
            tmp->RenderTargetWriteMask |= D3D12_COLOR_WRITE_ENABLE_RED;
        }

        if (desc->colorWriteMask & PAL_COLOR_MASK_GREEN) {
            tmp->RenderTargetWriteMask |= D3D12_COLOR_WRITE_ENABLE_GREEN;
        }

        if (desc->colorWriteMask & PAL_COLOR_MASK_BLUE) {
            tmp->RenderTargetWriteMask |= D3D12_COLOR_WRITE_ENABLE_BLUE;
        }

        if (desc->colorWriteMask & PAL_COLOR_MASK_ALPHA) {
            tmp->RenderTargetWriteMask |= D3D12_COLOR_WRITE_ENABLE_ALPHA;
        }
    }

    pipelineDx->hasFsr = PAL_FALSE;
    if (info->fragmentShadingRateState) {
        PalFragmentShadingRateState* state = info->fragmentShadingRateState;
        pipelineDx->hasFsr = PAL_TRUE;
        pipelineDx->shadingRate = shadingRateToD3D12(state->rate);
        for (int i = 0; i < 2; i++) {
            pipelineDx->combinerOps[i] = combinerOpsToD3D12(state->combinerOps[i]);
        }
    }

    RTVStream* rtvStream = &graphicsStreamDesc->RTV;
    *totalSize += sizeof(RTVStream);
    rtvStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS;
    rtvStream->data.NumRenderTargets = info->renderingLayout->colorAttachmentCount;
    for (uint32_t i = 0; i < info->renderingLayout->colorAttachmentCount; i++) {
        rtvStream->data.RTFormats[i] = formatToD3D12(info->renderingLayout->colorAttachmentsFormat[i]);
    }

    DSVStream* dsvStream = &graphicsStreamDesc->DSV;
    *totalSize += sizeof(DSVStream);
    dsvStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL_FORMAT;
    dsvStream->format = formatToD3D12(info->renderingLayout->depthStencilAttachmentFormat);

    ViewInstancingStream* viewInstacingStream = &graphicsStreamDesc->viewInstancing;
    *totalSize += sizeof(ViewInstancingStream);
    viewInstacingStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VIEW_INSTANCING;
    viewInstacingStream->desc.ViewInstanceCount = 0;
    viewInstacingStream->desc.pViewInstanceLocations = nullptr;

    if (info->renderingLayout->viewCount > 1) {
        for (uint32_t i = 0; i < info->renderingLayout->viewCount; i++) {
            viewLocations[i].RenderTargetArrayIndex = i;
            viewLocations[i].ViewportArrayIndex = i;
        }

        viewInstacingStream->desc.ViewInstanceCount = info->renderingLayout->viewCount;
        viewInstacingStream->desc.pViewInstanceLocations = viewLocations;
    }
    *outTopology = topology;
}

static void freeRayTracingBuildBuffersD3D12(RayTracingBuild* tmp)
{
    if (tmp->blob) {
        tmp->blob->lpVtbl->Release(tmp->blob);
    }

    if (tmp->hitGroups) {
        palFree(g_D3D12.allocator, tmp->hitGroups);
    }

    if (tmp->subObjects) {
        palFree(g_D3D12.allocator, tmp->subObjects);
    }

    if (tmp->libraryDescs) {
        palFree(g_D3D12.allocator, tmp->libraryDescs);
    }

    if (tmp->exportDescs) {
        palFree(g_D3D12.allocator, tmp->exportDescs);
    }

    if (tmp->localExports) {
        palFree(g_D3D12.allocator, (void*)tmp->localExports);
    }
}

/* =========================================================================
 * API
 * ========================================================================= */

PalResult PAL_CALL createPipelineLayoutD3D12(
    PalDevice* device,
    const PalPipelineLayoutCreateInfo* info,
    PalPipelineLayout** layout)
{
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    PipelineLayoutD3D12* layoutDx = nullptr;
    uint32_t resourceCount = 0;
    uint32_t samplerCount = 0;

    uint64_t pushConstantSize = 0;
    uint32_t sizeInBytes = sizeof(D3D12_DESCRIPTOR_RANGE1);
    uint32_t rangesOffset = 0;
    uint32_t samplerRangesOffset = 0;
    D3D12_DESCRIPTOR_RANGE1* ranges = nullptr;
    D3D12_DESCRIPTOR_RANGE1* samplerRanges = nullptr;

    uint32_t parameterCount = 0;
    D3D12_ROOT_PARAMETER1* parameters = nullptr;
    ID3DBlob* blob = nullptr;
    ID3DBlob* errorBlob = nullptr;
    D3D12_ROOT_SIGNATURE_FLAGS rootFlags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    if (info->descriptorSetLayoutCount > deviceDx->limits.maxBoundDescriptorSets) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (deviceDx->shaderModel >= PAL_MAKE_SHADER_TARGET(6, 6)) {
        rootFlags |= D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED;
        rootFlags |= D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED;
    }

    for (uint32_t i = 0; i < info->descriptorSetLayoutCount; i++) {
        DescriptorSetLayoutD3D12* tmp = (DescriptorSetLayoutD3D12*)info->descriptorSetLayouts[i];
        resourceCount += tmp->bindingCount - tmp->samplerCount;
        samplerCount += tmp->samplerCount;
        if (tmp->bindingCount - tmp->samplerCount >= 1) {
            parameterCount++;
        }

        if (tmp->samplerCount >= 1) {
            parameterCount++;
        }
    }

    if (info->usePushConstant) {
        pushConstantSize = (uint64_t)info->pushConstantInfo.offset + info->pushConstantInfo.size;
        if (pushConstantSize > deviceDx->limits.maxPushConstantSize) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
        }

        if (pushConstantSize) {
            parameterCount++;
        }
    }

    layoutDx = palAllocate(g_D3D12.allocator, sizeof(PipelineLayoutD3D12), 0);
    if (!layoutDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(layoutDx, 0, sizeof(PipelineLayoutD3D12));

    if (parameterCount) {
        uint32_t parametersSize = sizeof(D3D12_ROOT_PARAMETER1) * parameterCount;
        parameters = palAllocate(g_D3D12.allocator, parametersSize, 0);
        if (!parameters) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
        memset(parameters, 0, parametersSize);
    }

    if (resourceCount) {
        ranges = palAllocate(g_D3D12.allocator, sizeInBytes * resourceCount, 0);
        if (!ranges) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
    }

    if (samplerCount) {
        samplerRanges = palAllocate(g_D3D12.allocator, sizeInBytes * samplerCount, 0);
        if (!samplerRanges) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
    }

    parameterCount = 0;
    layoutDx->constantIndex = UINT32_MAX;
    if (pushConstantSize && info->usePushConstant) {
        D3D12_ROOT_PARAMETER1* parameter = &parameters[parameterCount];
        parameter->ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        parameter->Constants.ShaderRegister = 0;
        parameter->Constants.RegisterSpace = 0;
        parameter->Constants.Num32BitValues = (UINT)(pushConstantSize / 4);
        parameter->ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        layoutDx->constantIndex = parameterCount;
        parameterCount++;
    }

    uint32_t registerSpace = 1;
    for (uint32_t i = 0; i < info->descriptorSetLayoutCount; i++) {
        DescriptorSetLayoutD3D12* tmp = (DescriptorSetLayoutD3D12*)info->descriptorSetLayouts[i];
        D3D12_ROOT_PARAMETER1* parameter = nullptr;
        uint32_t setResourceCount = tmp->bindingCount - tmp->samplerCount;
        uint32_t setSamplerCount = tmp->samplerCount;
        
        uint32_t samplerIndex = samplerRangesOffset;
        uint32_t rangeIndex = rangesOffset;
        layoutDx->setRootIndices[i] = (uint8_t)parameterCount;

        for (uint32_t j = 0; j < tmp->bindingCount; j++) {
            DescriptorSetBinding* binding = &tmp->bindings[j];
            D3D12_DESCRIPTOR_RANGE1* tmpRange = nullptr;
            if (binding->type == PAL_DESCRIPTOR_TYPE_SAMPLER) {
                if (samplerRanges) {
                    tmpRange = &samplerRanges[samplerIndex++];
                }

            } else {
                if (ranges) {
                    tmpRange = &ranges[rangeIndex++];
                }
            }

            if (tmpRange) {
                *tmpRange = binding->range;
                tmpRange->RegisterSpace = registerSpace;
            }
        }

        if (setResourceCount) {
            parameter = &parameters[parameterCount];
            parameter->ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
            parameter->DescriptorTable.NumDescriptorRanges = setResourceCount;
            parameter->DescriptorTable.pDescriptorRanges = &ranges[rangesOffset];
            parameter->ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
            rangesOffset += setResourceCount;
            parameterCount++;
        }

        if (setSamplerCount) {
            parameter = &parameters[parameterCount];
            parameter->ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
            parameter->DescriptorTable.NumDescriptorRanges = setSamplerCount;
            parameter->DescriptorTable.pDescriptorRanges = &samplerRanges[samplerRangesOffset];
            parameter->ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
            samplerRangesOffset += setSamplerCount;
            parameterCount++;
        }
        registerSpace++;
    }

    D3D12_VERSIONED_ROOT_SIGNATURE_DESC rootDesc = {0};
    rootDesc.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
    rootDesc.Desc_1_1.NumParameters = parameterCount;
    rootDesc.Desc_1_1.pParameters = parameters;
    rootDesc.Desc_1_1.Flags = rootFlags;

    HRESULT result = g_D3D12.serializeVersionedRootSignature(&rootDesc, &blob, &errorBlob);
    if (FAILED(result)) {
        if (errorBlob) {
            if (g_D3D12.debugLayer && g_D3D12.debugCallback) {
                char buffer[512] = {0};
                formatMsg(buffer, sizeof(buffer), (const char*)errorBlob->lpVtbl->GetBufferPointer(errorBlob));

                g_D3D12.debugCallback(
                    g_D3D12.debugUserData,
                    PAL_DEBUG_MESSAGE_SEVERITY_ERROR,
                    PAL_DEBUG_MESSAGE_TYPE_GENERAL,
                    buffer);
            }
            errorBlob->lpVtbl->Release(errorBlob);
            errorBlob = nullptr;
        }

        palResult = makeResultD3D12(result);
        goto cleanup;
    }

    if (errorBlob) {
        errorBlob->lpVtbl->Release(errorBlob);
        errorBlob = nullptr;
    }

    pollMessagesD3D12(deviceDx);

    result = deviceDx->handle->lpVtbl->CreateRootSignature(
        deviceDx->handle,
        0,
        blob->lpVtbl->GetBufferPointer(blob),
        blob->lpVtbl->GetBufferSize(blob),
        &g_IID_RootSignature,
        (void**)&layoutDx->handle);

    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }

    pollMessagesD3D12(deviceDx);

    if (ranges) {
        palFree(g_D3D12.allocator, ranges);
    }

    if (samplerRanges) {
        palFree(g_D3D12.allocator, samplerRanges);
    }

    if (parameters) {
        palFree(g_D3D12.allocator, parameters);
    }

    blob->lpVtbl->Release(blob);
    *layout = (PalPipelineLayout*)layoutDx;
    return PAL_RESULT_SUCCESS;

cleanup:
    pollMessagesD3D12(deviceDx);

    if (errorBlob) {
        errorBlob->lpVtbl->Release(errorBlob);
    }

    if (blob) {
        blob->lpVtbl->Release(blob);
    }

    if (ranges) {
        palFree(g_D3D12.allocator, ranges);
    }

    if (samplerRanges) {
        palFree(g_D3D12.allocator, samplerRanges);
    }

    if (parameters) {
        palFree(g_D3D12.allocator, parameters);
    }

    palFree(g_D3D12.allocator, layoutDx);
    return palResult;
}

void PAL_CALL destroyPipelineLayoutD3D12(PalPipelineLayout* layout)
{
    PipelineLayoutD3D12* layoutDx = (PipelineLayoutD3D12*)layout;
    layoutDx->handle->lpVtbl->Release(layoutDx->handle);
    palFree(g_D3D12.allocator, layoutDx);
}

PalResult PAL_CALL createGraphicsPipelineD3D12(
    PalDevice* device,
    const PalGraphicsPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    HRESULT result = S_OK;
    PalResult palResult = PAL_RESULT_SUCCESS;
    uint32_t patchControlPoints = 0;
    uint32_t totalSize = 0;
    PipelineD3D12* pipelineDx = nullptr;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;

    PipelineLayoutD3D12* layout = (PipelineLayoutD3D12*)info->pipelineLayout;
    D3D12_INPUT_ELEMENT_DESC* elementDescs = nullptr;
    D3D12_VIEW_INSTANCE_LOCATION* viewLocations = nullptr;
    GraphicsPipelineStreamDesc graphicsStreamDesc = {0};
    uint32_t vertexCount = 0;

    for (uint32_t i = 0; i < info->vertexLayoutCount; i++) {
        vertexCount += info->vertexLayouts[i].attributeCount;
    }

    if (info->vertexLayoutCount > deviceDx->limits.maxVertexLayouts) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (info->shaderCount > 7) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (vertexCount > deviceDx->limits.maxVertexAttributes) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    pipelineDx = palAllocate(g_D3D12.allocator, sizeof(PipelineD3D12), 0);
    if (!pipelineDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(pipelineDx, 0, sizeof(PipelineD3D12));

    if (info->renderingLayout->viewCount > 1) {
        viewLocations = palAllocate(
            g_D3D12.allocator,
            sizeof(D3D12_VIEW_INSTANCE_LOCATION) * info->renderingLayout->viewCount,
            0);

        if (!viewLocations) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
    }

    RootSignatureStream* rootSignatureStream = &graphicsStreamDesc.layout;
    totalSize += sizeof(RootSignatureStream);
    rootSignatureStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE;
    rootSignatureStream->root = layout->handle;

    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderD3D12* tmp = (ShaderD3D12*)info->shaders[i];
        ShaderStream* shaderStream = &graphicsStreamDesc.shaders[i];
        totalSize += sizeof(ShaderStream);
        D3D12_PIPELINE_STATE_SUBOBJECT_TYPE type;
        ShaderEntry* entry = tmp->entries;

        if (entry->patchControlPoints) {
            patchControlPoints = entry->patchControlPoints;
            if (info->topology != PAL_PRIMITIVE_TOPOLOGY_PATCH) {
                palResult = palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_D3D12, 0);
                goto cleanup;
            }
        }

        if (entry->stage == PAL_SHADER_STAGE_VERTEX) {
            type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS;

        } else if (entry->stage == PAL_SHADER_STAGE_FRAGMENT) {
            type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS;

        } else if (entry->stage == PAL_SHADER_STAGE_GEOMETRY) {
            type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_GS;

        } else if (entry->stage == PAL_SHADER_STAGE_TESSELLATION_CONTROL) {
            type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_HS;

        } else if (entry->stage == PAL_SHADER_STAGE_TESSELLATION_EVALUATION) {
            type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DS;

        } else if (entry->stage == PAL_SHADER_STAGE_TASK) {
            type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_AS;

        } else {
            type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_MS;
        }

        shaderStream->type = type;
        shaderStream->desc = tmp->byteCode;
    }

    if (info->topology == PAL_PRIMITIVE_TOPOLOGY_PATCH && patchControlPoints == 0) {
        palResult = palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_D3D12, 0);
        goto cleanup;
    }

    InputLayoutStream* inputLayoutStream = &graphicsStreamDesc.inputLayout;
    totalSize += sizeof(InputLayoutStream);
    inputLayoutStream->type = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_INPUT_LAYOUT;
    if (vertexCount) {
        palResult = fillGraphicsInputLayoutD3D12(info, vertexCount, pipelineDx, inputLayoutStream, &elementDescs);
        if (palResult != PAL_RESULT_SUCCESS) {
            goto cleanup;
        }
    }

    D3D_PRIMITIVE_TOPOLOGY topology = 0;
    fillGraphicsPipelineStatesD3D12(
        info,
        patchControlPoints,
        viewLocations,
        &graphicsStreamDesc,
        pipelineDx,
        &totalSize,
        &topology);

    D3D12_PIPELINE_STATE_STREAM_DESC streamDesc = {0};
    streamDesc.pPipelineStateSubobjectStream = &graphicsStreamDesc;
    streamDesc.SizeInBytes = totalSize;
    result = deviceDx->handle->lpVtbl->CreatePipelineState(
        deviceDx->handle,
        &streamDesc,
        &g_IID_PipelineState,
        &pipelineDx->handle);

    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }

    pollMessagesD3D12(deviceDx);

    if (elementDescs) {
        palFree(g_D3D12.allocator, elementDescs);
    }

    if (viewLocations) {
        palFree(g_D3D12.allocator, viewLocations);
    }

    pipelineDx->topology = topology;
    pipelineDx->type = GRAPHICS_PIPELINE;
    pipelineDx->layout = layout;
    pipelineDx->shaderExports = nullptr;
    pipelineDx->localRootSignature = nullptr;

    *pipeline = (PalPipeline*)pipelineDx;
    return PAL_RESULT_SUCCESS;

cleanup:
    pollMessagesD3D12(deviceDx);

    if (elementDescs) {
        palFree(g_D3D12.allocator, elementDescs);
    }

    if (viewLocations) {
        palFree(g_D3D12.allocator, viewLocations);
    }

    if (pipelineDx->strides) {
        palFree(g_D3D12.allocator, pipelineDx->strides);
    }

    palFree(g_D3D12.allocator, pipelineDx);
    return palResult;
}

PalResult PAL_CALL createComputePipelineD3D12(
    PalDevice* device,
    const PalComputePipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    PipelineLayoutD3D12* layout = (PipelineLayoutD3D12*)info->pipelineLayout;
    ShaderD3D12* shader = (ShaderD3D12*)info->computeShader;
    PipelineD3D12* pipelineDx = nullptr;

    pipelineDx = palAllocate(g_D3D12.allocator, sizeof(PipelineD3D12), 0);
    if (!pipelineDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(pipelineDx, 0, sizeof(PipelineD3D12));

    D3D12_COMPUTE_PIPELINE_STATE_DESC desc = {0};
    desc.CS = shader->byteCode;
    desc.pRootSignature = layout->handle;

    HRESULT result = deviceDx->handle->lpVtbl->CreateComputePipelineState(
        deviceDx->handle,
        &desc,
        &g_IID_PipelineState,
        &pipelineDx->handle);

    if (FAILED(result)) {
        palFree(g_D3D12.allocator, pipelineDx);
        return makeResultD3D12(result);
    }

    pollMessagesD3D12(deviceDx);

    pipelineDx->type = COMPUTE_PIPELINE;
    pipelineDx->strides = nullptr;
    pipelineDx->hasFsr = PAL_FALSE;
    pipelineDx->layout = layout;
    pipelineDx->shaderExports = nullptr;
    pipelineDx->localRootSignature = nullptr;

    *pipeline = (PalPipeline*)pipelineDx;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL createRayTracingPipelineD3D12(
    PalDevice* device,
    const PalRayTracingPipelineCreateInfo* info,
    PalPipeline** pipeline)
{
    HRESULT result = S_OK;
    PalResult palResult = PAL_RESULT_SUCCESS;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    PipelineLayoutD3D12* layout = (PipelineLayoutD3D12*)info->pipelineLayout;
    PipelineD3D12* pipelineDx = nullptr;

    if (!(deviceDx->features & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    RayTracingBuild tmp = {0};
    if (info->maxAttributeSize > deviceDx->limits.maxHitAttributeSize) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (info->maxPayloadSize > deviceDx->limits.maxPayloadSize) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (info->maxRecursionDepth > deviceDx->limits.maxRecursionDepth) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    uint32_t exportCount = 0;
    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderD3D12* shader = (ShaderD3D12*)info->shaders[i];
        exportCount += shader->entryCount;
    }

    uint32_t localExportCount = 0;
    ShaderBindingTableInfo sbtInfo = {0};
    for (uint32_t i = 0; i < info->shaderGroupCount; i++) {
        const PalRayTracingShaderGroupCreateInfo* tmp = &info->shaderGroups[i];
        if (tmp->type == PAL_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL) {
            ShaderD3D12* shader = (ShaderD3D12*)info->shaders[tmp->generalShaderIndex];
            ShaderEntry* entry = &shader->entries[tmp->generalShaderEntryIndex];

            switch (entry->stage) {
            case PAL_SHADER_STAGE_RAYGEN: {
                sbtInfo.raygenCount++;
                sbtInfo.raygenDataSize = max(sbtInfo.raygenDataSize, tmp->maxDataSize);
                break;
            }
            case PAL_SHADER_STAGE_MISS: {
                sbtInfo.missCount++;
                sbtInfo.missDataSize = max(sbtInfo.missDataSize, tmp->maxDataSize);
                break;
            }
            case PAL_SHADER_STAGE_CALLABLE: {
                sbtInfo.callableCount++;
                sbtInfo.callableDataSize = max(sbtInfo.callableDataSize, tmp->maxDataSize);
                break;
            }
            }

        } else {
            sbtInfo.hitDataSize = max(sbtInfo.hitDataSize, tmp->maxDataSize);
            sbtInfo.hitCount++;
        }

        if (tmp->maxDataSize) {
            localExportCount++;
        }
    }

    uint32_t localRootSize = 0;
    localRootSize = max(localRootSize, sbtInfo.raygenDataSize);
    localRootSize = max(localRootSize, sbtInfo.missDataSize);
    localRootSize = max(localRootSize, sbtInfo.hitDataSize);
    localRootSize = max(localRootSize, sbtInfo.callableDataSize);

    uint32_t subObjectCount = info->shaderCount + 3 + sbtInfo.hitCount;
    if (localRootSize) {
        subObjectCount += 2;
    }

    pipelineDx = palAllocate(g_D3D12.allocator, sizeof(PipelineD3D12), 0);
    if (!pipelineDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(pipelineDx, 0, sizeof(PipelineD3D12));

    pipelineDx->shaderExportCount = exportCount + sbtInfo.hitCount;
    tmp.subObjects = palAllocate(g_D3D12.allocator, sizeof(D3D12_STATE_SUBOBJECT) * subObjectCount, 0);
    if (!tmp.subObjects) {
        palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
        goto cleanup;
    }

    memset(tmp.subObjects, 0, sizeof(D3D12_STATE_SUBOBJECT) * subObjectCount);
    if (sbtInfo.hitCount) {
        tmp.hitGroups = palAllocate(g_D3D12.allocator, sizeof(RayHitGroup) * sbtInfo.hitCount, 0);
        if (!tmp.hitGroups) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
        memset(tmp.hitGroups, 0, sizeof(RayHitGroup) * sbtInfo.hitCount);
    }

    if (info->shaderCount) {
        tmp.libraryDescs = palAllocate(g_D3D12.allocator, sizeof(D3D12_DXIL_LIBRARY_DESC) * info->shaderCount, 0);
        if (!tmp.libraryDescs) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
        memset(tmp.libraryDescs, 0, sizeof(D3D12_DXIL_LIBRARY_DESC) * info->shaderCount);
    }

    if (exportCount) {
        tmp.exportDescs = palAllocate(g_D3D12.allocator, sizeof(D3D12_EXPORT_DESC) * exportCount, 0);
        if (!tmp.exportDescs) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
        memset(tmp.exportDescs, 0, sizeof(D3D12_EXPORT_DESC) * exportCount);
    }

    if (pipelineDx->shaderExportCount) {
        pipelineDx->shaderExports = palAllocate(
            g_D3D12.allocator,
            sizeof(ShaderExport) * pipelineDx->shaderExportCount,
            0);

        if (!pipelineDx->shaderExports) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
        memset(pipelineDx->shaderExports, 0, sizeof(ShaderExport) * pipelineDx->shaderExportCount);
    }

    if (localExportCount) {
        tmp.localExports = palAllocate(g_D3D12.allocator, sizeof(wchar_t*) * localExportCount, 0);
        if (!tmp.localExports) {
            palResult = palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
            goto cleanup;
        }
        memset((void*)tmp.localExports, 0, sizeof(wchar_t*) * localExportCount);
    }

    uint32_t subObjectIndex = 0;
    D3D12_GLOBAL_ROOT_SIGNATURE globalRootSignature = {0};
    globalRootSignature.pGlobalRootSignature = layout->handle;
    tmp.subObjects[subObjectIndex].Type = D3D12_STATE_SUBOBJECT_TYPE_GLOBAL_ROOT_SIGNATURE;
    tmp.subObjects[subObjectIndex].pDesc = &globalRootSignature;
    subObjectIndex++;

    D3D12_RAYTRACING_SHADER_CONFIG shaderConfig = {0};
    shaderConfig.MaxAttributeSizeInBytes = info->maxAttributeSize;
    shaderConfig.MaxPayloadSizeInBytes = info->maxPayloadSize;
    tmp.subObjects[subObjectIndex].Type = D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_SHADER_CONFIG;
    tmp.subObjects[subObjectIndex].pDesc = &shaderConfig;
    subObjectIndex++;

    D3D12_RAYTRACING_PIPELINE_CONFIG pipelineConfig = {0};
    pipelineConfig.MaxTraceRecursionDepth = info->maxRecursionDepth;
    tmp.subObjects[subObjectIndex].Type = D3D12_STATE_SUBOBJECT_TYPE_RAYTRACING_PIPELINE_CONFIG;
    tmp.subObjects[subObjectIndex].pDesc = &pipelineConfig;
    subObjectIndex++;

    uint32_t exportsOffset = 0;
    for (uint32_t i = 0; i < info->shaderCount; i++) {
        ShaderD3D12* shaderDx = (ShaderD3D12*)info->shaders[i];
        D3D12_DXIL_LIBRARY_DESC* libraryDesc = &tmp.libraryDescs[i];
        libraryDesc->DXILLibrary = shaderDx->byteCode;

        if (!tmp.exportDescs || !pipelineDx->shaderExports) {
            break; // or handle error
        }

        for (uint32_t j = 0; j < shaderDx->entryCount; j++) {
            D3D12_EXPORT_DESC* exportDesc = &tmp.exportDescs[exportsOffset + j];
            ShaderExport* shaderExport = &pipelineDx->shaderExports[exportsOffset + j];
            ShaderEntry* entry = &shaderDx->entries[j];

            shaderExport->isHitGroup = PAL_FALSE;
            shaderExport->stage = entry->stage;

            size_t maxChars = sizeof(shaderExport->entryName) / sizeof(shaderExport->entryName[0]);
            wcsncpy(shaderExport->entryName, entry->entryName, maxChars - 1);
            shaderExport->entryName[maxChars - 1] = L'\0';

            exportDesc->ExportToRename = nullptr;
            exportDesc->Flags = D3D12_EXPORT_FLAG_NONE;
            exportDesc->Name = shaderExport->entryName;
        }

        libraryDesc->pExports = &tmp.exportDescs[exportsOffset];
        libraryDesc->NumExports = shaderDx->entryCount;
        tmp.subObjects[subObjectIndex].Type = D3D12_STATE_SUBOBJECT_TYPE_DXIL_LIBRARY;
        tmp.subObjects[subObjectIndex].pDesc = libraryDesc;
        subObjectIndex++;
        exportsOffset += shaderDx->entryCount;
    }

    uint32_t localExportIndex = 0;
    uint32_t hitGroupIndex = 0;

    for (uint32_t i = 0; i < info->shaderGroupCount; i++) {
        const PalRayTracingShaderGroupCreateInfo* groupInfo = &info->shaderGroups[i];
        if (groupInfo->type == PAL_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL) {
            if (groupInfo->maxDataSize && tmp.localExports) {
                ShaderD3D12* shader = (ShaderD3D12*)info->shaders[groupInfo->generalShaderIndex];
                ShaderEntry* entry = &shader->entries[groupInfo->generalShaderEntryIndex];
                tmp.localExports[localExportIndex++] = entry->entryName;
            }
            continue;
        }

        if (!tmp.hitGroups || !pipelineDx->shaderExports || !tmp.subObjects) {
            break;
        }

        D3D12_HIT_GROUP_DESC* group = &tmp.hitGroups[hitGroupIndex].desc;
        getHitGroupName(hitGroupIndex, tmp.hitGroups[hitGroupIndex].entryName);

        ShaderExport* hitGroupExport = &pipelineDx->shaderExports[exportCount++];
        size_t maxChars = sizeof(hitGroupExport->entryName) / sizeof(hitGroupExport->entryName[0]);
        wcsncpy(hitGroupExport->entryName, tmp.hitGroups[hitGroupIndex].entryName, maxChars - 1);
        hitGroupExport->entryName[maxChars - 1] = L'\0';

        hitGroupExport->isHitGroup = PAL_TRUE;
        hitGroupExport->stage = PAL_SHADER_STAGE_CLOSEST_HIT;
        group->Type = D3D12_HIT_GROUP_TYPE_TRIANGLES;
        group->AnyHitShaderImport = nullptr;
        group->ClosestHitShaderImport = nullptr;
        group->IntersectionShaderImport = nullptr;

        group->HitGroupExport = tmp.hitGroups[hitGroupIndex].entryName;
        if (groupInfo->type == PAL_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT) {
            group->Type = D3D12_HIT_GROUP_TYPE_TRIANGLES;
        } else if (groupInfo->type == PAL_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT) {
            group->Type = D3D12_HIT_GROUP_TYPE_PROCEDURAL_PRIMITIVE;
        }

        if (groupInfo->anyHitShaderIndex != PAL_UNUSED_SHADER_INDEX) {
            ShaderD3D12* shader = (ShaderD3D12*)info->shaders[groupInfo->anyHitShaderIndex];
            ShaderEntry* entry = &shader->entries[groupInfo->anyHitShaderEntryIndex];
            group->AnyHitShaderImport = entry->entryName;
        }

        if (groupInfo->closestHitShaderIndex != PAL_UNUSED_SHADER_INDEX) {
            ShaderD3D12* shader = (ShaderD3D12*)info->shaders[groupInfo->closestHitShaderIndex];
            ShaderEntry* entry = &shader->entries[groupInfo->closestHitShaderEntryIndex];
            group->ClosestHitShaderImport = entry->entryName;
        }

        if (groupInfo->intersectionShaderIndex != PAL_UNUSED_SHADER_INDEX) {
            ShaderD3D12* shader = (ShaderD3D12*)info->shaders[groupInfo->intersectionShaderIndex];
            ShaderEntry* entry = &shader->entries[groupInfo->intersectionShaderEntryIndex];
            group->IntersectionShaderImport = entry->entryName;
        }

        if (groupInfo->maxDataSize && tmp.localExports) {
            tmp.localExports[localExportIndex++] = group->HitGroupExport;
        }

        tmp.subObjects[subObjectIndex].Type = D3D12_STATE_SUBOBJECT_TYPE_HIT_GROUP;
        tmp.subObjects[subObjectIndex].pDesc = group;
        subObjectIndex++;
        hitGroupIndex++;
    }

    D3D12_SUBOBJECT_TO_EXPORTS_ASSOCIATION localExportAssociation = {0};
    D3D12_LOCAL_ROOT_SIGNATURE localRootSignature = {0};
    if (localRootSize) {
        D3D12_ROOT_PARAMETER1 parameter = {0};
        parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        parameter.Constants.Num32BitValues = (UINT)(alignUp(localRootSize, 4) / 4);
        parameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

        D3D12_VERSIONED_ROOT_SIGNATURE_DESC rootDesc = {0};
        rootDesc.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
        rootDesc.Desc_1_1.NumParameters = 1;
        rootDesc.Desc_1_1.pParameters = &parameter;
        rootDesc.Desc_1_1.Flags = D3D12_ROOT_SIGNATURE_FLAG_LOCAL_ROOT_SIGNATURE;

        result = g_D3D12.serializeVersionedRootSignature(&rootDesc, &tmp.blob, nullptr);
        if (FAILED(result)) {
            palResult = makeResultD3D12(result);
            goto cleanup;
        }

        pollMessagesD3D12(deviceDx);

        result = deviceDx->handle->lpVtbl->CreateRootSignature(
            deviceDx->handle,
            0,
            tmp.blob->lpVtbl->GetBufferPointer(tmp.blob),
            tmp.blob->lpVtbl->GetBufferSize(tmp.blob),
            &g_IID_RootSignature,
            (void**)&pipelineDx->localRootSignature);

        tmp.blob->lpVtbl->Release(tmp.blob);
        tmp.blob = nullptr;

        if (FAILED(result)) {
            palResult = makeResultD3D12(result);
            goto cleanup;
        }

        pollMessagesD3D12(deviceDx);

        localRootSignature.pLocalRootSignature = pipelineDx->localRootSignature;
        tmp.subObjects[subObjectIndex].Type = D3D12_STATE_SUBOBJECT_TYPE_LOCAL_ROOT_SIGNATURE;
        tmp.subObjects[subObjectIndex].pDesc = &localRootSignature;

        localExportAssociation.pSubobjectToAssociate = &tmp.subObjects[subObjectIndex];
        localExportAssociation.pExports = tmp.localExports;
        localExportAssociation.NumExports = localExportCount;
        subObjectIndex++;

        tmp.subObjects[subObjectIndex].Type = D3D12_STATE_SUBOBJECT_TYPE_SUBOBJECT_TO_EXPORTS_ASSOCIATION;
        tmp.subObjects[subObjectIndex].pDesc = &localExportAssociation;
        subObjectIndex++;
    }

    D3D12_STATE_OBJECT_DESC desc = {0};
    desc.Type = D3D12_STATE_OBJECT_TYPE_RAYTRACING_PIPELINE;
    desc.NumSubobjects = subObjectCount;
    desc.pSubobjects = tmp.subObjects;

    result = deviceDx->handle->lpVtbl->CreateStateObject(
        deviceDx->handle,
        &desc,
        &g_IID_StateObject,
        &pipelineDx->handle);

    if (FAILED(result)) {
        palResult = makeResultD3D12(result);
        goto cleanup;
    }

    pollMessagesD3D12(deviceDx);
    freeRayTracingBuildBuffersD3D12(&tmp);

    pipelineDx->type = RAY_TRACING_PIPELINE;
    pipelineDx->strides = nullptr;
    pipelineDx->hasFsr = PAL_FALSE;
    pipelineDx->layout = layout;
    pipelineDx->sbtInfo = sbtInfo;

    *pipeline = (PalPipeline*)pipelineDx;
    return PAL_RESULT_SUCCESS;

cleanup:
    pollMessagesD3D12(deviceDx);

    freeRayTracingBuildBuffersD3D12(&tmp);

    if (pipelineDx->localRootSignature) {
        pipelineDx->localRootSignature->lpVtbl->Release(pipelineDx->localRootSignature);
    }

    if (pipelineDx->shaderExports) {
        palFree(g_D3D12.allocator, pipelineDx->shaderExports);
    }

    palFree(g_D3D12.allocator, pipelineDx);
    return palResult;
}

void PAL_CALL destroyPipelineD3D12(PalPipeline* pipeline)
{
    PipelineD3D12* pipelineDx = (PipelineD3D12*)pipeline;
    if (pipelineDx->type == RAY_TRACING_PIPELINE) {
        ID3D12StateObject* handle = pipelineDx->handle;
        handle->lpVtbl->Release(handle);
    } else {
        ID3D12PipelineState* handle = pipelineDx->handle;
        handle->lpVtbl->Release(handle);
    }

    if (pipelineDx->localRootSignature) {
        pipelineDx->localRootSignature->lpVtbl->Release(pipelineDx->localRootSignature);
    }

    if (pipelineDx->strides) {
        palFree(g_D3D12.allocator, pipelineDx->strides);
    }

    if (pipelineDx->shaderExports) {
        palFree(g_D3D12.allocator, pipelineDx->shaderExports);
    }

    palFree(g_D3D12.allocator, pipelineDx);
}

void PAL_CALL queryMultiViewCapabilitiesD3D12(
    PalDevice* device,
    PalMultiViewCapabilities* caps)
{
    (void)device;

    caps->maxViewCount = D3D12_MAX_VIEW_INSTANCE_COUNT;
}

void PAL_CALL queryMultiViewportCapabilitiesD3D12(
    PalDevice* device,
    PalMultiViewportCapabilities* caps)
{
    (void)device;

    caps->maxCount = D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
}

void PAL_CALL queryRayTracingCapabilitiesD3D12(
    PalDevice* device,
    PalRayTracingCapabilities* caps)
{
    (void)device;

    caps->maxRecursionDepth = 31;
    caps->maxHitAttributeSize = 32;
    caps->maxInstanceCount = 1000000;
    caps->maxPrimitiveCount = 10000000;
    caps->maxGeometryCount = 100000;
    caps->maxPayloadSize = 64;
    caps->maxDispatchInvocations = 16000000;
}

void PAL_CALL queryDepthStencilCapabilitiesD3D12(
    PalDevice* device,
    PalDepthStencilCapabilities* caps)
{
    (void)device;

    caps->supportedDepthResolveModes = (1u << PAL_RESOLVE_MODE_AVERAGE);
    caps->supportedDepthResolveModes |= (1u << PAL_RESOLVE_MODE_MIN);
    caps->supportedDepthResolveModes |= (1u << PAL_RESOLVE_MODE_MAX);
    caps->supportedStencilResolveModes = (1u << PAL_RESOLVE_MODE_MIN);
    caps->supportedStencilResolveModes |= (1u << PAL_RESOLVE_MODE_MAX);
    caps->supportsIndependentResolve = PAL_FALSE;
    caps->supportsIndependentResolveNone = PAL_FALSE;
}

void PAL_CALL queryFragmentShadingRateCapabilitiesD3D12(
    PalDevice* device,
    PalFragmentShadingRateCapabilities* caps)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    D3D12_FEATURE_DATA_D3D12_OPTIONS6 options = {0};
    deviceDx->handle->lpVtbl->CheckFeatureSupport(
        deviceDx->handle,
        D3D12_FEATURE_D3D12_OPTIONS6,
        &options,
        sizeof(options));

    caps->supportedShadingRates = 0;
    caps->supportedCombinerOps = 0;
    caps->minTexelWidth = 0;
    caps->minTexelHeight = 0;
    caps->maxTexelWidth = 0;
    caps->maxTexelHeight = 0;

    if (options.VariableShadingRateTier == D3D12_VARIABLE_SHADING_RATE_TIER_NOT_SUPPORTED) {
        return;
    }

    caps->supportedShadingRates = (1u << PAL_FRAGMENT_SHADING_RATE_1X1);
    caps->supportedShadingRates |= (1u << PAL_FRAGMENT_SHADING_RATE_1X2);
    caps->supportedShadingRates |= (1u << PAL_FRAGMENT_SHADING_RATE_2X1);
    caps->supportedShadingRates |= (1u << PAL_FRAGMENT_SHADING_RATE_2X2);

    if (options.AdditionalShadingRatesSupported) {
        caps->supportedShadingRates |= (1u << PAL_FRAGMENT_SHADING_RATE_2X4);
        caps->supportedShadingRates |= (1u << PAL_FRAGMENT_SHADING_RATE_4X2);
        caps->supportedShadingRates |= (1u << PAL_FRAGMENT_SHADING_RATE_4X4);
    }

    caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP);
    caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE);
    caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MIN);
    caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MAX);
    caps->supportedCombinerOps |= (1u << PAL_FRAGMENT_SHADING_RATE_COMBINER_OP_MUL);

    if (options.VariableShadingRateTier >= D3D12_VARIABLE_SHADING_RATE_TIER_2) {
        caps->minTexelWidth = options.ShadingRateImageTileSize;
        caps->minTexelHeight = options.ShadingRateImageTileSize;
        caps->maxTexelWidth = options.ShadingRateImageTileSize;
        caps->maxTexelHeight = options.ShadingRateImageTileSize;
    }
}

#endif // PAL_HAS_D3D12_BACKEND