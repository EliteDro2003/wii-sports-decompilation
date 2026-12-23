#include <MetroTRK.h>

#include <revolution/OS.h>

// The exception handlers that __TRK_copy_vectors() installs
extern u8 gTRKInterruptVectorTable[];

// From the linker script
extern u8 _db_stack_addr[];
extern u8 __ArenaLo[];

// The address that the debugger sees as the locked cache
u32 lc_base;

u32 TRK_ISR_OFFSETS[] = {0x0100, 0x0200, 0x0300, 0x0400, 0x0500, 0x0600,
                         0x0700, 0x0800, 0x0900, 0x0C00, 0x0D00, 0x0F00,
                         0x1300, 0x1400, 0x1700, 0x0000};

DECL_SECTION(".init") void __TRK_reset(void) {
    OSResetSystem(0, 0, 0);
}

void EnableMetroTRKInterrupts(void) {
    EnableEXI2Interrupts();
}

u32 TRKTargetTranslate(u32 addr) {
    // The locked cache, when its BAT is valid
    if (addr >= lc_base && addr < lc_base + 0x4000 &&
        (gTRKCPUState.ext1.dbat[6] & 3)) {
        return addr;
    }

    if (addr >= 0x7E000000 && addr <= 0x80000000) {
        return addr;
    }

    return (addr & 0x3FFFFFFF) | 0x80000000;
}

void __TRK_copy_vectors(void) {
    int i;
    u32 mask = *(u32*)TRKTargetTranslate(0x44);

    for (i = 0; i <= 14; i++) {
        if ((mask & (1 << i)) && i != 4) {
            u32 offset = TRK_ISR_OFFSETS[i];
            void* dst = (void*)TRKTargetTranslate(offset);

            TRK_memcpy(dst, gTRKInterruptVectorTable + offset, 0x100);
            TRK_flush_cache((u32)dst, 0x100);
        }
    }
}

DSError TRKInitializeTarget(void) {
    gTRKState.stopped = TRUE;
    gTRKState.msr = __TRK_get_MSR();
    lc_base = 0xE0000000;
    return kNoError;
}

asm void InitMetroTRK(void) {
    // clang-format off
    nofralloc

    subi r1, r1, 0x4
    stw r3, 0x0(r1)
    lis r3, gTRKCPUState@h
    ori r3, r3, gTRKCPUState@l
    stmw r0, 0x0(r3)
    lwz r4, 0x0(r1)
    addi r1, r1, 0x4
    stw r1, 0x4(r3)
    stw r4, 0xc(r3)
    mflr r4
    stw r4, 0x84(r3)
    stw r4, 0x80(r3)
    mfcr r4
    stw r4, 0x88(r3)
    mfmsr r4
    ori r3, r4, 0x8000
    xori r3, r3, 0x8000
    mtmsr r3
    mtsrr1 r4
    bl TRKSaveExtended1Block
    lis r3, gTRKCPUState@h
    ori r3, r3, gTRKCPUState@l
    lmw r0, 0x0(r3)
    li r0, 0x0
    mtspr 1010, r0
    mtspr 1013, r0
    lis r1, _db_stack_addr@h
    ori r1, r1, _db_stack_addr@l
    mr r3, r5
    bl InitMetroTRKCommTable
    cmpwi r3, 0x1
    bne lbl_0
    lwz r4, 0x84(r3)
    mtlr r4
    lmw r0, 0x0(r3)
    blr

lbl_0:
    b TRK_main
    blr
    // clang-format on
}

asm void InitMetroTRK_BBA(void) {
    // clang-format off
    nofralloc

    subi r1, r1, 0x4
    stw r3, 0x0(r1)
    lis r3, gTRKCPUState@h
    ori r3, r3, gTRKCPUState@l
    stmw r0, 0x0(r3)
    lwz r4, 0x0(r1)
    addi r1, r1, 0x4
    stw r1, 0x4(r3)
    stw r4, 0xc(r3)
    mflr r4
    stw r4, 0x84(r3)
    stw r4, 0x80(r3)
    mfcr r4
    stw r4, 0x88(r3)
    mfmsr r4
    ori r3, r4, 0x8000
    mtmsr r3
    mtsrr1 r4
    bl TRKSaveExtended1Block
    lis r3, gTRKCPUState@h
    ori r3, r3, gTRKCPUState@l
    lmw r0, 0x0(r3)
    li r0, 0x0
    mtspr 1010, r0
    mtspr 1013, r0
    lis r1, __ArenaLo@h
    ori r1, r1, __ArenaLo@l
    li r3, 0x2
    bl InitMetroTRKCommTable
    cmpwi r3, 0x1
    bne lbl_0
    lwz r4, 0x84(r3)
    mtlr r4
    lmw r0, 0x0(r3)
    blr

lbl_0:
    b TRK_main
    blr
    // clang-format on
}
