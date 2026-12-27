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

#include "pal2/core/library.h"
#include "pal2/graphics/shader.h"
#include <string.h>

typedef int32_t HRESULT;
typedef uint32_t D3DShaderInputType;
typedef uint32_t D3DRegisterComponentType;

#define SUCCEEDED(hr) ((hr) >= 0)

#ifdef _WIN32
#define DXIL_LIB_NAME "dxcompiler.dll"
#define DXBC_LIB_NAME "d3dcompiler_47.dll"
#else
#define DXIL_LIB_NAME "libdxcompiler.so"
#define DXBC_LIB_NAME ""
#endif // _WIN32

#define D3D_SIT_CBUFFER 0
#define D3D_SIT_TBUFFER 1
#define D3D_SIT_TEXTURE 2
#define D3D_SIT_SAMPLER 3
#define D3D_SIT_UAV_RWTYPED 4
#define D3D_SIT_STRUCTURED 5
#define D3D_SIT_UAV_RWSTRUCTURED 6
#define D3D_SIT_BYTEADDRESS 7
#define D3D_SIT_UAV_RWBYTEADDRESS 8
#define D3D_SIT_UAV_APPEND_STRUCTURED 9
#define D3D_SIT_UAV_CONSUME_STRUCTURED 10
#define D3D_SIT_UAV_RWSTRUCTURED_WITH_COUNTER 11
#define D3D_SIT_RTACCELERATIONSTRUCTURE 12

#define D3D_REGISTER_COMPONENT_UNKNOWN 0
#define D3D_REGISTER_COMPONENT_UINT32 1
#define D3D_REGISTER_COMPONENT_SINT32 2
#define D3D_REGISTER_COMPONENT_FLOAT32 3

typedef struct DxcUtils DxcUtils;
typedef struct ID3D12ShaderReflectionConstantBuffer ID3D12ShaderReflectionConstantBuffer;
typedef struct ID3D12ShaderReflection ID3D12ShaderReflection;
typedef struct ID3D12FunctionReflection ID3D12FunctionReflection;
typedef struct ID3D12LibraryReflection ID3D12LibraryReflection;

typedef struct IID {
    uint32_t data1;
    uint16_t data2;
    uint16_t data3;
    uint8_t data4[8];
} IID;

typedef struct DxcBuffer {
    const void* ptr;
    size_t size;
    uint32_t encoding;
} DxcBuffer;

typedef struct IDxcUtilsVtbl {
    HRESULT(PAL_CALL* QueryInterface)(
        DxcUtils* self,
        const IID* riid,
        void** ppvObject);

    uint32_t(PAL_CALL* AddRef)(DxcUtils* self);
    uint32_t(PAL_CALL* Release)(DxcUtils* self);
    void* _padding[11];

    HRESULT(PAL_CALL* CreateReflection)(
        DxcUtils* self,
        const DxcBuffer* pData,
        const IID* iid,
        void** ppvReflection);
} IDxcUtilsVtbl;

struct DxcUtils {
    const IDxcUtilsVtbl* vtbl;
};

typedef struct D3D12ShaderDesc {
    uint32_t version;
    const char* creator;
    uint32_t flags;
    uint32_t constantBuffers;
    uint32_t boundResources;
    uint32_t inputParameters;
    uint32_t outputParameters;
    uint32_t instructionCount;
    uint32_t tempRegisterCount;
    uint32_t tempArrayCount;
    uint32_t defCount;
    uint32_t dclCount;
    uint32_t textureNormalInstructions;
    uint32_t textureLoadInstructions;
    uint32_t textureCompInstructions;
    uint32_t textureBiasInstructions;
    uint32_t textureGradientInstructions;
    uint32_t floatInstructionCount;
    uint32_t intInstructionCount;
    uint32_t uintInstructionCount;
    uint32_t staticFlowControlCount;
    uint32_t dynamicFlowControlCount;
    uint32_t macroInstructionCount;
    uint32_t arrayInstructionCount;
    uint32_t cutInstructionCount;
    uint32_t emitInstructionCount;
    uint32_t gsOutputTopology;
    uint32_t gsmMaxOutputVertexCount;
    uint32_t inputPrimitive;
    uint32_t patchConstantParameters;
    uint32_t cGsInstanceCount;
    uint32_t cControlPoints;
    uint32_t hsOutputPrimitive;
    uint32_t hsPartitioning;
    uint32_t tessellatorDomain;
    uint32_t cBarrierInstructions;
    uint32_t cInterlockedInstructions;
    uint32_t cTextureStoreInstructions;
} D3D12ShaderDesc;

typedef struct D3D12ShaderInputBindDesc {
    const char* name;
    D3DShaderInputType type;
    uint32_t bindPoint;
    uint32_t bindCount;
    uint32_t uFlags;
    uint32_t returnType;
    uint32_t dimension;
    uint32_t numSamples;
    uint32_t space;
    uint32_t uID;
} D3D12ShaderInputBindDesc;

typedef struct D3D12SignatureParameterDesc {
    const char* semanticName;
    uint32_t semanticIndex;
    uint32_t registerIndex;
    uint32_t systemValueType;
    D3DRegisterComponentType componentType;
    uint8_t mask;
    uint8_t readWriteMask;
    uint32_t stream;
    uint32_t minPrecision;
} D3D12SignatureParameterDesc;

typedef struct D3D12ShaderBufferDesc {
    const char* name;
    uint32_t type;
    uint32_t variables;
    uint32_t size;
    uint32_t uFlags;
} D3D12ShaderBufferDesc;

typedef struct D3D12LibraryDesc {
    const char* creator;
    uint32_t flags;
    uint32_t functionCount;
} D3D12LibraryDesc;

typedef struct D3D12FunctionDesc {
    uint32_t version;
    const char* creator;
    uint32_t flags;
    uint32_t constantBuffers;
    uint32_t boundResources;
    uint32_t instructionCount;
    uint32_t tempRegisterCount;
    uint32_t tempArrayCount;
    uint32_t defCount;
    uint32_t dclCount;
    uint32_t textureNormalInstructions;
    uint32_t textureLoadInstructions;
    uint32_t textureCompInstructions;
    uint32_t textureBiasInstructions;
    uint32_t textureGradientInstructions;
    uint32_t floatInstructionCount;
    uint32_t intInstructionCount;
    uint32_t uintInstructionCount;
    uint32_t staticFlowControlCount;
    uint32_t dynamicFlowControlCount;
    uint32_t macroInstructionCount;
    uint32_t arrayInstructionCount;
    uint32_t movInstructionCount;
    uint32_t movcInstructionCount;
    uint32_t conversionInstructionCount;
    uint32_t bitwiseInstructionCount;
    uint32_t minFeatureLevel;
    uint64_t requiredFeatureFlags;
    const char* name;
    int32_t functionParameterCount;
    int32_t hasReturn;
    int32_t has10Level9VertexShader;
    int32_t has10Level9PixelShader;
} D3D12FunctionDesc;

typedef struct ID3D12ShaderReflectionConstantBufferVtbl {
    HRESULT(PAL_CALL* GetDesc)(
        ID3D12ShaderReflectionConstantBuffer* self,
        D3D12ShaderBufferDesc* pDesc);

    void* GetVariableByIndex;
    void* GetVariableByName;
} ID3D12ShaderReflectionConstantBufferVtbl;

struct ID3D12ShaderReflectionConstantBuffer {
    const ID3D12ShaderReflectionConstantBufferVtbl* vtbl;
};

typedef struct ID3D12ShaderReflectionVtbl {
    HRESULT(PAL_CALL* QueryInterface)(
        ID3D12ShaderReflection* self,
        const IID* riid,
        void** ppvObject);

    uint32_t(PAL_CALL* AddRef)(ID3D12ShaderReflection* self);
    uint32_t(PAL_CALL* Release)(ID3D12ShaderReflection* self);

    HRESULT(PAL_CALL* GetDesc)(
        ID3D12ShaderReflection* self,
        D3D12ShaderDesc* pDesc);

    ID3D12ShaderReflectionConstantBuffer*(PAL_CALL* GetConstantBufferByIndex)(
        ID3D12ShaderReflection* self,
        uint32_t index);

    ID3D12ShaderReflectionConstantBuffer*(PAL_CALL* GetConstantBufferByName)(
        ID3D12ShaderReflection* self,
        const char* name);

    HRESULT(PAL_CALL* GetResourceBindingDesc)(
        ID3D12ShaderReflection* self,
        uint32_t resourceIndex,
        D3D12ShaderInputBindDesc* pDesc);

    HRESULT(PAL_CALL* GetInputParameterDesc)(
        ID3D12ShaderReflection* self,
        uint32_t parameterIndex,
        D3D12SignatureParameterDesc* pDesc);

    HRESULT(PAL_CALL* GetOutputParameterDesc)(
        ID3D12ShaderReflection* self,
        uint32_t parameterIndex,
        D3D12SignatureParameterDesc* pDesc);

    void* GetPatchConstantParameterDesc;
    void* GetVariableByName;
    void* GetResourceBindingDescByName;

    uint32_t(PAL_CALL* GetMovInstructionCount)(ID3D12ShaderReflection* self);
    uint32_t(PAL_CALL* GetMovcInstructionCount)(ID3D12ShaderReflection* self);
    uint32_t(PAL_CALL* GetConversionInstructionCount)(ID3D12ShaderReflection* self);
    uint32_t(PAL_CALL* GetBitwiseInstructionCount)(ID3D12ShaderReflection* self);
    uint32_t(PAL_CALL* GetGSInputPrimitive)(ID3D12ShaderReflection* self);
    int32_t(PAL_CALL* IsSampleFrequencyShader)(ID3D12ShaderReflection* self);
    uint32_t(PAL_CALL* GetNumInterfaceSlots)(ID3D12ShaderReflection* self);

    HRESULT(PAL_CALL* GetMinFeatureLevel)(
        ID3D12ShaderReflection* self,
        uint32_t* pLevel);

    uint32_t(PAL_CALL* GetThreadGroupSize)(
        ID3D12ShaderReflection* self,
        uint32_t* pSizeX,
        uint32_t* pSizeY,
        uint32_t* pSizeZ);
} ID3D12ShaderReflectionVtbl;

struct ID3D12ShaderReflection {
    const ID3D12ShaderReflectionVtbl* vtbl;
};

typedef struct ID3D12FunctionReflectionVtbl {
    HRESULT(PAL_CALL* GetDesc)(
        ID3D12FunctionReflection* self,
        D3D12FunctionDesc* pDesc);

    ID3D12ShaderReflectionConstantBuffer*(PAL_CALL* GetConstantBufferByIndex)(
        ID3D12FunctionReflection* self,
        uint32_t index);

    ID3D12ShaderReflectionConstantBuffer*(PAL_CALL* GetConstantBufferByName)(
        ID3D12FunctionReflection* self,
        const char* name);

    HRESULT(PAL_CALL* GetResourceBindingDesc)(
        ID3D12FunctionReflection* self,
        uint32_t resourceIndex,
        D3D12ShaderInputBindDesc* pDesc);

    void* GetVariableByName;
    void* GetResourceBindingDescByName;
    void* GetFunctionParameter;
} ID3D12FunctionReflectionVtbl;

struct ID3D12FunctionReflection {
    const ID3D12FunctionReflectionVtbl* vtbl;
};

typedef struct ID3D12LibraryReflectionVtbl {
    HRESULT(PAL_CALL* QueryInterface)(
        ID3D12LibraryReflection* self,
        const IID* riid,
        void** ppvObject);

    uint32_t(PAL_CALL* AddRef)(ID3D12LibraryReflection* self);
    uint32_t(PAL_CALL* Release)(ID3D12LibraryReflection* self);

    HRESULT(PAL_CALL* GetDesc)(
        ID3D12LibraryReflection* self,
        D3D12LibraryDesc* pDesc);

    ID3D12FunctionReflection*(PAL_CALL* GetFunctionByIndex)(
        ID3D12LibraryReflection* self,
        int32_t functionIndex);
} ID3D12LibraryReflectionVtbl;

struct ID3D12LibraryReflection {
    const ID3D12LibraryReflectionVtbl* vtbl;
};

typedef HRESULT(PAL_CALL* DxcCreateInstanceFn)(
    const IID* rclsid,
    const IID* riid,
    void** ppv);

typedef HRESULT(PAL_CALL* D3DReflectFn)(
    const void* pSrcData,
    size_t SrcDataSize,
    const IID* pInterface,
    void** ppReflector);

static const IID s_IID_DxcUtils = {0x6245d6af, 0x66e0, 0x48fd, {0x80, 0xb4, 0x4d, 0x27, 0x17, 0x96, 0x74, 0x8c}};
static const IID s_IID_IdxcUtils = {0x4605c4cb, 0x2019, 0x492a, {0xad, 0xa4, 0x65, 0xf2, 0x0b, 0xb7, 0xd6, 0x7f}};
static const IID s_IID_Reflection = {0x5a58797d, 0xa72c, 0x478d, {0x8b, 0xa2, 0xef, 0xc6, 0xb0, 0xef, 0xe8, 0x8e}};
static const IID s_IID_LibReflection = {0x8e349d19, 0x54db, 0x4a56, {0x9d, 0xc9, 0x11, 0x9d, 0x87, 0xbd, 0xb8, 0x04}};

static PalBool isRayTracingStage(PalShaderStage stage)
{
    switch (stage) {
    case PAL_SHADER_STAGE_RAYGEN:
    case PAL_SHADER_STAGE_CLOSEST_HIT:
    case PAL_SHADER_STAGE_ANY_HIT:
    case PAL_SHADER_STAGE_MISS:
    case PAL_SHADER_STAGE_INTERSECTION:
    case PAL_SHADER_STAGE_CALLABLE: {
        return PAL_TRUE;
    }

    default:
        return PAL_FALSE;
    }
}

static PalBool matchesDxilEntryName(
    const char* exportedName,
    const char* entryName)
{
    if (!exportedName || !entryName) {
        return PAL_FALSE;
    }

    if (strcmp(exportedName, entryName) == 0) {
        return PAL_TRUE;
    }

    // DXC mangles HLSL library exports as "\x01?<entryName>@@..."
    const char* qmark = strchr(exportedName, '?');
    if (qmark) {
        qmark++;
        size_t entryLen = strlen(entryName);
        if (strncmp(qmark, entryName, entryLen) == 0 && qmark[entryLen] == '@') {
            return PAL_TRUE;
        }
    }

    return PAL_FALSE;
}

static PalVertexType signatureToVertexType(const D3D12SignatureParameterDesc* param)
{
    uint32_t count = 0;
    for (uint32_t bit = 0; bit < 4; bit++) {
        if ((param->mask & (1u << bit)) != 0) {
            count++;
        }
    }

    switch (param->componentType) {
    case D3D_REGISTER_COMPONENT_FLOAT32: {
        switch (count) {
        case 1:
            return PAL_VERTEX_TYPE_FLOAT;
        case 2:
            return PAL_VERTEX_TYPE_FLOAT2;
        case 3:
            return PAL_VERTEX_TYPE_FLOAT3;
        case 4:
            return PAL_VERTEX_TYPE_FLOAT4;
        }
        break;
    }

    case D3D_REGISTER_COMPONENT_SINT32: {
        switch (count) {
        case 1:
            return PAL_VERTEX_TYPE_INT32;
        case 2:
            return PAL_VERTEX_TYPE_INT32_2;
        case 3:
            return PAL_VERTEX_TYPE_INT32_3;
        case 4:
            return PAL_VERTEX_TYPE_INT32_4;
        }
        break;
    }

    case D3D_REGISTER_COMPONENT_UINT32: {
        switch (count) {
        case 1:
            return PAL_VERTEX_TYPE_UINT32;
        case 2:
            return PAL_VERTEX_TYPE_UINT32_2;
        case 3:
            return PAL_VERTEX_TYPE_UINT32_3;
        case 4:
            return PAL_VERTEX_TYPE_UINT32_4;
        }
        break;
    }

    default:
        break;
    }

    return PAL_VERTEX_TYPE_UNDEFINED;
}

static PalBool resourceTypeToDescriptorType(
    D3DShaderInputType type,
    PalDescriptorType* outType)
{
    switch (type) {
    case D3D_SIT_CBUFFER: {
        *outType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        return PAL_TRUE;
    }

    case D3D_SIT_TEXTURE: {
        *outType = PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        return PAL_TRUE;
    }

    case D3D_SIT_SAMPLER: {
        *outType = PAL_DESCRIPTOR_TYPE_SAMPLER;
        return PAL_TRUE;
    }

    case D3D_SIT_UAV_RWTYPED: {
        *outType = PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        return PAL_TRUE;
    }

    case D3D_SIT_STRUCTURED:
    case D3D_SIT_UAV_RWSTRUCTURED:
    case D3D_SIT_BYTEADDRESS:
    case D3D_SIT_UAV_RWBYTEADDRESS:
    case D3D_SIT_UAV_APPEND_STRUCTURED:
    case D3D_SIT_UAV_CONSUME_STRUCTURED:
    case D3D_SIT_UAV_RWSTRUCTURED_WITH_COUNTER: {
        *outType = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        return PAL_TRUE;
    }

    case D3D_SIT_RTACCELERATIONSTRUCTURE: {
        *outType = PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE;
        return PAL_TRUE;
    }

    default:
        return PAL_FALSE;
    }
}

static uint32_t getConstantBufferSizeFromDesc(ID3D12ShaderReflectionConstantBuffer* cb)
{
    if (!cb) {
        return 0;
    }

    D3D12ShaderBufferDesc cbDesc = {0};
    if (!SUCCEEDED(cb->vtbl->GetDesc(cb, &cbDesc))) {
        return 0;
    }

    return cbDesc.size;
}

static PalBool processResourceBinding(
    const D3D12ShaderInputBindDesc* bindDesc,
    uint32_t blockSize,
    PalShaderReflectionInfo* info,
    uint32_t* bindingCount,
    uint32_t* pushConstantOffset,
    uint32_t* pushConstantSize)
{
    PalDescriptorType descType = 0;
    if (!resourceTypeToDescriptorType(bindDesc->type, &descType)) {
        return PAL_FALSE;
    }

    if (descType == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER && bindDesc->name &&
        (strcmp(bindDesc->name, "$Globals") == 0 || strncmp(bindDesc->name, "push_constant", 13) == 0)) {
        *pushConstantOffset = 0;
        *pushConstantSize = blockSize;
        return PAL_TRUE;
    }

    if (info->bindings && *bindingCount < info->bindingCount) {
        info->bindings[*bindingCount].set = bindDesc->space;
        info->bindings[*bindingCount].binding = bindDesc->bindPoint;
        info->bindings[*bindingCount].type = descType;
        info->bindings[*bindingCount].descriptorCount = bindDesc->bindCount;
        info->bindings[*bindingCount].blockSize = (descType == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER) ? blockSize : 0;
    }

    (*bindingCount)++;
    return PAL_TRUE;
}

static PalResult extractShaderReflection(
    ID3D12ShaderReflection* reflection,
    PalShaderStage stage,
    PalShaderReflectionInfo* info)
{
    D3D12ShaderDesc shaderDesc = {0};
    if (!SUCCEEDED(reflection->vtbl->GetDesc(reflection, &shaderDesc))) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    uint32_t bindingCount = 0;
    uint32_t pushConstantOffset = 0;
    uint32_t pushConstantSize = 0;

    for (uint32_t i = 0; i < shaderDesc.boundResources; i++) {
        D3D12ShaderInputBindDesc bindDesc = {0};
        if (!SUCCEEDED(reflection->vtbl->GetResourceBindingDesc(reflection, i, &bindDesc))) {
            continue;
        }

        uint32_t blockSize = 0;
        if (bindDesc.type == D3D_SIT_CBUFFER) {
            ID3D12ShaderReflectionConstantBuffer* cb = reflection->vtbl->GetConstantBufferByName(
                reflection,
                bindDesc.name);
            blockSize = getConstantBufferSizeFromDesc(cb);
        }

        processResourceBinding(&bindDesc, blockSize, info, &bindingCount, &pushConstantOffset, &pushConstantSize);
    }

    uint32_t inputCount = 0;
    for (uint32_t i = 0; i < shaderDesc.inputParameters; i++) {
        D3D12SignatureParameterDesc param = {0};
        if (!SUCCEEDED(reflection->vtbl->GetInputParameterDesc(reflection, i, &param)) || param.systemValueType != 0) {
            continue;
        }

        if (info->inputs && inputCount < info->inputCount) {
            info->inputs[inputCount].location = param.registerIndex;
            info->inputs[inputCount].type = signatureToVertexType(&param);
        }
        inputCount++;
    }

    uint32_t outputCount = 0;
    for (uint32_t i = 0; i < shaderDesc.outputParameters; i++) {
        D3D12SignatureParameterDesc param = {0};
        if (!SUCCEEDED(reflection->vtbl->GetOutputParameterDesc(reflection, i, &param))) {
            continue;
        }

        PalBool isPixelColorTarget =
            (stage == PAL_SHADER_STAGE_FRAGMENT && param.semanticName && strcmp(param.semanticName, "SV_Target") == 0);

        if (param.systemValueType != 0 && !isPixelColorTarget) {
            continue;
        }

        if (info->outputs && outputCount < info->outputCount) {
            info->outputs[outputCount].location = param.registerIndex;
            info->outputs[outputCount].type = signatureToVertexType(&param);
        }
        outputCount++;
    }

    uint32_t localSize[3] = {0, 0, 0};
    if (stage == PAL_SHADER_STAGE_COMPUTE || stage == PAL_SHADER_STAGE_MESH || stage == PAL_SHADER_STAGE_TASK) {
        reflection->vtbl->GetThreadGroupSize(reflection, &localSize[0], &localSize[1], &localSize[2]);
    }

    info->bindingCount = bindingCount;
    info->inputCount = inputCount;
    info->outputCount = outputCount;
    info->pushConstantOffset = pushConstantOffset;
    info->pushConstantSize = pushConstantSize;
    info->localSize[0] = localSize[0];
    info->localSize[1] = localSize[1];
    info->localSize[2] = localSize[2];

    return PAL_RESULT_SUCCESS;
}

static PalResult extractLibraryReflection(
    ID3D12LibraryReflection* libReflection,
    const char* entryName,
    PalShaderReflectionInfo* info)
{
    D3D12LibraryDesc libDesc = {0};
    if (!SUCCEEDED(libReflection->vtbl->GetDesc(libReflection, &libDesc))) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    ID3D12FunctionReflection* matchedFunction = nullptr;
    D3D12FunctionDesc matchedDesc = {0};

    for (uint32_t i = 0; i < libDesc.functionCount; i++) {
        ID3D12FunctionReflection* fn = libReflection->vtbl->GetFunctionByIndex(libReflection, (int32_t)i);
        if (!fn) {
            continue;
        }

        D3D12FunctionDesc fnDesc = {0};
        if (SUCCEEDED(fn->vtbl->GetDesc(fn, &fnDesc)) && matchesDxilEntryName(fnDesc.name, entryName)) {
            matchedFunction = fn;
            matchedDesc = fnDesc;
            break;
        }
    }

    if (!matchedFunction) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_NONE, 0);
    }

    uint32_t bindingCount = 0;
    uint32_t pushConstantOffset = 0;
    uint32_t pushConstantSize = 0;

    for (uint32_t i = 0; i < matchedDesc.boundResources; i++) {
        D3D12ShaderInputBindDesc bindDesc = {0};
        if (!SUCCEEDED(matchedFunction->vtbl->GetResourceBindingDesc(matchedFunction, i, &bindDesc))) {
            continue;
        }

        uint32_t blockSize = 0;
        if (bindDesc.type == D3D_SIT_CBUFFER) {
            ID3D12ShaderReflectionConstantBuffer* cb = matchedFunction->vtbl->GetConstantBufferByName(
                matchedFunction,
                bindDesc.name);
            blockSize = getConstantBufferSizeFromDesc(cb);
        }

        processResourceBinding(&bindDesc, blockSize, info, &bindingCount, &pushConstantOffset, &pushConstantSize);
    }

    info->bindingCount = bindingCount;
    info->inputCount = 0;
    info->outputCount = 0;
    info->pushConstantOffset = pushConstantOffset;
    info->pushConstantSize = pushConstantSize;
    info->localSize[0] = 0;
    info->localSize[1] = 0;
    info->localSize[2] = 0;

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL reflectShaderDxil(
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info)
{
    PalLibrary* library = palLoadLibrary(DXIL_LIB_NAME);
    if (!library) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    DxcCreateInstanceFn dxcCreateInstance = (DxcCreateInstanceFn)palGetSymbol(library, "DxcCreateInstance");
    if (!dxcCreateInstance) {
        palFreeLibrary(library);
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_NONE, 0);
    }

    DxcUtils* utils = nullptr;
    HRESULT hr = dxcCreateInstance(&s_IID_DxcUtils, &s_IID_IdxcUtils, (void**)&utils);
    if (!SUCCEEDED(hr) || !utils) {
        palFreeLibrary(library);
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_NONE, 0);
    }

    DxcBuffer dxcBuffer = {
        .ptr = code,
        .size = (size_t)codeSize,
        .encoding = 0,
    };

    PalResult result = PAL_RESULT_SUCCESS;
    if (isRayTracingStage(stage)) {
        ID3D12LibraryReflection* libReflection = nullptr;
        hr = utils->vtbl->CreateReflection(utils, &dxcBuffer, &s_IID_LibReflection, (void**)&libReflection);
        utils->vtbl->Release(utils);

        if (!SUCCEEDED(hr) || !libReflection) {
            palFreeLibrary(library);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }

        result = extractLibraryReflection(libReflection, entryName, info);
        libReflection->vtbl->Release(libReflection);
    } else {
        ID3D12ShaderReflection* reflection = nullptr;
        hr = utils->vtbl->CreateReflection(utils, &dxcBuffer, &s_IID_Reflection, (void**)&reflection);
        utils->vtbl->Release(utils);

        if (!SUCCEEDED(hr) || !reflection) {
            palFreeLibrary(library);
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }

        result = extractShaderReflection(reflection, stage, info);
        reflection->vtbl->Release(reflection);
    }

    palFreeLibrary(library);
    return result;
}

PalResult PAL_CALL reflectShaderDxbc(
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info)
{
    (void)entryName;

    PalLibrary* library = palLoadLibrary(DXBC_LIB_NAME);
    if (!library) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);
    }

    D3DReflectFn d3DReflect = (D3DReflectFn)palGetSymbol(library, "D3DReflect");
    if (!d3DReflect) {
        palFreeLibrary(library);
        return palMakeResult(PAL_RESULT_CODE_PLATFORM_FAILURE, PAL_RESULT_SOURCE_NONE, 0);
    }

    ID3D12ShaderReflection* reflection = nullptr;
    HRESULT hr = d3DReflect(code, (size_t)codeSize, &s_IID_Reflection, (void**)&reflection);
    if (!SUCCEEDED(hr) || !reflection) {
        palFreeLibrary(library);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    PalResult result = extractShaderReflection(reflection, stage, info);
    reflection->vtbl->Release(reflection);
    palFreeLibrary(library);
    return result;
}