#include <MetroTRK.h>

// Nothing calls most of these. The force_active list in config.yml keeps them.

// The unit starts at a multiple of 16 in the original
#pragma function_align 16
asm u32 TRKAccessFile(int command, u32 handle, size_t* count, char* buffer) {
    // clang-format off
    nofralloc

    twi 31, r0, 0 // always traps
    blr
    // clang-format on
}

#pragma function_align 4

asm u32 TRKOpenFile(int command, const char* path, u32 mode, u32* handle) {
    // clang-format off
    nofralloc

    twi 31, r0, 0 // always traps
    blr
    // clang-format on
}

asm u32 TRKCloseFile(int command, u32 handle) {
    // clang-format off
    nofralloc

    twi 31, r0, 0 // always traps
    blr
    // clang-format on
}

asm u32 TRKPositionFile(int command, u32 handle, u32* position, u32 mode) {
    // clang-format off
    nofralloc

    twi 31, r0, 0 // always traps
    blr
    // clang-format on
}
