#include <MetroTRK.h>

// The macros are here because the assembler of the compiler has no .org or .skip
// clang-format off

#define PAD_4 \
    opword 0; \
    opword 0; \
    opword 0; \
    opword 0

#define PAD_16 \
    PAD_4; \
    PAD_4; \
    PAD_4; \
    PAD_4

#define PAD_64 \
    PAD_16; \
    PAD_16; \
    PAD_16; \
    PAD_16

// Saves r2 to r4 and goes on in TRKInterruptHandler() with the address
// translation on
#define HANDLER(id) \
    mtsprg 1, r2; \
    mtsprg 2, r3; \
    mtsprg 3, r4; \
    mfsrr0 r2; \
    mfsrr1 r4; \
    mfmsr r3; \
    ori r3, r3, 0x30; \
    mtsrr1 r3; \
    lis r3, TRKInterruptHandler@h; \
    ori r3, r3, TRKInterruptHandler@l; \
    mtsrr0 r3; \
    li r3, id; \
    rfi

// Turns off the use of the temporary registers of a TLB miss first, if it is on
#define TLB_MISS_BEGIN(label) \
    mtsprg 1, r2; \
    mfcr r2; \
    mtsprg 2, r2; \
    mfmsr r2; \
    andis. r2, r2, 0x2; \
    beq label; \
    mfmsr r2; \
    xoris r2, r2, 0x2; \
    sync; \
    mtmsr r2; \
    sync; \
    mtsprg 1, r2

#define TLB_MISS_END \
    mfsprg r2, 2; \
    mtcrf 0xFF, r2; \
    mfsprg r2, 1

// The exception handlers. __TRK_copy_vectors() copies them to the start of the
// memory, each to the address of its exception.
DECL_SECTION(".init") asm void gTRKInterruptVectorTable(void) {
    nofralloc

    // "Metrowerks Target Resident Kernel for PowerPC"
    opword 0x4D657472
    opword 0x6F776572
    opword 0x6B732054
    opword 0x61726765
    opword 0x74205265
    opword 0x73696465
    opword 0x6E74204B
    opword 0x65726E65
    opword 0x6C20666F
    opword 0x7220506F
    opword 0x77657250
    opword 0x43000000
    PAD_16
    PAD_16
    PAD_16
    PAD_4

    // 0x100
    b __TRK_reset
    PAD_16
    PAD_16
    PAD_16
    PAD_4
    PAD_4
    PAD_4
    opword 0
    opword 0
    opword 0

    // 0x200
    mtsprg 1, r2
    mfsrr0 r2
    icbi r0, r2
    mfdar r2
    dcbi r0, r2
    mfsprg r2, 1
    HANDLER(0x200)
    PAD_16
    PAD_16
    PAD_4
    PAD_4
    PAD_4
    opword 0

    // 0x300
    HANDLER(0x300)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x400
    HANDLER(0x400)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x500
    HANDLER(0x500)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x600
    HANDLER(0x600)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x700
    HANDLER(0x700)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x800
    HANDLER(0x800)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x900
    HANDLER(0x900)
    PAD_64
    PAD_64
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0xC00
    HANDLER(0xC00)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0xD00
    HANDLER(0xD00)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0xE00
    HANDLER(0xE00)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0xF00
    b performanceMonitor
    PAD_4
    opword 0
    opword 0
    opword 0

    // 0xF20
    HANDLER(0xF20)

performanceMonitor:
    HANDLER(0xF00)
    PAD_16
    PAD_4
    PAD_4
    PAD_4
    opword 0
    opword 0

    // 0x1000
    TLB_MISS_BEGIN(tlbMiss0)
tlbMiss0:
    TLB_MISS_END
    HANDLER(0x1000)
    PAD_16
    PAD_16
    PAD_4

    // 0x1100
    TLB_MISS_BEGIN(tlbMiss1)
tlbMiss1:
    TLB_MISS_END
    HANDLER(0x1100)
    PAD_16
    PAD_16
    PAD_4

    // 0x1200
    TLB_MISS_BEGIN(tlbMiss2)
tlbMiss2:
    TLB_MISS_END
    HANDLER(0x1200)
    PAD_16
    PAD_16
    PAD_4

    // 0x1300
    HANDLER(0x1300)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x1400
    HANDLER(0x1400)
    PAD_64
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x1600
    HANDLER(0x1600)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x1700
    HANDLER(0x1700)
    PAD_64
    PAD_64
    PAD_64
    PAD_64
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x1C00
    HANDLER(0x1C00)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x1D00
    HANDLER(0x1D00)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x1E00
    HANDLER(0x1E00)
    PAD_16
    PAD_16
    PAD_16
    opword 0
    opword 0
    opword 0

    // 0x1F00
    HANDLER(0x1F00)
}
// clang-format on
