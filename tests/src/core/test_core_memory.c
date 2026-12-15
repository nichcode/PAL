#include "pal2/core/log.h"
#include "pal2/core/memory.h"
#include <string.h>

typedef struct AllocatorContext {
    uint32_t allocations;
    uint32_t deallocations;
    PalBool receivedNullFree;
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
    AllocatorContext* context = userData;
    if (!ptr) {
        context->receivedNullFree = PAL_TRUE;
        return;
    }

    palFree(nullptr, ptr);
    context->deallocations++;
}

static PalBool testInvalidInputs(void)
{
    /* non-power-of-two alignments must fail */
    if (palAllocate(nullptr, 64, 3) != nullptr) {
        palLog(nullptr, "Expected nullptr for non-power-of-two alignment (3)");
        return PAL_FALSE;
    }

    if (palAllocate(nullptr, 64, 6) != nullptr) {
        palLog(nullptr, "Expected nullptr for non-power-of-two alignment (6)");
        return PAL_FALSE;
    }

    /* allocator with null function pointers must not crash */
    PalAllocator brokenAllocator = {0};
    if (palAllocate(&brokenAllocator, 64, 8) != nullptr) {
        palLog(nullptr, "Expected nullptr when allocator.allocate is nullptr");
        return PAL_FALSE;
    }

    int dummy = 0;
    palFree(&brokenAllocator, &dummy);

    /* zero-size allocation is implementation-defined, but must not crash */
    void* zeroPtr = palAllocate(nullptr, 0, 0);
    palFree(nullptr, zeroPtr);

    return PAL_TRUE;
}

static PalBool testDefaultAllocator(void)
{
    uint32_t* ptr1 = palAllocate(nullptr, sizeof(uint32_t), 0);
    uint64_t* ptr2 = palAllocate(nullptr, sizeof(uint64_t), 8);

    /* sub-pointer alignments (1, 2) must succeed */
    uint8_t* ptr3 = palAllocate(nullptr, 16, 1);
    uint16_t* ptr4 = palAllocate(nullptr, 16, 2);

    if (!ptr1 || !ptr2 || !ptr3 || !ptr4) {
        palLog(nullptr, "Failed to allocate memory with default allocator");
        palFree(nullptr, ptr1);
        palFree(nullptr, ptr2);
        palFree(nullptr, ptr3);
        palFree(nullptr, ptr4);
        return PAL_FALSE;
    }

    if (((uintptr_t)ptr2 % 8) != 0 || ((uintptr_t)ptr4 % 2) != 0) {
        palLog(nullptr, "Default allocator failed alignment check");
        palFree(nullptr, ptr1);
        palFree(nullptr, ptr2);
        palFree(nullptr, ptr3);
        palFree(nullptr, ptr4);
        return PAL_FALSE;
    }

    *ptr1 = 100000;
    *ptr2 = 500000000;
    *ptr3 = 255;
    *ptr4 = 65535;

    palFree(nullptr, ptr1);
    palFree(nullptr, ptr2);
    palFree(nullptr, ptr3);
    palFree(nullptr, ptr4);

    return PAL_TRUE;
}

static PalBool testOverAlignedAllocation(void)
{
    const size_t alignment = 64;
    const size_t size = 256;
    void* ptr = palAllocate(nullptr, size, alignment);

    if (!ptr) {
        palLog(nullptr, "Failed to allocate 64-byte aligned memory");
        return PAL_FALSE;
    }

    if (((uintptr_t)ptr % alignment) != 0) {
        palLog(nullptr, "Allocated pointer does not meet 64-byte alignment");
        palFree(nullptr, ptr);
        return PAL_FALSE;
    }

    /* verify the full requested byte range is writable */
    memset(ptr, 0xAB, size);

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

    /* palFree must return silently on nullptr without invoking allocator.free */
    palFree(&allocator, nullptr);

    if (context.receivedNullFree) {
        palLog(nullptr, "palFree forwarded nullptr to custom allocator free callback");
        return PAL_FALSE;
    }

    if (context.allocations != 2 || context.deallocations != 2) {
        palLog(nullptr, "Custom allocator counts do not match");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running core memory test...");

    if (!testInvalidInputs()) {
        return -1;
    }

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