#include <MetroTRK.h>

#include <MetroTRK/gamedev/gdev_cc.h>

#include <revolution/BASE.h>
#include <revolution/OS.h>

// Which driver to use. The names are guesses.
typedef enum { kHardwareNdev = 1, kHardwareBBA } TRKHardware;

// Names of the members are guesses
typedef struct DBCommTable {
    int (*initialize)(volatile u8** pendingFlag,
                      OSInterruptHandler handler); // at 0x0
    int (*initInterrupts)(void);                   // at 0x4
    int (*shutdown)(void);                         // at 0x8
    int (*peek)(void);                             // at 0xC
    int (*read)(void* dst, u32 n);                 // at 0x10
    int (*write)(const u8* src, int n);            // at 0x14
    int (*open)(void);                             // at 0x18
    int (*close)(void);                            // at 0x1C
    int (*preContinue)(void);                      // at 0x20
    int (*postStop)(void);                         // at 0x24
} DBCommTable;

DBCommTable gDBCommTable = {NULL, NULL, NULL, NULL, NULL,
                            NULL, NULL, NULL, NULL, NULL};

u8 TRK_Use_BBA;

void TRKEXICallBack(s16 intr, OSContext* ctx) {
#pragma unused(intr)
    OSEnableScheduler();
    TRKLoadContext(ctx, 0x500);
}

int InitMetroTRKCommTable(int hardware) {
    OSReport("Devkit set to : %ld\n", hardware);
    OSReport("MetroTRK : Sizeof Reply - %ld bytes\n", sizeof(TRKPacket));

    TRK_Use_BBA = FALSE;

    if (hardware == kHardwareBBA) {
        OSReport("MetroTRK : Set to BBA\n");
        TRK_Use_BBA = TRUE;

        gDBCommTable.initialize = udp_cc_initialize;
        gDBCommTable.open = udp_cc_open;
        gDBCommTable.close = udp_cc_close;
        gDBCommTable.read = udp_cc_read;
        gDBCommTable.write = udp_cc_write;
        gDBCommTable.shutdown = udp_cc_shutdown;
        gDBCommTable.peek = udp_cc_peek;
        gDBCommTable.preContinue = udp_cc_pre_continue;
        gDBCommTable.postStop = udp_cc_post_stop;
        gDBCommTable.initInterrupts = NULL;
        return 0;
    }

    if (hardware == kHardwareNdev) {
        OSReport("MetroTRK : Set to NDEV hardware\n");

        gDBCommTable.initialize = gdev_cc_initialize;
        gDBCommTable.open = gdev_cc_open;
        gDBCommTable.close = gdev_cc_close;
        gDBCommTable.read = gdev_cc_read;
        gDBCommTable.write = gdev_cc_write;
        gDBCommTable.shutdown = gdev_cc_shutdown;
        gDBCommTable.peek = gdev_cc_peek;
        gDBCommTable.preContinue = gdev_cc_pre_continue;
        gDBCommTable.postStop = gdev_cc_post_stop;
        gDBCommTable.initInterrupts = gdev_cc_initinterrupts;
        return 0;
    }

    OSReport("MetroTRK : Set to UNKNOWN hardware. (%ld)\n", hardware);
    OSReport("MetroTRK : Invalid hardware ID passed from OS\n");
    OSReport("MetroTRK : Defaulting to GDEV Hardware\n");
    return 1;
}

DSError TRKInitializeIntDrivenUART(u32 baudRate, u32 stopBits, u32 parity,
                                   volatile u8** pendingFlag) {
#pragma unused(baudRate)
#pragma unused(stopBits)
#pragma unused(parity)
    gDBCommTable.initialize(pendingFlag, TRKEXICallBack);
    gDBCommTable.open();
    return kNoError;
}

void EnableEXI2Interrupts(void) {
    if (!TRK_Use_BBA && gDBCommTable.initInterrupts != NULL) {
        gDBCommTable.initInterrupts();
    }
}

int TRKPollUART(void) {
    return gDBCommTable.peek();
}

UARTError TRKReadUARTN(void* dst, size_t n) {
    return gDBCommTable.read(dst, n) == 0 ? kUARTNoError : kUARTFailed;
}

UARTError TRKWriteUARTN(const void* src, size_t n) {
    return gDBCommTable.write(src, n) == 0 ? kUARTNoError : kUARTFailed;
}

void ReserveEXI2Port(void) {
    gDBCommTable.postStop();
}

void UnreserveEXI2Port(void) {
    gDBCommTable.preContinue();
}

void TRK_board_display(const char* str) {
    OSReport("%s\n", str);
}

void InitializeProgramEndTrap(void) {
    // Not an instruction, so that a program that ends stops in the debugger
    static const u32 EndofProgramInstruction = 0x00454E44; // "END"

    u8* halt = (u8*)PPCHalt;

    TRK_memcpy(halt + 4, &EndofProgramInstruction, sizeof(EndofProgramInstruction));
    ICInvalidateRange(halt + 4, sizeof(EndofProgramInstruction));
    DCFlushRange(halt + 4, sizeof(EndofProgramInstruction));
}

asm void TRKLoadContext(OSContext* ctx, u32 exception) {
    // clang-format off
    nofralloc

    lwz r0, 0x0(r3)
    lwz r1, 0x4(r3)
    lwz r2, 0x8(r3)
    lhz r5, 0x1a2(r3)
    rlwinm. r6, r5, 0, 30, 30
    beq lbl_0
    rlwinm r5, r5, 0, 31, 29
    sth r5, 0x1a2(r3)
    lmw r5, 0x14(r3)
    b lbl_1

lbl_0:
    lmw r13, 0x34(r3)

lbl_1:
    mr r31, r3
    mr r3, r4
    lwz r4, 0x80(r31)
    mtcrf 0xFF, r4
    lwz r4, 0x84(r31)
    mtlr r4
    lwz r4, 0x88(r31)
    mtctr r4
    lwz r4, 0x8c(r31)
    mtxer r4
    mfmsr r4
    rlwinm r4, r4, 0, 17, 15
    rlwinm r4, r4, 0, 31, 29
    mtmsr r4
    mtsprg 1, r2
    lwz r4, 0xc(r31)
    mtsprg 2, r4
    lwz r4, 0x10(r31)
    mtsprg 3, r4
    lwz r2, 0x198(r31)
    lwz r4, 0x19c(r31)
    lwz r31, 0x7c(r31)
    b TRKInterruptHandler
    // clang-format on
}

asm void TRKUARTInterruptHandler(void) {
    // clang-format off
    nofralloc

    blr
    // clang-format on
}
