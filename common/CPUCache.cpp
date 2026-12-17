#include "CPUCache.hpp"

#include <Util.h>

namespace CPUCache {

#ifdef TARGET_PPC

// PPC cache functions

void DCStore(
    const void* start, std::size_t size
) {
    for (std::size_t address = reinterpret_cast<std::size_t>(start),
                     end     = address + AlignUp(size, 32);
         address != end; address += 0x20) {
        __dcbst(address);
    }
    asm volatile("sync");
}

void DCFlush(
    const void* start, std::size_t size
) {
    for (std::size_t address = reinterpret_cast<std::size_t>(start),
                     end     = address + AlignUp(size, 32);
         address != end; address += 0x20) {
        __dcbf(address);
    }
    asm volatile("sync");
}

void DCInvalidate(
    void* start, std::size_t size
) {
    for (std::size_t address = reinterpret_cast<std::size_t>(start),
                     end     = address + AlignUp(size, 32);
         address != end; address += 0x20) {
        __dcbi(address);
    }
}

void ICInvalidate(
    void* start, std::size_t size
) {
    for (std::size_t address = reinterpret_cast<std::size_t>(start),
                     end     = address + AlignUp(size, 32);
         address != end; address += 0x20) {
        __icbi(address);
    }
    asm volatile("sync");
    asm volatile("isync");
}

void FlushEntireCache(
    bool interrupts
) {
    asm volatile("mfspr   4, 1008;"               // HID0
                 "ori     0, 4, (1 << 31 >> 25);" // HID0.DCFA
                 "mtspr   1008, 0;"               // HID0
                 "isync;"

                 // Flush the entire L1 data cache by filling up all 8 ways of 128 sets
                 "li      0, 128 * 8;"
                 "mtctr   0;"
                 "lis     5, 0x8000;"
                 "subi    5, 5, 32;"

                 "lwzu    0, 32(5);"
                 "dcbst   0, 5;"
                 "bdnz+   (-0x8);"

                 "ori     0, 4, (1 << 31 >> 20);" // Enable icache flash invalidate
                                                  // (ICFI)
                 "mtspr   1008, 0;"               // HID0

                 // Restore interrupts
                 "mfmsr   4;"
                 "rlwimi  4, %0, 15, 16, 16;"
                 "mtmsr   4;"
                 :
                 : "r"(interrupts)
                 : "r0", "r4", "r5", "ctr");
}

#else

// IOS cache functions

#  include <Syscalls.h>

void DCStore(
    const void* start, std::size_t size
) {
    if (size == 0) {
        return;
    }

    // No store on IOS
    IOS_FlushDCache(start, size);
}

void DCFlush(
    const void* start, std::size_t size
) {
    if (size == 0) {
        return;
    }

    IOS_FlushDCache(start, size);
}

void DCInvalidate(
    void* start, std::size_t size
) {
    if (size == 0) {
        return;
    }

    IOS_InvalidateDCache(start, size);
}

#endif

} // namespace CPUCache
