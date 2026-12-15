#include "pal2/core/log.h"
#include "pal2/system/cpu.h"
#include <stdio.h>
#include <string.h>

typedef struct AllocatorContext {
    uint32_t allocations;
    uint32_t deallocations;
} AllocatorContext;

static void* PAL_CALL customAllocate(
    void* userData,
    size_t size,
    size_t alignment)
{
    void* ptr = palAllocate(nullptr, size, alignment);
    if (ptr) {
        AllocatorContext* ctx = userData;
        ctx->allocations++;
    }
    return ptr;
}

static void PAL_CALL customFree(
    void* userData,
    void* ptr)
{
    if (!ptr) {
        return;
    }

    palFree(nullptr, ptr);
    AllocatorContext* ctx = userData;
    ctx->deallocations++;
}

static const char* cpuArchToString(PalCpuArch arch)
{
    switch (arch) {
    case PAL_CPU_ARCH_UNKNOWN:
        return "Unknown";

    case PAL_CPU_ARCH_X86:
        return "X86";

    case PAL_CPU_ARCH_X86_64:
        return "X64";

    case PAL_CPU_ARCH_ARM:
        return "Arm";

    case PAL_CPU_ARCH_ARM64:
        return "Arm64";
    }

    return "Unknown";
}

static void appendFeature(
    char* dst,
    size_t dstSize,
    const char* name)
{
    size_t len = strlen(dst);
    if (len >= dstSize - 1) {
        return;
    }

    if (len > 0) {
        snprintf(dst + len, dstSize - len, " | %s", name);
    } else {
        snprintf(dst, dstSize, "%s", name);
    }
}

static PalBool testNullAndAllocator(void)
{
    /* verify nullptr info does not crash */
    palGetCPUInfo(nullptr, nullptr);

    /* verify custom allocator does not leak any temporary OS query buffers */
    AllocatorContext allocContext = {0};
    PalAllocator allocator = {0};
    allocator.allocate = customAllocate;
    allocator.free = customFree;
    allocator.userData = &allocContext;

    PalCPUInfo info = {0};
    palGetCPUInfo(&allocator, &info);

    if (allocContext.allocations != allocContext.deallocations) {
        palLog(nullptr, "Custom allocator leaked memory in palGetCPUInfo");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testInspectCPUInfo(void)
{
    PalCPUInfo info;
    memset(&info, 0xFF, sizeof(PalCPUInfo));

    palGetCPUInfo(nullptr, &info);

    /* log human-readable specs first so maintainers can visually verify even on failure */
    palLog(nullptr, "Cpu: %s", info.model);
    palLog(nullptr, " Vendor: %s", info.vendor);
    palLog(nullptr, " Architecture: %s", cpuArchToString(info.architecture));
    palLog(nullptr, " Number Of Cores: %u", info.numCores);
    palLog(nullptr, " Number Of Processors: %u", info.numLogicalProcessors);
    palLog(nullptr, " L1 Cache KB: %u", info.cacheL1);
    palLog(nullptr, " L2 Cache KB: %u", info.cacheL2);
    palLog(nullptr, " L3 Cache KB: %u", info.cacheL3);

    char instructionSets[256] = {0};
    if (info.features & PAL_CPU_FEATURE_SSE) {
        appendFeature(instructionSets, sizeof(instructionSets), "SSE");
    }

    if (info.features & PAL_CPU_FEATURE_SSE2) {
        appendFeature(instructionSets, sizeof(instructionSets), "SSE2");
    }

    if (info.features & PAL_CPU_FEATURE_SSE3) {
        appendFeature(instructionSets, sizeof(instructionSets), "SSE3");
    }

    if (info.features & PAL_CPU_FEATURE_SSSE3) {
        appendFeature(instructionSets, sizeof(instructionSets), "SSSE3");
    }

    if (info.features & PAL_CPU_FEATURE_SSE41) {
        appendFeature(instructionSets, sizeof(instructionSets), "SSE4.1");
    }

    if (info.features & PAL_CPU_FEATURE_SSE42) {
        appendFeature(instructionSets, sizeof(instructionSets), "SSE4.2");
    }

    if (info.features & PAL_CPU_FEATURE_AVX) {
        appendFeature(instructionSets, sizeof(instructionSets), "AVX");
    }

    if (info.features & PAL_CPU_FEATURE_AVX2) {
        appendFeature(instructionSets, sizeof(instructionSets), "AVX2");
    }

    if (info.features & PAL_CPU_FEATURE_AVX512F) {
        appendFeature(instructionSets, sizeof(instructionSets), "AVX-512F");
    }

    if (info.features & PAL_CPU_FEATURE_FMA3) {
        appendFeature(instructionSets, sizeof(instructionSets), "FMA3");
    }

    if (info.features & PAL_CPU_FEATURE_BMI1) {
        appendFeature(instructionSets, sizeof(instructionSets), "BMI1");
    }

    if (info.features & PAL_CPU_FEATURE_BMI2) {
        appendFeature(instructionSets, sizeof(instructionSets), "BMI2");
    }

    palLog(nullptr, " Instruction Sets: %s", instructionSets[0] != '\0' ? instructionSets : "None");

    /* structural sanity assertions after printing so logs remain visible */
    if (info.architecture >= PAL_CPU_ARCH_COUNT) {
        palLog(nullptr, "Invalid CPU architecture value");
        return PAL_FALSE;
    }

    if (info.numCores == 0 || info.numLogicalProcessors == 0) {
        palLog(nullptr, "CPU core or logical processor count is 0");
        return PAL_FALSE;
    }

    if (info.numLogicalProcessors < info.numCores) {
        palLog(nullptr, "Logical processors cannot be fewer than physical cores");
        return PAL_FALSE;
    }

    if (memchr(info.vendor, '\0', sizeof(info.vendor)) == nullptr || info.vendor[0] == '\0') {
        palLog(nullptr, "CPU vendor string is empty or not null-terminated");
        return PAL_FALSE;
    }

    if (memchr(info.model, '\0', sizeof(info.model)) == nullptr || info.model[0] == '\0') {
        palLog(nullptr, "CPU model string is empty or not null-terminated");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running system CPU itest...");

    if (!testNullAndAllocator()) {
        return -1;
    }

    if (!testInspectCPUInfo()) {
        return -1;
    }

    return 0;
}