#include "helper.h"
#include "pal2/graphics/acceleration_structure.h"
#include <string.h>

static PalBool testBuildSizeQueries(GraphicsTestEnv* env)
{
    PalGeometryDataTriangle triData = {0};
    triData.vertexType = PAL_VERTEX_TYPE_FLOAT3;
    triData.indexType = PAL_INDEX_TYPE_UINT32;
    triData.vertexCount = 3;
    triData.vertexStride = sizeof(float) * 3;

    PalGeometry triGeom = {0};
    triGeom.type = PAL_GEOMETRY_TYPE_TRIANGLE;
    triGeom.flags = PAL_GEOMETRY_FLAG_OPAQUE;
    triGeom.primitiveCount = 1;
    triGeom.data = &triData;

    PalAccelerationStructureBuildInfo blasBuildInfo = {0};
    blasBuildInfo.type = PAL_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
    blasBuildInfo.buildMode = PAL_ACCELERATION_STRUCTURE_BUILD_MODE_BUILD;
    blasBuildInfo.buildHints = PAL_ACCELERATION_STRUCTURE_BUILD_HINT_FAST_TRACE |
                               PAL_ACCELERATION_STRUCTURE_BUILD_HINT_LOW_MEMORY;
    blasBuildInfo.geometries = &triGeom;
    blasBuildInfo.count = 1;

    PalAccelerationStructureBuildSize triSize = {0};
    palGetAccelerationStructureBuildSize(env->device, &blasBuildInfo, &triSize);

    if (triSize.accelerationStructureSize == 0 || triSize.scratchBufferSize == 0) {
        palLog(nullptr, "Invalid build size returned for triangle BLAS");
        return PAL_FALSE;
    }

    PalGeometryDataAABBS aabbData = {0};
    aabbData.stride = sizeof(float) * 6;

    PalGeometry aabbGeom = {0};
    aabbGeom.type = PAL_GEOMETRY_TYPE_AABBS;
    aabbGeom.flags = PAL_GEOMETRY_FLAG_NO_DUPLICATE_ANYHIT;
    aabbGeom.primitiveCount = 2;
    aabbGeom.data = &aabbData;

    blasBuildInfo.geometries = &aabbGeom;
    blasBuildInfo.buildHints = PAL_ACCELERATION_STRUCTURE_BUILD_HINT_FAST_BUILD;

    PalAccelerationStructureBuildSize aabbSize = {0};
    palGetAccelerationStructureBuildSize(env->device, &blasBuildInfo, &aabbSize);

    if (aabbSize.accelerationStructureSize == 0 || aabbSize.scratchBufferSize == 0) {
        palLog(nullptr, "Invalid build size returned for AABB BLAS");
        return PAL_FALSE;
    }

    PalAccelerationStructureBuildInfo tlasBuildInfo = {0};
    tlasBuildInfo.type = PAL_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
    tlasBuildInfo.buildMode = PAL_ACCELERATION_STRUCTURE_BUILD_MODE_BUILD;
    tlasBuildInfo.buildHints = PAL_ACCELERATION_STRUCTURE_BUILD_HINT_FAST_TRACE;
    tlasBuildInfo.count = 4;

    PalAccelerationStructureBuildSize tlasSize = {0};
    palGetAccelerationStructureBuildSize(env->device, &tlasBuildInfo, &tlasSize);

    if (tlasSize.accelerationStructureSize == 0 || tlasSize.scratchBufferSize == 0 ||
        tlasSize.updateScratchBufferSize == 0) {
        palLog(nullptr, "Invalid build size returned for TLAS");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testInstanceStaging(GraphicsTestEnv* env)
{
    size_t zeroSize = 0;
    palComputeInstanceStagingSize(env->device, 0, &zeroSize);

    const uint32_t instanceCount = 2;
    size_t stagingSize = 0;
    palComputeInstanceStagingSize(env->device, instanceCount, &stagingSize);

    if (stagingSize == 0) {
        palLog(nullptr, "palComputeInstanceStagingSize returned 0 for 2 instances");
        return PAL_FALSE;
    }

    PalBuffer* stagingBuffer = nullptr;
    if (!createTestBuffer(
            env->device,
            stagingSize,
            PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_READ_ONLY_INPUT | PAL_BUFFER_USAGE_DEVICE_ADDRESS,
            PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD,
            nullptr,
            &stagingBuffer,
            nullptr)) {
        return PAL_FALSE;
    }

    void* mapped = nullptr;
    PalResult result = palMapBuffer(stagingBuffer, 0, stagingSize, &mapped);
    if (result != PAL_RESULT_SUCCESS || !mapped) {
        logResultError("Failed to map instance staging buffer", result);
        palDestroyBuffer(stagingBuffer);
        return PAL_FALSE;
    }

    memset(mapped, 0xCD, stagingSize);

    PalAccelerationStructureInstance instances[2] = {0};
    instances[0].blas = nullptr;
    instances[0].flags = PAL_ACCELERATION_STRUCTURE_INSTANCE_FLAG_TRIANGLE_FACING_CULL_DISABLE;
    instances[0].mask = 0xFF;
    instances[0].instanceId = 1;
    instances[0].hitGroupOffset = 0;
    instances[0].transform[0] = 1.0f;
    instances[0].transform[5] = 1.0f;
    instances[0].transform[10] = 1.0f;

    instances[1].blas = nullptr;
    instances[1].flags = PAL_ACCELERATION_STRUCTURE_INSTANCE_FLAG_FORCE_OPAQUE |
                         PAL_ACCELERATION_STRUCTURE_INSTANCE_FLAG_TRIANGLE_FRONT_COUNTERCLOCKWISE;

    instances[1].mask = 0x0F;
    instances[1].instanceId = 2;
    instances[1].hitGroupOffset = 1;
    instances[1].transform[0] = 1.0f;
    instances[1].transform[3] = 5.0f;
    instances[1].transform[5] = 1.0f;
    instances[1].transform[10] = 1.0f;

    palWriteInstanceStaging(env->device, instanceCount, instances, mapped);

    palUnmapBuffer(stagingBuffer);
    palDestroyBuffer(stagingBuffer);
    return PAL_TRUE;
}

static PalBool testCreateAndDestroyAS(GraphicsTestEnv* env)
{
    PalBuffer* storageBuffer = nullptr;
    if (!createTestBuffer(
            env->device,
            65536,
            PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE | PAL_BUFFER_USAGE_DEVICE_ADDRESS,
            PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY,
            nullptr,
            &storageBuffer,
            nullptr)) {
        return PAL_FALSE;
    }

    PalAccelerationStructureCreateInfo blasCreateInfo = {0};
    blasCreateInfo.buffer = storageBuffer;
    blasCreateInfo.offset = 0;
    blasCreateInfo.size = 16384;
    blasCreateInfo.type = PAL_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
    blasCreateInfo.reserved = 0;

    PalAccelerationStructure* blas = nullptr;
    PalResult result = palCreateAccelerationstructure(env->device, &blasCreateInfo, &blas);
    if (result != PAL_RESULT_SUCCESS || !blas) {
        logResultError("Failed to create BLAS", result);
        palDestroyBuffer(storageBuffer);
        return PAL_FALSE;
    }

    PalAccelerationStructureCreateInfo tlasCreateInfo = {0};
    tlasCreateInfo.buffer = storageBuffer;
    tlasCreateInfo.offset = 32768;
    tlasCreateInfo.size = 16384;
    tlasCreateInfo.type = PAL_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
    tlasCreateInfo.reserved = 0;

    PalAccelerationStructure* tlas = nullptr;
    result = palCreateAccelerationstructure(env->device, &tlasCreateInfo, &tlas);
    if (result != PAL_RESULT_SUCCESS || !tlas) {
        logResultError("Failed to create TLAS", result);
        palDestroyAccelerationStructure(blas);
        palDestroyBuffer(storageBuffer);
        return PAL_FALSE;
    }

    palDestroyAccelerationStructure(tlas);
    palDestroyAccelerationStructure(blas);
    palDestroyAccelerationStructure(nullptr);
    palDestroyBuffer(storageBuffer);

    return PAL_TRUE;
}

static PalBool testBuildAndUpdateExecution(GraphicsTestEnv* env)
{
    PalBool passed = PAL_FALSE;
    PalBuffer* vertexBuffer = nullptr;
    PalBuffer* indexBuffer = nullptr;
    PalBuffer* blasBuffer = nullptr;
    PalBuffer* blasScratchBuffer = nullptr;
    PalBuffer* instanceBuffer = nullptr;
    PalBuffer* tlasBuffer = nullptr;
    PalBuffer* tlasScratchBuffer = nullptr;
    PalAccelerationStructure* blas = nullptr;
    PalAccelerationStructure* tlas = nullptr;

    const float vertices[9] = {
        0.0f,
        0.5f,
        0.0f,
        -0.5f,
        -0.5f,
        0.0f,
        0.5f,
        -0.5f,
        0.0f,
    };

    const uint32_t indices[3] = {
        0,
        1,
        2,
    };

    PalDeviceAddress vertexAddr = 0;
    PalDeviceAddress indexAddr = 0;

    const PalBufferUsages inputUsages = PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_READ_ONLY_INPUT |
                                        PAL_BUFFER_USAGE_DEVICE_ADDRESS;

    if (!createTestBuffer(
            env->device,
            sizeof(vertices),
            inputUsages,
            PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD,
            vertices,
            &vertexBuffer,
            &vertexAddr)) {
        goto cleanup;
    }

    if (!createTestBuffer(
            env->device,
            sizeof(indices),
            inputUsages,
            PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD,
            indices,
            &indexBuffer,
            &indexAddr)) {
        goto cleanup;
    }

    PalGeometryDataTriangle triData = {0};
    triData.vertexBufferAddress = vertexAddr;
    triData.indexBufferAddress = indexAddr;
    triData.transformBufferAddress = 0;
    triData.vertexType = PAL_VERTEX_TYPE_FLOAT3;
    triData.indexType = PAL_INDEX_TYPE_UINT32;
    triData.vertexCount = 3;
    triData.vertexStride = sizeof(float) * 3;

    PalGeometry blasGeom = {0};
    blasGeom.type = PAL_GEOMETRY_TYPE_TRIANGLE;
    blasGeom.flags = PAL_GEOMETRY_FLAG_OPAQUE;
    blasGeom.primitiveCount = 1;
    blasGeom.data = &triData;

    PalAccelerationStructureBuildInfo blasBuildInfo = {0};
    blasBuildInfo.type = PAL_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
    blasBuildInfo.buildMode = PAL_ACCELERATION_STRUCTURE_BUILD_MODE_BUILD;
    blasBuildInfo.buildHints = PAL_ACCELERATION_STRUCTURE_BUILD_HINT_FAST_TRACE;
    blasBuildInfo.geometries = &blasGeom;
    blasBuildInfo.count = 1;

    PalAccelerationStructureBuildSize blasSizes = {0};
    palGetAccelerationStructureBuildSize(env->device, &blasBuildInfo, &blasSizes);

    if (!createTestBuffer(
            env->device,
            blasSizes.accelerationStructureSize,
            PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE | PAL_BUFFER_USAGE_DEVICE_ADDRESS,
            PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY,
            nullptr,
            &blasBuffer,
            nullptr)) {
        goto cleanup;
    }

    PalDeviceAddress blasScratchAddr = 0;
    if (!createTestBuffer(
            env->device,
            blasSizes.scratchBufferSize,
            PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH | PAL_BUFFER_USAGE_DEVICE_ADDRESS,
            PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY,
            nullptr,
            &blasScratchBuffer,
            &blasScratchAddr)) {
        goto cleanup;
    }

    PalAccelerationStructureCreateInfo blasCreateInfo = {0};
    blasCreateInfo.buffer = blasBuffer;
    blasCreateInfo.offset = 0;
    blasCreateInfo.size = blasSizes.accelerationStructureSize;
    blasCreateInfo.type = PAL_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;

    PalResult result = palCreateAccelerationstructure(env->device, &blasCreateInfo, &blas);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create BLAS handle", result);
        goto cleanup;
    }

    blasBuildInfo.dst = blas;
    blasBuildInfo.scratchBufferAddress = blasScratchAddr;

    size_t instanceStagingSize = 0;
    palComputeInstanceStagingSize(env->device, 1, &instanceStagingSize);

    PalDeviceAddress instanceBufferAddr = 0;
    if (!createTestBuffer(
            env->device,
            instanceStagingSize,
            inputUsages,
            PAL_BUFFER_MEMORY_USAGE_AUTO_CPU_UPLOAD,
            nullptr,
            &instanceBuffer,
            &instanceBufferAddr)) {
        goto cleanup;
    }

    void* mappedInstances = nullptr;
    result = palMapBuffer(instanceBuffer, 0, instanceStagingSize, &mappedInstances);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to map TLAS instance buffer", result);
        goto cleanup;
    }

    PalAccelerationStructureInstance instance = {0};
    instance.blas = blas;
    instance.flags = PAL_ACCELERATION_STRUCTURE_INSTANCE_FLAG_TRIANGLE_FACING_CULL_DISABLE;
    instance.mask = 0xFF;
    instance.instanceId = 0;
    instance.hitGroupOffset = 0;
    instance.transform[0] = 1.0f;
    instance.transform[5] = 1.0f;
    instance.transform[10] = 1.0f;

    palWriteInstanceStaging(env->device, 1, &instance, mappedInstances);
    palUnmapBuffer(instanceBuffer);

    PalAccelerationStructureBuildInfo tlasBuildInfo = {0};
    tlasBuildInfo.type = PAL_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
    tlasBuildInfo.buildMode = PAL_ACCELERATION_STRUCTURE_BUILD_MODE_BUILD;
    tlasBuildInfo.buildHints = PAL_ACCELERATION_STRUCTURE_BUILD_HINT_FAST_BUILD;
    tlasBuildInfo.instanceBufferAddress = instanceBufferAddr;
    tlasBuildInfo.count = 1;

    PalAccelerationStructureBuildSize tlasSizes = {0};
    palGetAccelerationStructureBuildSize(env->device, &tlasBuildInfo, &tlasSizes);

    uint64_t tlasScratchSize = tlasSizes.scratchBufferSize;
    if (tlasSizes.updateScratchBufferSize > tlasScratchSize) {
        tlasScratchSize = tlasSizes.updateScratchBufferSize;
    }

    if (!createTestBuffer(
            env->device,
            tlasSizes.accelerationStructureSize,
            PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE | PAL_BUFFER_USAGE_DEVICE_ADDRESS,
            PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY,
            nullptr,
            &tlasBuffer,
            nullptr)) {
        goto cleanup;
    }

    PalDeviceAddress tlasScratchAddr = 0;
    if (!createTestBuffer(
            env->device,
            tlasScratchSize,
            PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE_SCRATCH | PAL_BUFFER_USAGE_DEVICE_ADDRESS,
            PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY,
            nullptr,
            &tlasScratchBuffer,
            &tlasScratchAddr)) {
        goto cleanup;
    }

    PalAccelerationStructureCreateInfo tlasCreateInfo = {0};
    tlasCreateInfo.buffer = tlasBuffer;
    tlasCreateInfo.offset = 0;
    tlasCreateInfo.size = tlasSizes.accelerationStructureSize;
    tlasCreateInfo.type = PAL_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;

    result = palCreateAccelerationstructure(env->device, &tlasCreateInfo, &tlas);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create TLAS handle", result);
        goto cleanup;
    }

    tlasBuildInfo.dst = tlas;
    tlasBuildInfo.scratchBufferAddress = tlasScratchAddr;

    if (!beginOneTimeCommands(env)) {
        goto cleanup;
    }

    palCmdBuildAccelerationStructure(env->cmdBuffer, &blasBuildInfo);

    PalBarrierInfo blasBarrier = {0};
    blasBarrier.oldState = PAL_USAGE_STATE_ACCELERATION_STRUCTURE_WRITE;
    blasBarrier.newState = PAL_USAGE_STATE_ACCELERATION_STRUCTURE_READ;
    blasBarrier.srcStages = PAL_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD;
    blasBarrier.dstStages = PAL_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD;
    palCmdAccelerationStructureBarrier(env->cmdBuffer, blas, &blasBarrier);

    palCmdBuildAccelerationStructure(env->cmdBuffer, &tlasBuildInfo);

    PalBarrierInfo tlasBarrier = {0};
    tlasBarrier.oldState = PAL_USAGE_STATE_ACCELERATION_STRUCTURE_WRITE;
    tlasBarrier.newState = PAL_USAGE_STATE_ACCELERATION_STRUCTURE_WRITE;
    tlasBarrier.srcStages = PAL_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD;
    tlasBarrier.dstStages = PAL_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD;
    palCmdAccelerationStructureBarrier(env->cmdBuffer, tlas, &tlasBarrier);

    tlasBuildInfo.src = tlas;
    tlasBuildInfo.dst = tlas;
    tlasBuildInfo.buildMode = PAL_ACCELERATION_STRUCTURE_BUILD_MODE_UPDATE;
    tlasBuildInfo.buildHints = PAL_ACCELERATION_STRUCTURE_BUILD_HINT_FAST_BUILD |
                               PAL_ACCELERATION_STRUCTURE_BUILD_HINT_ALLOW_UPDATE;

    palCmdBuildAccelerationStructure(env->cmdBuffer, &tlasBuildInfo);

    if (!submitAndWaitCommands(env)) {
        goto cleanup;
    }

    passed = PAL_TRUE;

cleanup:
    if (tlas) {
        palDestroyAccelerationStructure(tlas);
    }

    if (blas) {
        palDestroyAccelerationStructure(blas);
    }

    if (tlasScratchBuffer) {
        palDestroyBuffer(tlasScratchBuffer);
    }

    if (tlasBuffer) {
        palDestroyBuffer(tlasBuffer);
    }

    if (instanceBuffer) {
        palDestroyBuffer(instanceBuffer);
    }

    if (blasScratchBuffer) {
        palDestroyBuffer(blasScratchBuffer);
    }

    if (blasBuffer) {
        palDestroyBuffer(blasBuffer);
    }

    if (indexBuffer) {
        palDestroyBuffer(indexBuffer);
    }

    if (vertexBuffer) {
        palDestroyBuffer(vertexBuffer);
    }

    return passed;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalBuffer* storageBuffer = nullptr;
    if (!createTestBuffer(
            env->device,
            16384,
            PAL_BUFFER_USAGE_ACCELERATION_STRUCTURE | PAL_BUFFER_USAGE_DEVICE_ADDRESS,
            PAL_BUFFER_MEMORY_USAGE_AUTO_GPU_ONLY,
            nullptr,
            &storageBuffer,
            nullptr)) {
        return PAL_FALSE;
    }

    PalAccelerationStructure* as = nullptr;
    PalAccelerationStructureCreateInfo info = {0};
    info.buffer = storageBuffer;
    info.offset = 0;
    info.size = 4096;
    info.type = PAL_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
    info.reserved = 0;

    PalResult result = palCreateAccelerationstructure(nullptr, &info, &as);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device");
        palDestroyBuffer(storageBuffer);
        return PAL_FALSE;
    }

    result = palCreateAccelerationstructure(env->device, nullptr, &as);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info");
        palDestroyBuffer(storageBuffer);
        return PAL_FALSE;
    }

    result = palCreateAccelerationstructure(env->device, &info, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr out pointer");
        palDestroyBuffer(storageBuffer);
        return PAL_FALSE;
    }

    info.buffer = nullptr;
    result = palCreateAccelerationstructure(env->device, &info, &as);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr buffer");
        palDestroyBuffer(storageBuffer);
        return PAL_FALSE;
    }
    info.buffer = storageBuffer;

    info.size = 0;
    result = palCreateAccelerationstructure(env->device, &info, &as);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for zero size");
        palDestroyBuffer(storageBuffer);
        return PAL_FALSE;
    }
    info.size = 4096;

    info.reserved = 1;
    result = palCreateAccelerationstructure(env->device, &info, &as);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for non-zero reserved field");
        palDestroyBuffer(storageBuffer);
        return PAL_FALSE;
    }

    palDestroyBuffer(storageBuffer);
    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running acceleration structure test...");

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = PAL_ADAPTER_FEATURE_RAY_TRACING | PAL_ADAPTER_FEATURE_BUFFER_DEVICE_ADDRESS,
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

    int ret = 0;

    if (!testBuildSizeQueries(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testInstanceStaging(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testCreateAndDestroyAS(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testBuildAndUpdateExecution(&env)) {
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