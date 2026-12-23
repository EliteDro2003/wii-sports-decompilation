#include <MetroTRK.h>

// Names of the types, members and static functions here are guesses

typedef struct TRKMemMapEntry {
    const u8* start; // at 0x0
    const u8* end;   // at 0x4
    BOOL readable;   // at 0x8
    BOOL writable;   // at 0xC
} TRKMemMapEntry;

// An exception while the nub itself runs
typedef struct TRKExceptionStatus {
    u32 pc; // at 0x0
    u32 UNK_0x4;
    u16 exceptionID; // at 0x8
    u16 UNK_0xA;
    u8 inTRK;    // at 0xC
    u8 detected; // at 0xD
} TRKExceptionStatus;

typedef struct TRKStepStatus {
    BOOL active; // at 0x0
    int type;    // at 0x4
    u32 count;   // at 0x8
    u32 start;   // at 0xC
    u32 end;     // at 0x10
} TRKStepStatus;

typedef void (*TRKCodeFunc)(void* value, void* temp);

#define MSR_SE 0x400
#define MSR_DR 0x10
#define MSR_FP 0x2000

#define EXCEPTION_PROGRAM 0x700
#define EXCEPTION_TRACE 0xD00

// Room for a function that is written at run time
#define CODE_LENGTH 10

#define INST_NOP 0x60000000
#define INST_BLR 0x4E800020
#define INST_TWUI_0 0x0FE00000 // asks for a file operation

#define INST_LWZ(rD, rA) (0x80000000 | (rD) << 21 | (rA) << 16)
#define INST_STW(rS, rA) (0x90000000 | (rS) << 21 | (rA) << 16)
#define INST_LFD(fD, rA) (0xC8000000 | (fD) << 21 | (rA) << 16)
#define INST_STFD(fS, rA) (0xD8000000 | (fS) << 21 | (rA) << 16)
#define INST_PSQ_L(fD, rA) (0xE0000000 | (fD) << 21 | (rA) << 16)
#define INST_PSQ_ST(fS, rA) (0xF0000000 | (fS) << 21 | (rA) << 16)
#define INST_SPR(spr) (((spr) & 0x1F) << 16 | ((spr) & 0x3E0) << 6)
#define INST_MFSPR(rD, spr) (0x7C0002A6 | (rD) << 21 | INST_SPR(spr))
#define INST_MTSPR(spr, rS) (0x7C0003A6 | (rS) << 21 | INST_SPR(spr))

#define SPR_GQR0 912
#define SPR_HID2 920
#define SPR_FPECR 1022

const TRKMemMapEntry gTRKMemMap[1] = {{(u8*)0x00000000, (u8*)0xFFFFFFFF, TRUE, TRUE}};

TRKRestoreFlags gTRKRestoreFlags = {FALSE, FALSE};
static TRKExceptionStatus gTRKExceptionStatus = {0, 0, 0, 0, TRUE, FALSE};
TRKStepStatus gTRKStepStatus = {FALSE, 0, 0, 0, 0};

static u16 TRK_saved_exceptionID;
TRKState gTRKState;
TRKCPUState gTRKCPUState;
TRKDefaultRegs gTRKSaveState;
u32 TRKvalue128_temp[4];

asm u32 __TRK_get_MSR(void) {
    // clang-format off
    nofralloc

    mfmsr r3
    blr
    // clang-format on
}

asm void __TRK_set_MSR(register u32 msr) {
    // clang-format off
    nofralloc

    mtmsr r3
    blr
    // clang-format on
}

asm void TRK_ppc_memcpy(register void* dst, register const void* src,
                        register int n, register u32 dstMsr,
                        register u32 srcMsr) {
    // clang-format off
    nofralloc

    mfmsr r8
    li r10, 0x0

lbl_0:
    cmpw r10, r5
    beq lbl_1
    mtmsr r7
    sync
    lbzx r9, r10, r4
    mtmsr r6
    sync
    stbx r9, r10, r3
    addi r10, r10, 0x1
    b lbl_0

lbl_1:
    mtmsr r8
    sync
    blr
    // clang-format on
}

asm void TRKInterruptHandler(void) {
    // clang-format off
    nofralloc

    mtsrr0 r2
    mtsrr1 r4
    mfsprg r4, 3
    mfcr r2
    mtsprg 3, r2
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r2, 0x8c(r2)
    ori r2, r2, 0x8002
    xori r2, r2, 0x8002
    sync
    mtmsr r2
    sync
    lis r2, TRK_saved_exceptionID@h
    ori r2, r2, TRK_saved_exceptionID@l
    sth r3, 0x0(r2)
    cmpwi r3, 0x500
    bne lbl_0
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    mflr r3
    stw r3, 0x42c(r2)
    bl TRKUARTInterruptHandler
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    lwz r3, 0x42c(r2)
    mtlr r3
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r2, 0xa0(r2)
    lbz r2, 0x0(r2)
    cmpwi r2, 0x0
    beq lbl_1
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    lbz r2, 0xc(r2)
    cmpwi r2, 0x1
    beq lbl_1
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    li r3, 0x1
    stb r3, 0x9c(r2)
    b lbl_0

lbl_1:
    lis r2, gTRKSaveState@h
    ori r2, r2, gTRKSaveState@l
    lwz r3, 0x88(r2)
    mtcrf 0xFF, r3
    lwz r3, 0xc(r2)
    lwz r2, 0x8(r2)
    rfi

lbl_0:
    lis r2, TRK_saved_exceptionID@h
    ori r2, r2, TRK_saved_exceptionID@l
    lhz r3, 0x0(r2)
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    lbz r2, 0xc(r2)
    cmpwi r2, 0x0
    bne TRKExceptionHandler
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    stw r0, 0x0(r2)
    stw r1, 0x4(r2)
    mfsprg r0, 1
    stw r0, 0x8(r2)
    sth r3, 0x2f8(r2)
    sth r3, 0x2fa(r2)
    mfsprg r0, 2
    stw r0, 0xc(r2)
    stmw r4, 0x10(r2)
    mfsrr0 r27
    mflr r28
    mfsprg r29, 3
    mfctr r30
    mfxer r31
    stmw r27, 0x80(r2)
    bl TRKSaveExtended1Block
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    li r3, 0x1
    stb r3, 0xc(r2)
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r0, 0x8c(r2)
    sync
    mtmsr r0
    sync
    lwz r0, 0x80(r2)
    mtlr r0
    lwz r0, 0x84(r2)
    mtctr r0
    lwz r0, 0x88(r2)
    mtxer r0
    lwz r0, 0x94(r2)
    mtdsisr r0
    lwz r0, 0x90(r2)
    mtdar r0
    lmw r3, 0xc(r2)
    lwz r0, 0x0(r2)
    lwz r1, 0x4(r2)
    lwz r2, 0x8(r2)
    b TRKPostInterruptEvent
    // clang-format on
}

asm void TRKExceptionHandler(void) {
    // clang-format off
    nofralloc

    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    sth r3, 0x8(r2)
    mfsrr0 r3
    stw r3, 0x0(r2)
    lhz r3, 0x8(r2)
    cmpwi r3, 0x200
    beq lbl_0
    cmpwi r3, 0x300
    beq lbl_0
    cmpwi r3, 0x400
    beq lbl_0
    cmpwi r3, 0x600
    beq lbl_0
    cmpwi r3, 0x700
    beq lbl_0
    cmpwi r3, 0x800
    beq lbl_0
    cmpwi r3, 0x1000
    beq lbl_0
    cmpwi r3, 0x1100
    beq lbl_0
    cmpwi r3, 0x1200
    beq lbl_0
    cmpwi r3, 0x1300
    beq lbl_0
    b lbl_1

lbl_0:
    mfsrr0 r3
    addi r3, r3, 0x4
    mtsrr0 r3

lbl_1:
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    li r3, 0x1
    stb r3, 0xd(r2)
    mfsprg r3, 3
    mtcrf 0xFF, r3
    mfsprg r2, 1
    mfsprg r3, 2
    rfi
    // clang-format on
}

asm void TRKSwapAndGo(void) {
    // clang-format off
    nofralloc

    lis r3, gTRKState@h
    ori r3, r3, gTRKState@l
    stmw r0, 0x0(r3)
    mfmsr r0
    stw r0, 0x8c(r3)
    mflr r0
    stw r0, 0x80(r3)
    mfctr r0
    stw r0, 0x84(r3)
    mfxer r0
    stw r0, 0x88(r3)
    mfdsisr r0
    stw r0, 0x94(r3)
    mfdar r0
    stw r0, 0x90(r3)
    li r1, -0x7ffe
    nor r1, r1, r1
    mfmsr r3
    and r3, r3, r1
    mtmsr r3
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r2, 0xa0(r2)
    lbz r2, 0x0(r2)
    cmpwi r2, 0x0
    beq lbl_0
    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    li r3, 0x1
    stb r3, 0x9c(r2)
    b TRKInterruptHandlerEnableInterrupts

lbl_0:
    lis r2, gTRKExceptionStatus@h
    ori r2, r2, gTRKExceptionStatus@l
    li r3, 0x0
    stb r3, 0xc(r2)
    bl TRKRestoreExtended1Block
    lis r2, gTRKCPUState@h
    ori r2, r2, gTRKCPUState@l
    lmw r27, 0x80(r2)
    mtsrr0 r27
    mtlr r28
    mtcrf 0xFF, r29
    mtctr r30
    mtxer r31
    lmw r3, 0xc(r2)
    lwz r0, 0x0(r2)
    lwz r1, 0x4(r2)
    lwz r2, 0x8(r2)
    rfi
    // clang-format on
}

asm void TRKInterruptHandlerEnableInterrupts(void) {
    // clang-format off
    nofralloc

    lis r2, gTRKState@h
    ori r2, r2, gTRKState@l
    lwz r0, 0x8c(r2)
    sync
    mtmsr r0
    sync
    lwz r0, 0x80(r2)
    mtlr r0
    lwz r0, 0x84(r2)
    mtctr r0
    lwz r0, 0x88(r2)
    mtxer r0
    lwz r0, 0x94(r2)
    mtdsisr r0
    lwz r0, 0x90(r2)
    mtdar r0
    lmw r3, 0xc(r2)
    lwz r0, 0x0(r2)
    lwz r1, 0x4(r2)
    lwz r2, 0x8(r2)
    b TRKPostInterruptEvent
    // clang-format on
}

asm void ReadFPSCR(register u64* value) {
    // clang-format off
    nofralloc

    stwu r1, -0x40(r1)
    stfd f31, 0x10(r1)
    psq_st f31, 0x20(r1), 0, 0
    mffs f31
    stfd f31, 0x0(r3)
    psq_l f31, 0x20(r1), 0, 0
    lfd f31, 0x10(r1)
    addi r1, r1, 0x40
    blr
    // clang-format on
}

asm void WriteFPSCR(register u64* value) {
    // clang-format off
    nofralloc

    stwu r1, -0x40(r1)
    stfd f31, 0x10(r1)
    psq_st f31, 0x20(r1), 0, 0
    lfd f31, 0x0(r3)
    mtfsf 0xFF, f31
    psq_l f31, 0x20(r1), 0, 0
    lfd f31, 0x10(r1)
    addi r1, r1, 0x40
    blr
    // clang-format on
}

DSError TRKValidMemory32(const void* addr, size_t size, BOOL write) {
    DSError err = kInvalidMemory;
    const u8* start = (const u8*)addr;
    const u8* end = start + size - 1;
    int i;

    if (end < start) {
        return kInvalidMemory;
    }

    for (i = 0; i < (int)(sizeof(gTRKMemMap) / sizeof(gTRKMemMap[0])); i++) {
        if (start <= gTRKMemMap[i].end && end >= gTRKMemMap[i].start) {
            if ((write == FALSE && !gTRKMemMap[i].readable) ||
                (write == TRUE && !gTRKMemMap[i].writable)) {
                err = kInvalidMemory;
            } else {
                err = kNoError;

                if (start < gTRKMemMap[i].start) {
                    err = TRKValidMemory32(start, gTRKMemMap[i].start - start,
                                           write);
                }

                if (err == kNoError && end > gTRKMemMap[i].end) {
                    err = TRKValidMemory32(gTRKMemMap[i].end,
                                           end - gTRKMemMap[i].end, write);
                }
            }
            break;
        }
    }

    return err;
}

DSError TRKTargetAccessMemory(void* data, u32 addr, size_t* size,
                              BOOL userSpace, BOOL read) {
#pragma unused(userSpace)
    DSError err;
    u32 target;
    u32 msr;
    u32 targetMsr;
    TRKExceptionStatus saved = gTRKExceptionStatus;

    gTRKExceptionStatus.detected = FALSE;

    target = TRKTargetTranslate(addr);
    err = TRKValidMemory32((void*)target, *size, !read);

    if (err != kNoError) {
        *size = 0;
    } else {
        msr = __TRK_get_MSR();
        targetMsr = msr | (gTRKCPUState.ext1.msr & MSR_DR);

        if (read) {
            TRK_ppc_memcpy(data, (void*)target, *size, msr, targetMsr);
        } else {
            TRK_ppc_memcpy((void*)target, data, *size, targetMsr, msr);
            TRK_flush_cache((void*)target, *size);

            if (addr != target) {
                TRK_flush_cache((void*)addr, *size);
            }
        }
    }

    if (gTRKExceptionStatus.detected) {
        *size = 0;
        err = kExceptionInNub;
    }

    gTRKExceptionStatus = saved;
    return err;
}

DSError TRKTargetReadInstruction(void* data, u32 addr) {
    size_t size = sizeof(u32);
    DSError err = TRKTargetAccessMemory(data, addr, &size, FALSE, TRUE);

    if (err == kNoError && size != sizeof(u32)) {
        err = kInvalidMemory;
    }

    return err;
}

DSError TRKTargetAccessDefault(u32 first, u32 last, TRKMessageBuffer* buf,
                               size_t* size, BOOL read) {
    DSError err;
    u32 count;
    u32* regs;
    TRKExceptionStatus saved;

    if (last > 36) {
        return kInvalidRegister;
    }

    saved = gTRKExceptionStatus;
    gTRKExceptionStatus.detected = FALSE;

    regs = (u32*)&gTRKCPUState.def + first;
    count = last - first + 1;
    *size = count * sizeof(u32);

    if (read) {
        err = TRKAppendBuffer_ui32(buf, (unsigned int*)regs, count);
    } else {
        err = TRKReadBuffer_ui32(buf, (unsigned int*)regs, count);
    }

    if (gTRKExceptionStatus.detected) {
        *size = 0;
        err = kExceptionInNub;
    }

    gTRKExceptionStatus = saved;
    return err;
}

static DSError TRKAccessSpecialReg(void* value, u32 spr, BOOL read) {
    u32 code[CODE_LENGTH] = {INST_NOP, INST_NOP, INST_NOP, INST_NOP, INST_NOP,
                               INST_NOP, INST_NOP, INST_NOP, INST_NOP, INST_NOP};

    if (read) {
        code[0] = INST_MFSPR(4, spr);
        code[1] = INST_STW(4, 3);
    } else {
        code[0] = INST_LWZ(4, 3);
        code[1] = INST_MTSPR(spr, 4);
    }

    code[CODE_LENGTH - 1] = INST_BLR;

    TRK_flush_cache(code, sizeof(code));
    ((TRKCodeFunc)code)(value, &TRKvalue128_temp);
    return kNoError;
}

static DSError TRKAccessPairedReg(void* value, u32 reg, BOOL read) {
    u32 code[CODE_LENGTH] = {INST_NOP, INST_NOP, INST_NOP, INST_NOP, INST_NOP,
                               INST_NOP, INST_NOP, INST_NOP, INST_NOP, INST_NOP};

    code[0] = read ? INST_PSQ_ST(reg, 3) : INST_PSQ_L(reg, 3);
    code[CODE_LENGTH - 1] = INST_BLR;

    TRK_flush_cache(code, sizeof(code));
    ((TRKCodeFunc)code)(value, &TRKvalue128_temp);
    return kNoError;
}

static DSError TRKAccessFloatReg(u64* value, u32 reg, BOOL read) {
    DSError err = kNoError;
    u32 code[CODE_LENGTH] = {INST_NOP, INST_NOP, INST_NOP, INST_NOP, INST_NOP,
                               INST_NOP, INST_NOP, INST_NOP, INST_NOP, INST_NOP};

    if (reg < 32) {
        code[0] = read ? INST_STFD(reg, 3) : INST_LFD(reg, 3);
        code[CODE_LENGTH - 1] = INST_BLR;

        TRK_flush_cache(code, sizeof(code));
        ((TRKCodeFunc)code)(value, &TRKvalue128_temp);
    } else if (reg == 32) {
        if (read) {
            ReadFPSCR(value);
        } else {
            WriteFPSCR(value);
        }

        *value &= 0xFFFFFFFF;
    } else if (reg == 33) {
        if (!read) {
            ((u32*)value)[0] = ((u32*)value)[1];
        }

        err = TRKAccessSpecialReg(value, SPR_FPECR, read);

        if (read) {
            *value = ((u32*)value)[0] & 0xFFFFFFFFULL;
        }
    }

    return err;
}

DSError TRKTargetAccessFP(u32 first, u32 last, TRKMessageBuffer* buf,
                          size_t* size, BOOL read) {
    u64 value;
    DSError err;
    u32 reg;
    TRKExceptionStatus saved;

    if (last > 33) {
        return kInvalidRegister;
    }

    saved = gTRKExceptionStatus;
    gTRKExceptionStatus.detected = FALSE;

    __TRK_set_MSR(__TRK_get_MSR() | MSR_FP);

    *size = 0;
    err = kNoError;

    for (reg = first; reg <= last && err == kNoError;
         reg++, *size += sizeof(u64)) {
        if (read) {
            TRKAccessFloatReg(&value, reg, read);
            err = TRKAppendBuffer1_ui64(buf, value);
        } else {
            TRKReadBuffer1_ui64(buf, &value);
            err = TRKAccessFloatReg(&value, reg, read);
        }
    }

    if (gTRKExceptionStatus.detected) {
        *size = 0;
        err = kExceptionInNub;
    }

    gTRKExceptionStatus = saved;
    return err;
}

DSError TRKTargetAccessExtended1(u32 first, u32 last, TRKMessageBuffer* buf,
                                 size_t* size, BOOL read) {
    // Not set when there is nothing to do
    DSError err;
    u32 count;
    u32* regs;
    TRKExceptionStatus saved;

    if (last > 96) {
        return kInvalidRegister;
    }

    saved = gTRKExceptionStatus;
    gTRKExceptionStatus.detected = FALSE;

    *size = 0;

    if (first <= last) {
        regs = (u32*)&gTRKCPUState.ext1 + first;
        count = last - first + 1;
        *size += count * sizeof(u32);

        if (read) {
            err = TRKAppendBuffer_ui32(buf, (unsigned int*)regs, count);
        } else {
            if (regs <= &gTRKCPUState.ext1.tbu &&
                regs + count - 1 >= &gTRKCPUState.ext1.tbl) {
                gTRKRestoreFlags.timeBase = TRUE;
            }

            if (regs <= &gTRKCPUState.ext1.dec &&
                regs + count - 1 >= &gTRKCPUState.ext1.dec) {
                gTRKRestoreFlags.decrementer = TRUE;
            }

            err = TRKReadBuffer_ui32(buf, (unsigned int*)regs, count);
        }
    }

    if (gTRKExceptionStatus.detected) {
        *size = 0;
        err = kExceptionInNub;
    }

    gTRKExceptionStatus = saved;
    return err;
}

DSError TRKTargetAccessExtended2(u32 first, u32 last, TRKMessageBuffer* buf,
                                 size_t* size, BOOL read) {
    TRKExceptionStatus saved;
    u32 pair[2];
    u32 value;
    DSError err;
    u32 reg;

    if (last > 31) {
        return kInvalidRegister;
    }

    saved = gTRKExceptionStatus;
    gTRKExceptionStatus.detected = FALSE;

    // Turn on the paired singles, and load and store them as floats
    TRKAccessSpecialReg(&value, SPR_HID2, TRUE);
    value |= 0xA0000000;
    TRKAccessSpecialReg(&value, SPR_HID2, FALSE);
    value = 0;
    TRKAccessSpecialReg(&value, SPR_GQR0, FALSE);

    *size = 0;
    err = kNoError;

    for (reg = first; reg <= last && err == kNoError;
         reg++, *size += sizeof(u64)) {
        if (read) {
            TRKAccessPairedReg(pair, reg, read);
            err = TRKAppendBuffer1_ui64(buf, *(u64*)pair);
        } else {
            TRKReadBuffer1_ui64(buf, (u64*)pair);
            err = TRKAccessPairedReg(pair, reg, read);
        }
    }

    if (gTRKExceptionStatus.detected) {
        *size = 0;
        err = kExceptionInNub;
    }

    gTRKExceptionStatus = saved;
    return err;
}

void TRKPostInterruptEvent(void) {
    TRKEvent event;
    TRKEventType type;
    u32 inst;

    if (gTRKState.inputActivated) {
        gTRKState.inputActivated = FALSE;
        return;
    }

    switch (gTRKCPUState.ext1.exceptionID & 0xFFFF) {
    case EXCEPTION_PROGRAM:
    case EXCEPTION_TRACE:
        TRKTargetReadInstruction(&inst, gTRKCPUState.def.pc);

        if (inst == INST_TWUI_0) {
            type = kEventSupportRequest;
        } else {
            type = kEventException;
        }
        break;
    default:
        type = kEventBreakpoint;
        break;
    }

    TRKConstructEvent(&event, type);
    TRKPostEvent(&event);
}

static void TRKDoStepOnce(void) {
    gTRKStepStatus.active = TRUE;
    gTRKCPUState.ext1.msr |= MSR_SE;

    if (gTRKStepStatus.type == kStepIntoCount ||
        gTRKStepStatus.type == kStepOverCount) {
        gTRKStepStatus.count--;
    }

    gTRKState.stopped = FALSE;
}

static BOOL TRKIsStepDone(void) {
    BOOL done = TRUE;

    gTRKCPUState.ext1.msr &= ~MSR_SE;

    if (gTRKStepStatus.active &&
        (gTRKCPUState.ext1.exceptionID & 0xFFFF) == EXCEPTION_TRACE) {
        switch (gTRKStepStatus.type) {
        case kStepIntoCount:
            if (gTRKStepStatus.count > 0) {
                done = FALSE;
            }
            break;
        case kStepIntoRange:
            if (gTRKCPUState.def.pc >= gTRKStepStatus.start &&
                gTRKCPUState.def.pc <= gTRKStepStatus.end) {
                done = FALSE;
            }
            break;
        }
    }

    return done;
}

DSError TRKTargetInterrupt(TRKEvent* event) {
    DSError err = kNoError;

    switch (event->type) {
    case kEventException:
    case kEventBreakpoint:
        if (gTRKStepStatus.active) {
            if (TRKIsStepDone()) {
                gTRKStepStatus.active = FALSE;
            } else {
                TRKDoStepOnce();
            }
        }

        if (!gTRKStepStatus.active) {
            gTRKState.stopped = TRUE;
            err = TRKDoNotifyStopped(kDSNotifyStopped);
        }
        break;
    }

    return err;
}

void TRKTargetAddStopInfo(TRKMessageBuffer* buf) {
    TRKPacket packet;
    u32 inst;

    TRK_memset(&packet, 0, kPacketSize);

    packet.length = kPacketSize;
    packet.command = kDSNotifyStopped;
    packet.u.notify.pc = gTRKCPUState.def.pc;

    TRKTargetReadInstruction(&inst, gTRKCPUState.def.pc);

    packet.u.notify.instruction = inst;
    packet.u.notify.exceptionID = gTRKCPUState.ext1.exceptionID & 0xFFFF;

    TRKAppendBuffer_ui8(buf, (u8*)&packet, kPacketSize);
}

void TRKTargetAddExceptionInfo(TRKMessageBuffer* buf) {
    TRKPacket packet;
    u32 inst;

    TRK_memset(&packet, 0, kPacketSize);

    packet.length = kPacketSize;
    packet.command = kDSNotifyException;
    packet.u.notify.pc = gTRKExceptionStatus.pc;

    TRKTargetReadInstruction(&inst, gTRKExceptionStatus.pc);

    packet.u.notify.instruction = inst;
    packet.u.notify.exceptionID = gTRKExceptionStatus.exceptionID;

    TRKAppendBuffer_ui8(buf, (u8*)&packet, kPacketSize);
}

DSError TRKTargetSingleStep(u32 count, BOOL stepOver) {
    if (stepOver) {
        return kUnsupportedOption;
    }

    gTRKStepStatus.type = kStepIntoCount;
    gTRKStepStatus.count = count;
    TRKDoStepOnce();
    return kNoError;
}

DSError TRKTargetStepOutOfRange(u32 start, u32 end, BOOL stepOver) {
    if (stepOver) {
        return kUnsupportedOption;
    }

    gTRKStepStatus.type = kStepIntoRange;
    gTRKStepStatus.start = start;
    gTRKStepStatus.end = end;
    TRKDoStepOnce();
    return kNoError;
}

u32 TRKTargetGetPC(void) {
    return gTRKCPUState.def.pc;
}

DSError TRKTargetSupportRequest(void) {
    DSError err;
    TRKEvent event;
    TRKIOResult ioResult;
    u32 position;
    size_t* count;
    int command = gTRKCPUState.def.gpr[3];

    if (command != kDSReadFile && command != kDSWriteFile &&
        command != kDSOpenFile && command != kDSCloseFile &&
        command != kDSPositionFile) {
        TRKConstructEvent(&event, kEventBreakpoint);
        TRKPostEvent(&event);
        return kNoError;
    }

    if (command == kDSOpenFile) {
        err = HandleOpenFileSupportRequest(
            (const char*)gTRKCPUState.def.gpr[4], gTRKCPUState.def.gpr[5],
            (u32*)gTRKCPUState.def.gpr[6], &ioResult);

        if (ioResult == kDSIONoError && err != kNoError) {
            ioResult = kDSIOError;
        }

        gTRKCPUState.def.gpr[3] = ioResult;
    } else if (command == kDSCloseFile) {
        err = HandleCloseFileSupportRequest(gTRKCPUState.def.gpr[4], &ioResult);

        if (ioResult == kDSIONoError && err != kNoError) {
            ioResult = kDSIOError;
        }

        gTRKCPUState.def.gpr[3] = ioResult;
    } else if (command == kDSPositionFile) {
        position = *(u32*)gTRKCPUState.def.gpr[5];
        err = HandlePositionFileSupportRequest(gTRKCPUState.def.gpr[4],
                                               &position,
                                               gTRKCPUState.def.gpr[6],
                                               &ioResult);

        if (ioResult == kDSIONoError && err != kNoError) {
            ioResult = kDSIOError;
        }

        gTRKCPUState.def.gpr[3] = ioResult;
        *(u32*)gTRKCPUState.def.gpr[5] = position;
    } else {
        count = (size_t*)gTRKCPUState.def.gpr[5];
        err = TRKSuppAccessFile(gTRKCPUState.def.gpr[4],
                                (u8*)gTRKCPUState.def.gpr[6], count, &ioResult,
                                TRUE, command == kDSReadFile);

        if (ioResult == kDSIONoError && err != kNoError) {
            ioResult = kDSIOError;
        }

        gTRKCPUState.def.gpr[3] = ioResult;

        if (command == kDSReadFile) {
            TRK_flush_cache((void*)gTRKCPUState.def.gpr[6], *count);
        }
    }

    // Go on after the instruction that asked
    gTRKCPUState.def.pc += sizeof(u32);
    return err;
}

BOOL TRKTargetStopped(void) {
    return gTRKState.stopped;
}

void TRKTargetSetStopped(BOOL stopped) {
    gTRKState.stopped = stopped;
}

DSError TRKTargetStop(void) {
    TRKTargetSetStopped(TRUE);
    return kNoError;
}

void TRKTargetSetInputPendingPtr(volatile u8* ptr) {
    gTRKState.inputPending = ptr;
}
