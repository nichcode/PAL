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

#include "graphics/backend_graphics.h"
#include "pal2/graphics/shader.h"
#include <string.h>

typedef uint32_t SpvOp;
typedef uint32_t SpvExecutionModel;
typedef uint32_t SpvExecutionMode;
typedef uint32_t SpvStorageClass;
typedef uint32_t SpvDecoration;
typedef uint32_t SpvObjectKind;

#define SPV_MAGIC_NUMBER 0x07230203u

#define SPV_OP_ENTRY_POINT 15u
#define SPV_OP_EXECUTION_MODE 16u
#define SPV_OP_TYPE_VOID 19u
#define SPV_OP_TYPE_BOOL 20u
#define SPV_OP_TYPE_INT 21u
#define SPV_OP_TYPE_FLOAT 22u
#define SPV_OP_TYPE_VECTOR 23u
#define SPV_OP_TYPE_MATRIX 24u
#define SPV_OP_TYPE_IMAGE 25u
#define SPV_OP_TYPE_SAMPLER 26u
#define SPV_OP_TYPE_SAMPLED_IMAGE 27u
#define SPV_OP_TYPE_ARRAY 28u
#define SPV_OP_TYPE_RUNTIME_ARRAY 29u
#define SPV_OP_TYPE_STRUCT 30u
#define SPV_OP_TYPE_POINTER 32u
#define SPV_OP_CONSTANT 43u
#define SPV_OP_SPEC_CONSTANT 50u
#define SPV_OP_FUNCTION 54u
#define SPV_OP_VARIABLE 59u
#define SPV_OP_DECORATE 71u
#define SPV_OP_MEMBER_DECORATE 72u
#define SPV_OP_EXECUTION_MODE_ID 331u
#define SPV_OP_TYPE_ACCELERATION_STRUCTURE_KHR 5341u

#define SPV_EXECUTION_MODEL_VERTEX 0u
#define SPV_EXECUTION_MODEL_TESSELLATION_CONTROL 1u
#define SPV_EXECUTION_MODEL_TESSELLATION_EVALUATION 2u
#define SPV_EXECUTION_MODEL_GEOMETRY 3u
#define SPV_EXECUTION_MODEL_FRAGMENT 4u
#define SPV_EXECUTION_MODEL_GL_COMPUTE 5u
#define SPV_EXECUTION_MODEL_RAY_GENERATION_KHR 5313u
#define SPV_EXECUTION_MODEL_INTERSECTION_KHR 5314u
#define SPV_EXECUTION_MODEL_ANY_HIT_KHR 5315u
#define SPV_EXECUTION_MODEL_CLOSEST_HIT_KHR 5316u
#define SPV_EXECUTION_MODEL_MISS_KHR 5317u
#define SPV_EXECUTION_MODEL_CALLABLE_KHR 5318u
#define SPV_EXECUTION_MODEL_TASK_EXT 5364u
#define SPV_EXECUTION_MODEL_MESH_EXT 5365u
#define SPV_EXECUTION_MODEL_INVALID 0x7FFFFFFF

#define SPV_EXECUTION_MODE_LOCAL_SIZE 17u
#define SPV_EXECUTION_MODE_LOCAL_SIZE_ID 38u

#define SPV_STORAGE_CLASS_UNIFORM_CONSTANT 0u
#define SPV_STORAGE_CLASS_INPUT 1u
#define SPV_STORAGE_CLASS_UNIFORM 2u
#define SPV_STORAGE_CLASS_OUTPUT 3u
#define SPV_STORAGE_CLASS_PUSH_CONSTANT 9u
#define SPV_STORAGE_CLASS_STORAGE_BUFFER 12u

#define SPV_DECORATION_BLOCK 2u
#define SPV_DECORATION_BUFFER_BLOCK 3u
#define SPV_DECORATION_ARRAY_STRIDE 6u
#define SPV_DECORATION_MATRIX_STRIDE 7u
#define SPV_DECORATION_BUILT_IN 11u
#define SPV_DECORATION_LOCATION 30u
#define SPV_DECORATION_BINDING 33u
#define SPV_DECORATION_DESCRIPTOR_SET 34u
#define SPV_DECORATION_OFFSET 35u

#define SPV_OBJECT_NONE 0
#define SPV_OBJECT_TYPE_VOID 1
#define SPV_OBJECT_TYPE_BOOL 2
#define SPV_OBJECT_TYPE_INT 3
#define SPV_OBJECT_TYPE_FLOAT 4
#define SPV_OBJECT_TYPE_VECTOR 5
#define SPV_OBJECT_TYPE_MATRIX 6
#define SPV_OBJECT_TYPE_IMAGE 7
#define SPV_OBJECT_TYPE_SAMPLER 8
#define SPV_OBJECT_TYPE_SAMPLED_IMAGE 9
#define SPV_OBJECT_TYPE_ACCELERATION_STRUCTURE 10
#define SPV_OBJECT_TYPE_ARRAY 11
#define SPV_OBJECT_TYPE_RUNTIME_ARRAY 12
#define SPV_OBJECT_TYPE_STRUCT 13
#define SPV_OBJECT_TYPE_POINTER 14
#define SPV_OBJECT_CONSTANT 15
#define SPV_OBJECT_VARIABLE 16

typedef struct SpvStructMember {
    uint32_t typeId;       // SSA ID of the member's type
    uint32_t byteOffset;   // Byte offset from the start of the parent struct
    uint32_t matrixStride; // Byte stride per matrix column/row (0 if not a matrix)
    PalBool hasByteOffset; // True if OpMemberDecorate Offset was present
} SpvStructMember;

typedef struct SpvObject {
    SpvObjectKind kind;

    uint32_t descriptorSet;
    uint32_t binding;
    uint32_t location;
    uint32_t arrayStride;

    PalBool hasDescriptorSet;
    PalBool hasBinding;
    PalBool hasLocation;
    PalBool isUniformBlock;
    PalBool isStorageBufferBlock;
    PalBool isBuiltIn;

    union {
        struct {
            uint32_t bitWidth;
            uint32_t isSigned;
        } scalar;

        struct {
            uint32_t componentTypeId;
            uint32_t componentCount;
        } vector;

        struct {
            uint32_t columnTypeId;
            uint32_t columnCount;
        } matrix;

        struct {
            uint32_t sampledMode; // 1 = sampled image, 2 = storage image
        } image;

        struct {
            uint32_t elementTypeId;
            uint32_t lengthConstantId;
        } array;

        struct {
            uint32_t storageClass;
            uint32_t pointeeTypeId;
        } pointer;

        struct {
            uint64_t value;
        } constant;

        struct {
            uint32_t pointerTypeId;
            uint32_t storageClass;
        } variable;

        struct {
            SpvStructMember* members;
            uint32_t memberCount;
        } structure;
    } as;
} SpvObject;

typedef struct SpvParsedModule {
    SpvObject* objects;
    uint32_t objectBound;
    uint32_t spvVersion;
    uint32_t targetEntryId;
    const uint32_t* entryInterfaceIds;
    uint32_t entryInterfaceCount;
    uint32_t localSize[3];
} SpvParsedModule;

static size_t boundedStrlen(
    const char* str,
    size_t maxBytes)
{
    const char* end = (const char*)memchr(str, '\0', maxBytes);
    return end ? (size_t)(end - str) : maxBytes;
}

static SpvExecutionModel shaderStageToExecutionModel(PalShaderStage stage)
{
    switch (stage) {
    case PAL_SHADER_STAGE_VERTEX:
        return SPV_EXECUTION_MODEL_VERTEX;

    case PAL_SHADER_STAGE_FRAGMENT:
        return SPV_EXECUTION_MODEL_FRAGMENT;

    case PAL_SHADER_STAGE_COMPUTE:
        return SPV_EXECUTION_MODEL_GL_COMPUTE;

    case PAL_SHADER_STAGE_GEOMETRY:
        return SPV_EXECUTION_MODEL_GEOMETRY;

    case PAL_SHADER_STAGE_MESH:
        return SPV_EXECUTION_MODEL_MESH_EXT;

    case PAL_SHADER_STAGE_TASK:
        return SPV_EXECUTION_MODEL_TASK_EXT;

    case PAL_SHADER_STAGE_TESSELLATION_CONTROL:
        return SPV_EXECUTION_MODEL_TESSELLATION_CONTROL;

    case PAL_SHADER_STAGE_TESSELLATION_EVALUATION:
        return SPV_EXECUTION_MODEL_TESSELLATION_EVALUATION;

    case PAL_SHADER_STAGE_RAYGEN:
        return SPV_EXECUTION_MODEL_RAY_GENERATION_KHR;

    case PAL_SHADER_STAGE_CLOSEST_HIT:
        return SPV_EXECUTION_MODEL_CLOSEST_HIT_KHR;

    case PAL_SHADER_STAGE_ANY_HIT:
        return SPV_EXECUTION_MODEL_ANY_HIT_KHR;

    case PAL_SHADER_STAGE_MISS:
        return SPV_EXECUTION_MODEL_MISS_KHR;

    case PAL_SHADER_STAGE_INTERSECTION:
        return SPV_EXECUTION_MODEL_INTERSECTION_KHR;

    case PAL_SHADER_STAGE_CALLABLE:
        return SPV_EXECUTION_MODEL_CALLABLE_KHR;

    default:
        return SPV_EXECUTION_MODEL_INVALID;
    }
}

static PalVertexType getVariableVertexType(
    const SpvObject* objects,
    uint32_t bound,
    uint32_t typeId)
{
    if (typeId == 0 || typeId >= bound) {
        return PAL_VERTEX_TYPE_UNDEFINED;
    }

    const SpvObject* typeObj = &objects[typeId];
    uint32_t componentCount = 1;

    if (typeObj->kind == SPV_OBJECT_TYPE_VECTOR) {
        componentCount = typeObj->as.vector.componentCount;
        if (typeObj->as.vector.componentTypeId >= bound) {
            return PAL_VERTEX_TYPE_UNDEFINED;
        }
        typeObj = &objects[typeObj->as.vector.componentTypeId];
    }

    if (typeObj->kind == SPV_OBJECT_TYPE_INT && typeObj->as.scalar.bitWidth == 32) {
        if (typeObj->as.scalar.isSigned) {
            switch (componentCount) {
            case 1:
                return PAL_VERTEX_TYPE_INT32;
            case 2:
                return PAL_VERTEX_TYPE_INT32_2;
            case 3:
                return PAL_VERTEX_TYPE_INT32_3;
            case 4:
                return PAL_VERTEX_TYPE_INT32_4;
            }

        } else {
            switch (componentCount) {
            case 1:
                return PAL_VERTEX_TYPE_UINT32;
            case 2:
                return PAL_VERTEX_TYPE_UINT32_2;
            case 3:
                return PAL_VERTEX_TYPE_UINT32_3;
            case 4:
                return PAL_VERTEX_TYPE_UINT32_4;
            }
        }

    } else if (typeObj->kind == SPV_OBJECT_TYPE_FLOAT) {
        if (typeObj->as.scalar.bitWidth == 32) {
            switch (componentCount) {
            case 1:
                return PAL_VERTEX_TYPE_FLOAT;
            case 2:
                return PAL_VERTEX_TYPE_FLOAT2;
            case 3:
                return PAL_VERTEX_TYPE_FLOAT3;
            case 4:
                return PAL_VERTEX_TYPE_FLOAT4;
            }

        } else if (typeObj->as.scalar.bitWidth == 16) {
            if (componentCount == 2) {
                return PAL_VERTEX_TYPE_HALF_FLOAT16_2;
            }

            if (componentCount == 4) {
                return PAL_VERTEX_TYPE_HALF_FLOAT16_4;
            }
        }
    }

    return PAL_VERTEX_TYPE_UNDEFINED;
}

static PalBool resizeStructMemberArray(
    SpvObject* structObj,
    uint32_t requiredMemberCount)
{
    if (structObj->kind != SPV_OBJECT_NONE && structObj->kind != SPV_OBJECT_TYPE_STRUCT) {
        return PAL_FALSE;
    }

    structObj->kind = SPV_OBJECT_TYPE_STRUCT;
    uint32_t currentCount = structObj->as.structure.memberCount;
    if (requiredMemberCount <= currentCount) {
        return PAL_TRUE;
    }

    size_t newSize = sizeof(SpvStructMember) * requiredMemberCount;
    SpvStructMember* resized = (SpvStructMember*)palAllocate(g_Allocator, newSize, 0);
    if (!resized) {
        return PAL_FALSE;
    }
    memset(resized, 0, newSize);

    if (structObj->as.structure.members && currentCount > 0) {
        memcpy(resized, structObj->as.structure.members, sizeof(SpvStructMember) * currentCount);
        palFree(g_Allocator, structObj->as.structure.members);
    }

    structObj->as.structure.members = resized;
    structObj->as.structure.memberCount = requiredMemberCount;
    return PAL_TRUE;
}

static uint32_t calculateTypeByteSize(
    const SpvObject* objects,
    uint32_t bound,
    uint32_t typeId,
    uint32_t depth)
{
    if (typeId == 0 || typeId >= bound || depth > 32) {
        return 0;
    }

    const SpvObject* typeObj = &objects[typeId];
    switch (typeObj->kind) {
    case SPV_OBJECT_TYPE_BOOL: {
        return 4;
    }

    case SPV_OBJECT_TYPE_INT:
    case SPV_OBJECT_TYPE_FLOAT: {
        return typeObj->as.scalar.bitWidth / 8;
    }

    case SPV_OBJECT_TYPE_VECTOR: {
        uint32_t tmp = calculateTypeByteSize(objects, bound, typeObj->as.vector.componentTypeId, depth + 1);
        return tmp * typeObj->as.vector.componentCount;
    }

    case SPV_OBJECT_TYPE_MATRIX: {
        uint32_t tmp = calculateTypeByteSize(objects, bound, typeObj->as.matrix.columnTypeId, depth + 1);
        return tmp * typeObj->as.matrix.columnCount;
    }

    case SPV_OBJECT_TYPE_ARRAY: {
        uint32_t lengthId = typeObj->as.array.lengthConstantId;
        uint32_t elementCount = 0;
        if (lengthId < bound && objects[lengthId].kind == SPV_OBJECT_CONSTANT) {
            elementCount = (uint32_t)objects[lengthId].as.constant.value;
        }

        uint32_t elementStride = 0;
        if (typeObj->arrayStride > 0) {
            elementStride = typeObj->arrayStride;
        } else {
            elementStride = calculateTypeByteSize(objects, bound, typeObj->as.array.elementTypeId, depth + 1);
        }

        return elementStride * elementCount;
    }

    case SPV_OBJECT_TYPE_STRUCT: {
        uint32_t maxByteEnd = 0;
        for (uint32_t i = 0; i < typeObj->as.structure.memberCount; ++i) {
            const SpvStructMember* member = &typeObj->as.structure.members[i];
            uint32_t memberSize = 0;

            if (member->matrixStride > 0 && member->typeId < bound &&
                objects[member->typeId].kind == SPV_OBJECT_TYPE_MATRIX) {
                memberSize = member->matrixStride * objects[member->typeId].as.matrix.columnCount;
            } else {
                memberSize = calculateTypeByteSize(objects, bound, member->typeId, depth + 1);
            }

            uint32_t memberEnd = member->byteOffset + memberSize;
            if (memberEnd > maxByteEnd) {
                maxByteEnd = memberEnd;
            }
        }
        return maxByteEnd;
    }

    default:
        return 0;
    }
}

static PalBool isVariableUsedByEntryPoint(
    uint32_t variableId,
    const uint32_t* interfaceIds,
    uint32_t interfaceCount)
{
    for (uint32_t i = 0; i < interfaceCount; ++i) {
        if (interfaceIds[i] == variableId) {
            return PAL_TRUE;
        }
    }
    return PAL_FALSE;
}

static void freeObjects(
    SpvObject* objects,
    uint32_t bound)
{
    if (!objects) {
        return;
    }

    for (uint32_t i = 0; i < bound; ++i) {
        if (objects[i].kind == SPV_OBJECT_TYPE_STRUCT) {
            palFree(g_Allocator, objects[i].as.structure.members);
        }
    }
    palFree(g_Allocator, objects);
}

static PalResult parseInstructions(
    const uint32_t* words,
    size_t wordCount,
    const char* entryName,
    SpvExecutionModel targetModel,
    SpvParsedModule* module)
{
    uint32_t bound = module->objectBound;
    SpvObject* objects = module->objects;

    size_t cursor = 5;
    while (cursor < wordCount) {
        uint32_t firstWord = words[cursor];
        uint16_t wordLength = (uint16_t)(firstWord >> 16);
        SpvOp opcode = (SpvOp)(firstWord & 0xFFFFu);

        if (wordLength == 0 || cursor + wordLength > wordCount) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
        }

        if (opcode == SPV_OP_FUNCTION) {
            break;
        }

        const uint32_t* operands = &words[cursor + 1];
        uint16_t operandCount = (uint16_t)(wordLength - 1);

        switch (opcode) {
        case SPV_OP_ENTRY_POINT: {
            if (operandCount >= 3) {
                SpvExecutionModel model = (SpvExecutionModel)operands[0];
                uint32_t entryId = operands[1];
                const char* name = (const char*)&operands[2];
                size_t maxStrBytes = (operandCount - 2) * sizeof(uint32_t);
                size_t nameLength = boundedStrlen(name, maxStrBytes);

                if (nameLength < maxStrBytes && model == targetModel && strcmp(name, entryName) == 0) {
                    module->targetEntryId = entryId;
                    uint32_t nameWordCount = (uint32_t)((nameLength + 4) / 4);
                    if (2 + nameWordCount <= operandCount) {
                        module->entryInterfaceIds = &operands[2 + nameWordCount];
                        module->entryInterfaceCount = operandCount - (2 + nameWordCount);
                    }
                }
            }
            break;
        }

        case SPV_OP_EXECUTION_MODE: {
            if (operandCount >= 5 && operands[0] == module->targetEntryId &&
                (SpvExecutionMode)operands[1] == SPV_EXECUTION_MODE_LOCAL_SIZE) {
                module->localSize[0] = operands[2];
                module->localSize[1] = operands[3];
                module->localSize[2] = operands[4];
            }
            break;
        }

        case SPV_OP_EXECUTION_MODE_ID: {
            if (operandCount >= 5 && operands[0] == module->targetEntryId &&
                (SpvExecutionMode)operands[1] == SPV_EXECUTION_MODE_LOCAL_SIZE_ID) {
                for (int axis = 0; axis < 3; ++axis) {
                    uint32_t constId = operands[2 + axis];
                    if (constId < bound && objects[constId].kind == SPV_OBJECT_CONSTANT) {
                        module->localSize[axis] = (uint32_t)objects[constId].as.constant.value;
                    }
                }
            }
            break;
        }

        case SPV_OP_DECORATE: {
            if (operandCount >= 2 && operands[0] < bound) {
                SpvObject* target = &objects[operands[0]];
                SpvDecoration decoration = (SpvDecoration)operands[1];
                if (decoration == SPV_DECORATION_DESCRIPTOR_SET && operandCount >= 3) {
                    target->descriptorSet = operands[2];
                    target->hasDescriptorSet = PAL_TRUE;

                } else if (decoration == SPV_DECORATION_BINDING && operandCount >= 3) {
                    target->binding = operands[2];
                    target->hasBinding = PAL_TRUE;

                } else if (decoration == SPV_DECORATION_LOCATION && operandCount >= 3) {
                    target->location = operands[2];
                    target->hasLocation = PAL_TRUE;

                } else if (decoration == SPV_DECORATION_ARRAY_STRIDE && operandCount >= 3) {
                    target->arrayStride = operands[2];

                } else if (decoration == SPV_DECORATION_BLOCK) {
                    target->isUniformBlock = PAL_TRUE;

                } else if (decoration == SPV_DECORATION_BUFFER_BLOCK) {
                    target->isStorageBufferBlock = PAL_TRUE;

                } else if (decoration == SPV_DECORATION_BUILT_IN) {
                    target->isBuiltIn = PAL_TRUE;
                }
            }
            break;
        }

        case SPV_OP_MEMBER_DECORATE: {
            if (operandCount >= 3 && operands[0] < bound) {
                SpvObject* structObj = &objects[operands[0]];
                uint32_t memberIndex = operands[1];
                SpvDecoration decoration = (SpvDecoration)operands[2];
                if (!resizeStructMemberArray(structObj, memberIndex + 1)) {
                    return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
                }

                SpvStructMember* member = &structObj->as.structure.members[memberIndex];
                if (decoration == SPV_DECORATION_OFFSET && operandCount >= 4) {
                    member->byteOffset = operands[3];
                    member->hasByteOffset = PAL_TRUE;
                } else if (decoration == SPV_DECORATION_MATRIX_STRIDE && operandCount >= 4) {
                    member->matrixStride = operands[3];
                }
            }
            break;
        }

        case SPV_OP_TYPE_VOID: {
            if (operandCount >= 1 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_VOID;
            }
            break;
        }

        case SPV_OP_TYPE_BOOL: {
            if (operandCount >= 1 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_BOOL;
            }
            break;
        }

        case SPV_OP_TYPE_INT: {
            if (operandCount >= 3 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_INT;
                objects[operands[0]].as.scalar.bitWidth = operands[1];
                objects[operands[0]].as.scalar.isSigned = operands[2];
            }
            break;
        }

        case SPV_OP_TYPE_FLOAT: {
            if (operandCount >= 2 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_FLOAT;
                objects[operands[0]].as.scalar.bitWidth = operands[1];
            }
            break;
        }

        case SPV_OP_TYPE_VECTOR: {
            if (operandCount >= 3 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_VECTOR;
                objects[operands[0]].as.vector.componentTypeId = operands[1];
                objects[operands[0]].as.vector.componentCount = operands[2];
            }
            break;
        }

        case SPV_OP_TYPE_MATRIX: {
            if (operandCount >= 3 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_MATRIX;
                objects[operands[0]].as.matrix.columnTypeId = operands[1];
                objects[operands[0]].as.matrix.columnCount = operands[2];
            }
            break;
        }

        case SPV_OP_TYPE_IMAGE: {
            if (operandCount >= 8 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_IMAGE;
                objects[operands[0]].as.image.sampledMode = operands[6];
            }
            break;
        }

        case SPV_OP_TYPE_SAMPLER: {
            if (operandCount >= 1 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_SAMPLER;
            }
            break;
        }

        case SPV_OP_TYPE_SAMPLED_IMAGE: {
            if (operandCount >= 2 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_SAMPLED_IMAGE;
            }
            break;
        }

        case SPV_OP_TYPE_ACCELERATION_STRUCTURE_KHR: {
            if (operandCount >= 1 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_ACCELERATION_STRUCTURE;
            }
            break;
        }

        case SPV_OP_TYPE_ARRAY: {
            if (operandCount >= 3 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_ARRAY;
                objects[operands[0]].as.array.elementTypeId = operands[1];
                objects[operands[0]].as.array.lengthConstantId = operands[2];
            }
            break;
        }

        case SPV_OP_TYPE_RUNTIME_ARRAY: {
            if (operandCount >= 2 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_RUNTIME_ARRAY;
                objects[operands[0]].as.array.elementTypeId = operands[1];
            }
            break;
        }

        case SPV_OP_TYPE_STRUCT: {
            if (operandCount >= 1 && operands[0] < bound) {
                uint32_t memberCount = operandCount - 1;
                if (!resizeStructMemberArray(&objects[operands[0]], memberCount)) {
                    return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
                }

                for (uint32_t m = 0; m < memberCount; ++m) {
                    objects[operands[0]].as.structure.members[m].typeId = operands[1 + m];
                }
            }
            break;
        }

        case SPV_OP_TYPE_POINTER: {
            if (operandCount >= 3 && operands[0] < bound) {
                objects[operands[0]].kind = SPV_OBJECT_TYPE_POINTER;
                objects[operands[0]].as.pointer.storageClass = operands[1];
                objects[operands[0]].as.pointer.pointeeTypeId = operands[2];
            }
            break;
        }

        case SPV_OP_CONSTANT:
        case SPV_OP_SPEC_CONSTANT: {
            if (operandCount >= 3 && operands[1] < bound) {
                uint64_t value = operands[2];
                if (operandCount >= 4) {
                    value |= ((uint64_t)operands[3] << 32);
                }

                objects[operands[1]].kind = SPV_OBJECT_CONSTANT;
                objects[operands[1]].as.constant.value = value;
            }
            break;
        }

        case SPV_OP_VARIABLE: {
            if (operandCount >= 3 && operands[1] < bound) {
                objects[operands[1]].kind = SPV_OBJECT_VARIABLE;
                objects[operands[1]].as.variable.pointerTypeId = operands[0];
                objects[operands[1]].as.variable.storageClass = operands[2];
            }
            break;
        }

        default:
            break;
        }

        cursor += wordLength;
    }

    if (module->targetEntryId == 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    return PAL_RESULT_SUCCESS;
}

static void reflectPushConstantBlock(
    const SpvParsedModule* module,
    uint32_t blockTypeId,
    uint32_t* outOffset,
    uint32_t* outSize)
{
    uint32_t totalSize = calculateTypeByteSize(module->objects, module->objectBound, blockTypeId, 0);
    uint32_t minOffset = totalSize;

    if (blockTypeId < module->objectBound && module->objects[blockTypeId].kind == SPV_OBJECT_TYPE_STRUCT) {
        const SpvObject* structObj = &module->objects[blockTypeId];

        for (uint32_t m = 0; m < structObj->as.structure.memberCount; ++m) {
            if (structObj->as.structure.members[m].hasByteOffset &&
                structObj->as.structure.members[m].byteOffset < minOffset) {
                minOffset = structObj->as.structure.members[m].byteOffset;
            }
        }

        if (structObj->as.structure.memberCount == 0) {
            minOffset = 0;
        }

    } else {
        minOffset = 0;
    }

    *outOffset = minOffset;
    *outSize = (totalSize >= minOffset) ? (totalSize - minOffset) : totalSize;
}

static PalResult reflectDescriptorBinding(
    const SpvParsedModule* module,
    const SpvObject* variableObj,
    uint32_t baseTypeId,
    PalShaderBindingInfo* outBinding,
    PalBool* outValid)
{
    *outValid = PAL_FALSE;
    const SpvObject* objects = module->objects;
    uint32_t bound = module->objectBound;

    uint32_t descriptorCount = 1;
    uint32_t resourceTypeId = baseTypeId;

    if (resourceTypeId < bound && objects[resourceTypeId].kind == SPV_OBJECT_TYPE_ARRAY) {
        uint32_t lengthId = objects[resourceTypeId].as.array.lengthConstantId;
        descriptorCount = (lengthId < bound && objects[lengthId].kind == SPV_OBJECT_CONSTANT)
                              ? (uint32_t)objects[lengthId].as.constant.value
                              : 1;
        resourceTypeId = objects[resourceTypeId].as.array.elementTypeId;

    } else if (resourceTypeId < bound && objects[resourceTypeId].kind == SPV_OBJECT_TYPE_RUNTIME_ARRAY) {
        descriptorCount = 0; // Unbounded runtime array
        resourceTypeId = objects[resourceTypeId].as.array.elementTypeId;
    }

    if (resourceTypeId == 0 || resourceTypeId >= bound) {
        return PAL_RESULT_SUCCESS;
    }

    const SpvObject* resourceObj = &objects[resourceTypeId];
    uint32_t storageClass = variableObj->as.variable.storageClass;

    PalShaderBindingInfo bindingInfo = {
        .set = variableObj->hasDescriptorSet ? variableObj->descriptorSet : 0,
        .binding = variableObj->binding,
        .descriptorCount = descriptorCount,
        .blockSize = 0,
    };

    if (storageClass == SPV_STORAGE_CLASS_UNIFORM_CONSTANT) {
        if (resourceObj->kind == SPV_OBJECT_TYPE_SAMPLER) {
            bindingInfo.type = PAL_DESCRIPTOR_TYPE_SAMPLER;

        } else if (resourceObj->kind == SPV_OBJECT_TYPE_IMAGE) {
            bindingInfo.type = (resourceObj->as.image.sampledMode == 2) ? PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE
                                                                        : PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE;

        } else if (resourceObj->kind == SPV_OBJECT_TYPE_ACCELERATION_STRUCTURE) {
            bindingInfo.type = PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE;

        } else if (resourceObj->kind == SPV_OBJECT_TYPE_SAMPLED_IMAGE) {
            return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_NONE, 0);

        } else {
            return PAL_RESULT_SUCCESS;
        }

    } else if (storageClass == SPV_STORAGE_CLASS_STORAGE_BUFFER || resourceObj->isStorageBufferBlock) {
        bindingInfo.type = PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        bindingInfo.blockSize = calculateTypeByteSize(objects, bound, resourceTypeId, 0);

    } else if (storageClass == SPV_STORAGE_CLASS_UNIFORM && resourceObj->isUniformBlock) {
        bindingInfo.type = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        bindingInfo.blockSize = calculateTypeByteSize(objects, bound, resourceTypeId, 0);

    } else {
        return PAL_RESULT_SUCCESS;
    }

    *outBinding = bindingInfo;
    *outValid = PAL_TRUE;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL reflectShaderSpirv(
    const void* code,
    uint64_t codeSize,
    const char* entryName,
    PalShaderStage stage,
    PalShaderReflectionInfo* info)
{
    if ((codeSize % 4) != 0) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    uint32_t* alignedCopy = NULL;
    const uint32_t* words = (const uint32_t*)code;
    if (((uintptr_t)code % 4) != 0) {
        alignedCopy = (uint32_t*)palAllocate(g_Allocator, (size_t)codeSize, 4);
        if (!alignedCopy) {
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
        }

        memcpy(alignedCopy, code, (size_t)codeSize);
        words = alignedCopy;
    }

    SpvExecutionModel targetModel = shaderStageToExecutionModel(stage);
    uint32_t bound = words[3];
    if (bound == 0 || targetModel == SPV_EXECUTION_MODEL_INVALID) {
        palFree(g_Allocator, alignedCopy);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_NONE, 0);
    }

    size_t objectsByteSize = sizeof(SpvObject) * bound;
    SpvObject* objects = (SpvObject*)palAllocate(g_Allocator, objectsByteSize, 0);
    if (!objects) {
        palFree(g_Allocator, alignedCopy);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_NONE, 0);
    }
    memset(objects, 0, objectsByteSize);

    SpvParsedModule module = {
        .objects = objects,
        .objectBound = bound,
        .spvVersion = words[1],
    };

    PalResult parseResult = parseInstructions(words, (size_t)(codeSize / 4), entryName, targetModel, &module);
    if (parseResult != PAL_RESULT_SUCCESS) {
        freeObjects(objects, bound);
        palFree(g_Allocator, alignedCopy);
        return parseResult;
    }

    uint32_t bindingCount = 0;
    uint32_t inputCount = 0;
    uint32_t outputCount = 0;
    uint32_t pushConstantOffset = 0;
    uint32_t pushConstantSize = 0;
    PalBool isSpirv14OrNewer = (module.spvVersion >= 0x00010400u);

    for (uint32_t id = 1; id < bound; ++id) {
        const SpvObject* variableObj = &objects[id];
        if (variableObj->kind != SPV_OBJECT_VARIABLE) {
            continue;
        }

        uint32_t ptrId = variableObj->as.variable.pointerTypeId;
        if (ptrId == 0 || ptrId >= bound || objects[ptrId].kind != SPV_OBJECT_TYPE_POINTER) {
            continue;
        }

        uint32_t baseTypeId = objects[ptrId].as.pointer.pointeeTypeId;
        uint32_t storageClass = variableObj->as.variable.storageClass;

        if (storageClass == SPV_STORAGE_CLASS_INPUT || storageClass == SPV_STORAGE_CLASS_OUTPUT) {
            if (variableObj->isBuiltIn || !variableObj->hasLocation) {
                continue;
            }

            if (!isVariableUsedByEntryPoint(id, module.entryInterfaceIds, module.entryInterfaceCount)) {
                continue;
            }

            PalShaderVariable variableInfo = {
                .location = variableObj->location,
                .type = getVariableVertexType(objects, bound, baseTypeId),
            };

            if (storageClass == SPV_STORAGE_CLASS_INPUT) {
                if (info->inputs && inputCount < info->inputCount) {
                    info->inputs[inputCount] = variableInfo;
                }
                inputCount++;

            } else {
                if (info->outputs && outputCount < info->outputCount) {
                    info->outputs[outputCount] = variableInfo;
                }
                outputCount++;
            }

        } else if (storageClass == SPV_STORAGE_CLASS_PUSH_CONSTANT) {
            if (isSpirv14OrNewer &&
                !isVariableUsedByEntryPoint(id, module.entryInterfaceIds, module.entryInterfaceCount)) {
                continue;
            }
            reflectPushConstantBlock(&module, baseTypeId, &pushConstantOffset, &pushConstantSize);

        } else if (storageClass == SPV_STORAGE_CLASS_UNIFORM_CONSTANT || storageClass == SPV_STORAGE_CLASS_UNIFORM ||
                   storageClass == SPV_STORAGE_CLASS_STORAGE_BUFFER) {
            if (!variableObj->hasBinding) {
                continue;
            }

            if (isSpirv14OrNewer &&
                !isVariableUsedByEntryPoint(id, module.entryInterfaceIds, module.entryInterfaceCount)) {
                continue;
            }

            PalShaderBindingInfo bindingInfo = {0};
            PalBool isValidBinding = PAL_FALSE;
            PalResult res = reflectDescriptorBinding(&module, variableObj, baseTypeId, &bindingInfo, &isValidBinding);
            if (res != PAL_RESULT_SUCCESS) {
                freeObjects(objects, bound);
                palFree(g_Allocator, alignedCopy);
                return res;
            }

            if (isValidBinding) {
                if (info->bindings && bindingCount < info->bindingCount) {
                    info->bindings[bindingCount] = bindingInfo;
                }
                bindingCount++;
            }
        }
    }

    info->bindingCount = bindingCount;
    info->inputCount = inputCount;
    info->outputCount = outputCount;
    info->pushConstantOffset = pushConstantOffset;
    info->pushConstantSize = pushConstantSize;
    info->localSize[0] = module.localSize[0];
    info->localSize[1] = module.localSize[1];
    info->localSize[2] = module.localSize[2];

    freeObjects(objects, bound);
    palFree(g_Allocator, alignedCopy);
    return PAL_RESULT_SUCCESS;
}