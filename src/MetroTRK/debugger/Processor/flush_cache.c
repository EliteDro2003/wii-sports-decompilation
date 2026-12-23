#include <MetroTRK.h>

asm void TRK_flush_cache(register void* addr, register size_t size) {
    // clang-format off
    nofralloc

    // Align to the cache line
    lis r5, 0xFFFF
    ori r5, r5, 0xFFF1
    and r5, r5, addr
    subf r3, r5, addr
    add size, size, r3

loop:
    dcbst r0, r5
    dcbf r0, r5
    sync
    icbi r0, r5
    addic r5, r5, 8
    subic. size, size, 8
    bge loop

    isync
    blr
    // clang-format on
}
