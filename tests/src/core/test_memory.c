#include "pal2/core/log.h"
#include "pal2/core/memory.h"

typedef struct AllocatorContext {
    uint32_t allocations;
    uint32_t deallocations;
} AllocatorContext;

static void* PAL_CALL allocateFunction(
    void* userData,
    size_t size,
    size_t alignment)
{
    void* block = palAllocate(nullptr, size, alignment);
    if (!block) {
        return nullptr;
    }

    AllocatorContext* context = userData;
    context->allocations++;
    return block;
}

static void PAL_CALL freeFunction(
    void* userData,
    void* ptr)
{
    palFree(nullptr, ptr);

    AllocatorContext* context = userData;
    context->deallocations++;
}

static PalBool testDefaultAllocator(void)
{
    uint32_t* ptr1 = palAllocate(nullptr, sizeof(uint32_t), 0);
    uint64_t* ptr2 = palAllocate(nullptr, sizeof(uint64_t), 8);

    if (!ptr1 || !ptr2) {
        palLog(nullptr, "Failed to allocate memory with default allocator");
        palFree(nullptr, ptr1);
        palFree(nullptr, ptr2);
        return PAL_FALSE;
    }

    if (((uintptr_t)ptr2 % 8) != 0) {
        palLog(nullptr, "Default allocator failed 8-byte alignment");
        palFree(nullptr, ptr1);
        palFree(nullptr, ptr2);
        return PAL_FALSE;
    }

    *ptr1 = 100000;
    *ptr2 = 500000000;

    palFree(nullptr, ptr1);
    palFree(nullptr, ptr2);

    return PAL_TRUE;
}

static PalBool testOverAlignedAllocation(void)
{
    const size_t alignment = 64;
    void* ptr = palAllocate(nullptr, 256, alignment);

    if (!ptr) {
        palLog(nullptr, "Failed to allocate 64-byte aligned memory");
        return PAL_FALSE;
    }

    if (((uintptr_t)ptr % alignment) != 0) {
        palLog(nullptr, "Allocated pointer does not meet 64-byte alignment");
        palFree(nullptr, ptr);
        return PAL_FALSE;
    }

    palFree(nullptr, ptr);
    return PAL_TRUE;
}

static PalBool testNullFree(void)
{
    uint32_t* ptr1 = palAllocate(nullptr, sizeof(uint32_t), 0);
    if (!ptr1) {
        palLog(nullptr, "Failed to allocate memory with default allocator");
        return PAL_FALSE;
    }

    palFree(nullptr, ptr1);
    ptr1 = nullptr;
    palFree(nullptr, ptr1);

    return PAL_TRUE;
}

static PalBool testCustomAllocator(void)
{
    AllocatorContext context = {0};

    PalAllocator allocator = {0};
    allocator.allocate = allocateFunction;
    allocator.free = freeFunction;
    allocator.userData = &context;

    uint32_t* ptr1 = palAllocate(&allocator, sizeof(uint32_t), 0);
    uint64_t* ptr2 = palAllocate(&allocator, sizeof(uint64_t), 8);

    if (!ptr1 || !ptr2) {
        palLog(nullptr, "Failed to allocate memory with custom allocator");
        palFree(&allocator, ptr1);
        palFree(&allocator, ptr2);
        return PAL_FALSE;
    }

    *ptr1 = 100000;
    *ptr2 = 500000000;

    palFree(&allocator, ptr1);
    palFree(&allocator, ptr2);
    palFree(&allocator, nullptr);

    if (context.allocations != 2 || context.deallocations != 2) {
        palLog(nullptr, "Custom allocator counts do not match");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running memory test...");

    if (!testDefaultAllocator()) {
        return -1;
    }

    if (!testOverAlignedAllocation()) {
        return -1;
    }

    if (!testNullFree()) {
        return -1;
    }

    if (!testCustomAllocator()) {
        return -1;
    }

    return 0;
}