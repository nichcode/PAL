#include "helper.h"

static PalBool testEnumerateFormats(PalAdapter* adapter)
{
    uint32_t count = 0;
    palEnumerateFormats(adapter, &count, nullptr);

    if (count == 0) {
        palLog(nullptr, "No formats enumerated on adapter");
        return PAL_FALSE;
    }

    // verify partial capacity query writes only up to the requested count
    if (count > 1) {
        uint32_t partialCount = 1;
        PalFormatInfo partialFormats[2] = {0};
        partialFormats[1].format = PAL_FORMAT_COUNT;
        partialFormats[1].usages = 0xDEADBEEFU;

        palEnumerateFormats(adapter, &partialCount, partialFormats);

        if (partialCount != 1 || partialFormats[1].format != PAL_FORMAT_COUNT ||
            partialFormats[1].usages != 0xDEADBEEFU) {
            palLog(nullptr, "Partial format enumeration overwrote beyond requested capacity");
            return PAL_FALSE;
        }
    }

    PalFormatInfo* formats = palAllocate(nullptr, sizeof(PalFormatInfo) * count, 0);
    if (!formats) {
        palLog(nullptr, "Failed to allocate memory for format info array");
        return PAL_FALSE;
    }

    uint32_t queriedCount = count;
    palEnumerateFormats(adapter, &queriedCount, formats);

    if (queriedCount != count) {
        palLog(nullptr, "Enumerated format count mismatch");
        palFree(nullptr, formats);
        return PAL_FALSE;
    }

    for (uint32_t i = 0; i < queriedCount; i++) {
        PalFormat format = formats[i].format;

        if (format == PAL_FORMAT_UNDEFINED || format >= PAL_FORMAT_COUNT) {
            palLog(nullptr, "Enumerated invalid format value: %u", format);
            palFree(nullptr, formats);
            return PAL_FALSE;
        }

        if (!palIsFormatSupported(adapter, format)) {
            palLog(nullptr, "Enumerated format %u reported unsupported by palIsFormatSupported", format);
            palFree(nullptr, formats);
            return PAL_FALSE;
        }

        PalImageUsages queriedUsages = palQueryFormatImageUsages(adapter, format);
        if (queriedUsages != formats[i].usages) {
            palLog(nullptr, "Image usages mismatch for format %u", format);
            palFree(nullptr, formats);
            return PAL_FALSE;
        }

        PalSampleCount queriedSamples = palQueryFormatSampleCount(adapter, format);
        if (queriedSamples != formats[i].sampleCount) {
            palLog(nullptr, "Sample count mask mismatch for format %u", format);
            palFree(nullptr, formats);
            return PAL_FALSE;
        }
    }

    palFree(nullptr, formats);
    return PAL_TRUE;
}

static PalBool testUnsupportedFormats(PalAdapter* adapter)
{
    if (palIsFormatSupported(adapter, PAL_FORMAT_UNDEFINED)) {
        palLog(nullptr, "Expected PAL_FORMAT_UNDEFINED to be unsupported");
        return PAL_FALSE;
    }

    if (palQueryFormatImageUsages(adapter, PAL_FORMAT_UNDEFINED) != 0) {
        palLog(nullptr, "Expected 0 image usages for PAL_FORMAT_UNDEFINED");
        return PAL_FALSE;
    }

    if (palQueryFormatSampleCount(adapter, PAL_FORMAT_UNDEFINED) != 0) {
        palLog(nullptr, "Expected 0 sample counts for PAL_FORMAT_UNDEFINED");
        return PAL_FALSE;
    }

    for (PalFormat format = 1; format < PAL_FORMAT_COUNT; format++) {
        if (!palIsFormatSupported(adapter, format)) {
            if (palQueryFormatImageUsages(adapter, format) != 0) {
                palLog(nullptr, "Unsupported format %u returned non-zero image usages", format);
                return PAL_FALSE;
            }

            if (palQueryFormatSampleCount(adapter, format) != 0) {
                palLog(nullptr, "Unsupported format %u returned non-zero sample count", format);
                return PAL_FALSE;
            }
        }
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running format test...");

    GraphicsTestCreateInfo createInfo = {
        .requiredFeatures = 0,
        .preferredQueueType = PAL_QUEUE_TYPE_GRAPHICS,
        .createCommandResources = PAL_FALSE,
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

    if (!testEnumerateFormats(env.adapter)) {
        ret = -1;
        goto cleanup;
    }

    if (!testUnsupportedFormats(env.adapter)) {
        ret = -1;
        goto cleanup;
    }

cleanup:
    destroyGraphicsTestEnv(&env);
    return ret;
}