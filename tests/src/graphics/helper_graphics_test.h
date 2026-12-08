#ifndef PAL_GRAPHICS_TEST_HELPER_H
#define PAL_GRAPHICS_TEST_HELPER_H

#include "pal2/core/library.h"
#include "pal2/graphics/cmd.h"
#include "pal2/graphics/device.h"
#include "pal2/graphics/init.h"
#include "pal2/graphics/memory.h"
#include "pal2/graphics/queue.h"
#include "pal2/graphics/shader.h"
#include "pal2/graphics/sync.h"

typedef struct GraphicsTestCreateInfo {
    PalAdapterFeatures requiredFeatures;
    PalQueueType preferredQueueType;
    PalBool createCommandResources;
    PalBool enableDebugging;
} GraphicsTestCreateInfo;

typedef struct GraphicsTestEnv {
    PalLibrary* customBackendLibrary;
    PalAdapter* adapter;
    PalDevice* device;
    PalQueue* queue;
    PalCommandPool* cmdPool;
    PalCommandBuffer* cmdBuffer;
    PalFence* fence;
    PalBool supported;
} GraphicsTestEnv;

PalBool createGraphicsTestEnv(
    const GraphicsTestCreateInfo* createInfo,
    GraphicsTestEnv* env);

void destroyGraphicsTestEnv(GraphicsTestEnv* env);

PalBool beginOneTimeCommands(GraphicsTestEnv* env);

PalBool submitAndWaitCommands(GraphicsTestEnv* env);

PalBool uploadToTestBuffer(
    PalBuffer* buffer,
    uint64_t offset,
    uint64_t size,
    const void* data);

PalBool createTestBuffer(
    PalDevice* device,
    uint64_t size,
    PalBufferUsages usages,
    PalBufferMemoryUsage memoryUsage,
    const void* initialData,
    PalBuffer** buffer,
    PalDeviceAddress* outAddress);

void* loadTestShaderFile(
    const char* path,
    uint32_t* size);

PalBool createTestShaderFromFile(
    PalDevice* device,
    const char* path,
    const char* entryName,
    PalShaderStage stage,
    PalShader** shader);

#endif // PAL_GRAPHICS_TEST_HELPER_H