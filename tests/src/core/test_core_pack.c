#include "pal2/core/log.h"
#include "pal2/core/pack.h"
#include <float.h>
#include <limits.h>
#include <math.h>
#include <string.h>

static PalBool testPackUint32(void)
{
    uint32_t expectedLow = 0x12345678u;
    uint32_t expectedHigh = 0x9ABCDEF0u;

    uint64_t packed = palPackUint32(expectedLow, expectedHigh);

    uint32_t low = 0;
    uint32_t high = 0;
    palUnpackUint32(packed, &low, &high);

    if (low != expectedLow || high != expectedHigh) {
        palLog(nullptr, "Unpacked uint32 values do not match");
        return PAL_FALSE;
    }

    low = 0;
    high = 0;
    palUnpackUint32(packed, &low, nullptr);
    palUnpackUint32(packed, nullptr, &high);
    palUnpackUint32(packed, nullptr, nullptr);
    if (low != expectedLow || high != expectedHigh) {
        palLog(nullptr, "Partial uint32 unpack failed");
        return PAL_FALSE;
    }

    packed = palPackUint32(0u, UINT32_MAX);
    palUnpackUint32(packed, &low, &high);
    if (low != 0u || high != UINT32_MAX) {
        palLog(nullptr, "Boundary uint32 unpack (0, UINT32_MAX) failed");
        return PAL_FALSE;
    }

    packed = palPackUint32(UINT32_MAX, 0u);
    palUnpackUint32(packed, &low, &high);
    if (low != UINT32_MAX || high != 0u) {
        palLog(nullptr, "Boundary uint32 unpack (UINT32_MAX, 0) failed");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testPackInt32(void)
{
    int32_t expectedLow = -123456;
    int32_t expectedHigh = -987654;

    uint64_t packed = palPackInt32(expectedLow, expectedHigh);

    int32_t low = 0;
    int32_t high = 0;
    palUnpackInt32(packed, &low, &high);

    if (low != expectedLow || high != expectedHigh) {
        palLog(nullptr, "Unpacked int32 values do not match");
        return PAL_FALSE;
    }

    low = 0;
    high = 0;
    palUnpackInt32(packed, &low, nullptr);
    palUnpackInt32(packed, nullptr, &high);
    palUnpackInt32(packed, nullptr, nullptr);
    if (low != expectedLow || high != expectedHigh) {
        palLog(nullptr, "Partial int32 unpack failed");
        return PAL_FALSE;
    }

    packed = palPackInt32(INT32_MIN, INT32_MAX);
    palUnpackInt32(packed, &low, &high);
    if (low != INT32_MIN || high != INT32_MAX) {
        palLog(nullptr, "Boundary int32 unpack (INT32_MIN, INT32_MAX) failed");
        return PAL_FALSE;
    }

    packed = palPackInt32(-1, 0);
    palUnpackInt32(packed, &low, &high);
    if (low != -1 || high != 0) {
        palLog(nullptr, "Sign-extension check (-1, 0) failed");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testPackPointer(void)
{
    int dummy = 42;
    void* expected = &dummy;

    uint64_t packed = palPackPointer(expected);
    void* unpacked = palUnpackPointer(packed);

    if (unpacked != expected) {
        palLog(nullptr, "Unpacked pointer does not match");
        return PAL_FALSE;
    }

    if (palUnpackPointer(palPackPointer(nullptr)) != nullptr) {
        palLog(nullptr, "Unpacked nullptr does not match");
        return PAL_FALSE;
    }

    void* maxPtr = (void*)(uintptr_t)UINTPTR_MAX;
    if (palUnpackPointer(palPackPointer(maxPtr)) != maxPtr) {
        palLog(nullptr, "Unpacked max pointer does not match");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testPackFloat(void)
{
    float expectedLow = -3.14159f;
    float expectedHigh = 2.71828f;

    uint64_t packed = palPackFloat(expectedLow, expectedHigh);

    float low = 0.0f;
    float high = 0.0f;
    palUnpackFloat(packed, &low, &high);

    if (low != expectedLow || high != expectedHigh) {
        palLog(nullptr, "Unpacked float values do not match");
        return PAL_FALSE;
    }

    low = 0.0f;
    high = 0.0f;
    palUnpackFloat(packed, &low, nullptr);
    palUnpackFloat(packed, nullptr, &high);
    palUnpackFloat(packed, nullptr, nullptr);
    if (low != expectedLow || high != expectedHigh) {
        palLog(nullptr, "Partial float unpack failed");
        return PAL_FALSE;
    }

    float negZero = -0.0f;
    float posZero = 0.0f;
    packed = palPackFloat(negZero, posZero);
    palUnpackFloat(packed, &low, &high);
    if (memcmp(&low, &negZero, sizeof(float)) != 0 || memcmp(&high, &posZero, sizeof(float)) != 0) {
        palLog(nullptr, "Float -0.0f / +0.0f sign bit preservation failed");
        return PAL_FALSE;
    }

    packed = palPackFloat(-INFINITY, NAN);
    palUnpackFloat(packed, &low, &high);
    if (!isinf(low) || low > 0.0f || !isnan(high)) {
        palLog(nullptr, "Float INFINITY / NAN unpack failed");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running core pack test...");

    if (!testPackUint32()) {
        return -1;
    }

    if (!testPackInt32()) {
        return -1;
    }

    if (!testPackPointer()) {
        return -1;
    }

    if (!testPackFloat()) {
        return -1;
    }

    return 0;
}