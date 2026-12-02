#include "pal2/core/log.h"
#include "pal2/core/pack.h"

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

    palUnpackUint32(packed, &low, nullptr);
    palUnpackUint32(packed, nullptr, &high);
    if (low != expectedLow || high != expectedHigh) {
        palLog(nullptr, "Partial uint32 unpack failed");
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

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running pack test...");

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