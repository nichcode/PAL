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

#include "pal2/core/memory.h"
#include "pal2/system/cpu.h"
#include "system/backend_system.h"
#include <string.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif // WIN32_LEAN_AND_MEAN

#include <windows.h>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#if defined(_MSC_VER)
#include <intrin.h>
#endif // _MSC_VER

static inline void cpuid(
    int regs[4],
    int leaf,
    int subLeaf)
{
#if defined(_MSC_VER)
    __cpuidex(regs, leaf, subLeaf);
#else
    // clang-format off
    __asm__ __volatile__("cpuid"
                         : "=a"(regs[0]),
                           "=b"(regs[1]),
                           "=c"(regs[2]),
                           "=d"(regs[3])
                         : "a"(leaf),
                           "c"(subLeaf));
    // clang-format on
#endif // _MSC_VER
}

static inline uint64_t xgetbv0(void)
{
#if defined(_MSC_VER)
    return _xgetbv(0);
#else
    uint32_t eax = 0;
    uint32_t edx = 0;
    // clang-format off
    __asm__ __volatile__("xgetbv"
                         : "=a"(eax),
                           "=d"(edx)
                         : "c"(0));
    // clang-format on
    return ((uint64_t)edx << 32) | eax;
#endif // _MSC_VER
}

static void queryX86Cpuid(PalCPUInfo* info)
{
    int regs[4] = {0};
    cpuid(regs, 0, 0);
    uint32_t maxLeaf = (uint32_t)regs[0];

    memcpy(info->vendor + 0, &regs[1], 4);
    memcpy(info->vendor + 4, &regs[3], 4);
    memcpy(info->vendor + 8, &regs[2], 4);
    info->vendor[12] = '\0';

    cpuid(regs, (int)0x80000000, 0);
    uint32_t maxExtLeaf = (uint32_t)regs[0];
    if (maxExtLeaf >= 0x80000004) {
        cpuid(regs, (int)0x80000002, 0);
        memcpy(info->model, regs, 16);

        cpuid(regs, (int)0x80000003, 0);
        memcpy(info->model + 16, regs, 16);

        cpuid(regs, (int)0x80000004, 0);
        memcpy(info->model + 32, regs, 16);
        info->model[48] = '\0';

        size_t leadingSpaces = 0;
        while (info->model[leadingSpaces] == ' ') {
            leadingSpaces++;
        }
        if (leadingSpaces > 0) {
            memmove(info->model, info->model + leadingSpaces, 48 - leadingSpaces + 1);
        }
    }

    PalBool osAvx = PAL_FALSE;
    PalBool osAvx512 = PAL_FALSE;

    if (maxLeaf >= 1) {
        cpuid(regs, 1, 0);
        int ecx = regs[2];
        int edx = regs[3];

        if ((ecx & (1 << 27)) != 0) {
            uint64_t xcr0 = xgetbv0();
            osAvx = ((xcr0 & 0x6ULL) == 0x6ULL) ? PAL_TRUE : PAL_FALSE;
            osAvx512 = ((xcr0 & 0xE6ULL) == 0xE6ULL) ? PAL_TRUE : PAL_FALSE;
        }

        if (edx & (1 << 25)) {
            info->features |= PAL_CPU_FEATURE_SSE;
        }

        if (edx & (1 << 26)) {
            info->features |= PAL_CPU_FEATURE_SSE2;
        }

        if (ecx & (1 << 0)) {
            info->features |= PAL_CPU_FEATURE_SSE3;
        }

        if (ecx & (1 << 9)) {
            info->features |= PAL_CPU_FEATURE_SSSE3;
        }

        if (ecx & (1 << 19)) {
            info->features |= PAL_CPU_FEATURE_SSE41;
        }

        if (ecx & (1 << 20)) {
            info->features |= PAL_CPU_FEATURE_SSE42;
        }

        if (osAvx && (ecx & (1 << 28))) {
            info->features |= PAL_CPU_FEATURE_AVX;
        }

        if (osAvx && (ecx & (1 << 12))) {
            info->features |= PAL_CPU_FEATURE_FMA3;
        }
    }

    if (maxLeaf >= 7) {
        cpuid(regs, 7, 0);
        int ebx = regs[1];

        if (osAvx && (ebx & (1 << 5))) {
            info->features |= PAL_CPU_FEATURE_AVX2;
        }

        if (ebx & (1 << 3)) {
            info->features |= PAL_CPU_FEATURE_BMI1;
        }

        if (ebx & (1 << 8)) {
            info->features |= PAL_CPU_FEATURE_BMI2;
        }

        if (osAvx512 && (ebx & (1 << 16))) {
            info->features |= PAL_CPU_FEATURE_AVX512F;
        }
    }
}
#endif // x86 / x86_64

void backendGetCPUInfo(
    const PalAllocator* allocator,
    PalCPUInfo* info)
{
    SYSTEM_INFO sysInfo;
    GetNativeSystemInfo(&sysInfo);
    info->numLogicalProcessors = (sysInfo.dwNumberOfProcessors > 0) ? sysInfo.dwNumberOfProcessors : 1;

    info->architecture = PAL_CPU_ARCH_UNKNOWN;
    switch (sysInfo.wProcessorArchitecture) {
    case PROCESSOR_ARCHITECTURE_INTEL: {
        info->architecture = PAL_CPU_ARCH_X86;
        break;
    }

    case PROCESSOR_ARCHITECTURE_AMD64: {
        info->architecture = PAL_CPU_ARCH_X86_64;
        break;
    }

    case PROCESSOR_ARCHITECTURE_ARM: {
        info->architecture = PAL_CPU_ARCH_ARM;
        break;
    }

    case PROCESSOR_ARCHITECTURE_ARM64: {
        info->architecture = PAL_CPU_ARCH_ARM64;
        break;
    }
    }

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
    if (info->architecture == PAL_CPU_ARCH_X86 || info->architecture == PAL_CPU_ARCH_X86_64) {
        queryX86Cpuid(info);
    }
#endif

    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationAll, nullptr, &len);
    if (len > 0) {
        SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX* buffer = palAllocate(allocator, len, 0);
        if (buffer) {
            if (GetLogicalProcessorInformationEx(RelationAll, buffer, &len)) {
                char* ptr = (char*)buffer;
                while (ptr < (char*)buffer + len) {
                    SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX* item = (void*)ptr;
                    if (item->Size == 0) {
                        break;
                    }
                    if (item->Relationship == RelationProcessorCore) {
                        info->numCores++;
                    } else if (item->Relationship == RelationCache) {
                        CACHE_RELATIONSHIP cache = item->Cache;
                        if (cache.Type == CacheData || cache.Type == CacheUnified) {
                            if (cache.Level == 1 && info->cacheL1 == 0) {
                                info->cacheL1 = cache.CacheSize / 1024;
                            } else if (cache.Level == 2 && info->cacheL2 == 0) {
                                info->cacheL2 = cache.CacheSize / 1024;
                            } else if (cache.Level == 3 && info->cacheL3 == 0) {
                                info->cacheL3 = cache.CacheSize / 1024;
                            }
                        }
                    }
                    ptr += item->Size;
                }
            }
            palFree(allocator, buffer);
        }
    }

    if (info->numCores == 0) {
        info->numCores = info->numLogicalProcessors;
    }

    if (info->vendor[0] == '\0') {
        memcpy(info->vendor, "Unknown", 8);
    }

    if (info->model[0] == '\0') {
        memcpy(info->model, "Unknown", 8);
    }
}

#endif // _WIN32