#include <revolution/NdevExi2AD.h>
#include <revolution/OS.h>

static u32 __DBRecvDataSize;
static u32 __DBRecvMail;
static u8 __DBEXIInputFlag;
static OSInterruptHandler __DBDbgCallback;
static OSInterruptHandler __DBMtrCallback;

static u8 __DBReadUSB_CSR(void);
static void __DBWaitForSendMail(void);

void __DBMtrHandler(s16 type, OSContext* ctx) {
    __DBEXIInputFlag = TRUE;

    if (__DBMtrCallback != NULL)
        __DBMtrCallback(0, ctx);
}

void __DBIntrHandler(s16 type, OSContext* ctx) {
    PI_HW_REGS[PI_INTSR] = PI_INTSR_DEBUG;
    if (__DBDbgCallback != NULL)
        __DBDbgCallback(type, ctx);
}

static void __DBCheckMailBox(void) {
    u8 csr = __DBReadUSB_CSR();
    if (!(csr & 0x8)) {
        u32 mail;
        __DBReadMailbox(&mail);
        if (ODEMUIsValidMail(mail)) {
            __DBRecvMail = mail;
            __DBRecvDataSize = ODEMUGetSize(mail);
            __DBEXIInputFlag = TRUE;
        }
    }
}

static u8 __DBReadUSB_CSR(void) {
    u8 val;
    __DBEXIReadReg(0x34000000, &val, sizeof(val));
    return val;
}

void DBInitComm(u8** flagOut, OSInterruptHandler handler) {
    BOOL enabled = OSDisableInterrupts();

    *flagOut = &__DBEXIInputFlag;
    __DBMtrCallback = handler;
    __DBEXIInit();

    OSRestoreInterrupts(enabled);
}

// NOTE: Not matching yet. The original loads the interrupt number last. Tried:
// volatile, locals, inline setters, other compiler versions, other parameter
// types for __OSSetInterruptHandler. It matches with -opt level=1 and with the
// Wii 1.0 compilers, but then four other functions do not. match.py permute
// found nothing: every form gives the same code. Also without effect: blocks and
// labels around the store or the call, the store inside the call's arguments, an
// unprototyped call, and a callback that is volatile or not static. The function
// sits between others that use the same statics, so it is not another file.
// Round 6: the cause is the scheduling run before register colouring, which the
// compiler does from optimization level 2 on. There `li r3, 0x19` depends on
// nothing, so it goes ahead of the store, and the address of __DBMtrHandler can
// no longer share r3. Levels 0 and 1 schedule only after colouring and match.
// `#pragma scheduling once` and `scheduling 603` around the function leave 2
// lines (the store, then li, then addi r4). No file-wide flag matches this
// function and keeps the others (77 tried: levels, -opt switches, -inline, -ipa,
// -proc, -schedule). Without effect in the source (31 forms): return at the end,
// do-while (0), if (1), for with break, switch, goto to the next line, a
// ternary, an inline helper for each part of the function, the old handler in
// an unused local, a void cast. A local of type OSInterruptType keeps the
// number in r31 and shifts the mask at run time.
// Round 7: one dead instruction in the block of the store, before the first
// scheduling run, gives the original. Two forms make one and match the whole
// unit, but both hold code that does nothing, so they are not used: the store
// and the call in a loop of one pass, or both old masks saved through a moving
// pointer (*prev++ = ...) into a local array that nobody reads.
void DBInitInterrupts(void) {
    __OSMaskInterrupts(OS_INTR_MASK(OS_INTR_EXI_2_EXI) |
                       OS_INTR_MASK(OS_INTR_EXI_2_TC));
    __OSMaskInterrupts(OS_INTR_MASK(OS_INTR_PI_DEBUG));
    __DBDbgCallback = __DBMtrHandler;
    __OSSetInterruptHandler(OS_INTR_PI_DEBUG, __DBIntrHandler);
    __OSUnmaskInterrupts(OS_INTR_MASK(OS_INTR_PI_DEBUG));
}

u32 DBQueryData(void) {
    __DBEXIInputFlag = FALSE;

    if (__DBRecvDataSize == 0) {
        BOOL enabled = OSDisableInterrupts();
        __DBCheckMailBox();
        OSRestoreInterrupts(enabled);
    }

    return __DBRecvDataSize;
}

BOOL DBRead(void* dst, u32 size) {
    BOOL enabled = OSDisableInterrupts();

    __DBRead(ODEMUGetPc2NngcOffset(__DBRecvMail) + 0x1000, dst,
             ROUND_UP(size, 4));
    __DBRecvDataSize = 0;
    __DBEXIInputFlag = FALSE;

    OSRestoreInterrupts(enabled);

    return FALSE;
}

BOOL DBWrite(const void* src, u32 size) {
    static u8 l_byOffsetCounter = 128;

    BOOL enabled = OSDisableInterrupts();

    u32 ofs, mail;

    __DBWaitForSendMail();

    ofs = 0;
    if (!(++l_byOffsetCounter & 0x1)) {
        ofs = 0;
    } else {
        ofs = 0x800;
    }

    while (__DBWrite(ofs, src, ROUND_UP(size, 4)) == 0) {
    }

    __DBWaitForSendMail();

    mail = ODEMUGenMailData(l_byOffsetCounter, size);
    while (__DBWriteMailbox(mail) == 0) {
    }

    __DBWaitForSendMail();

    OSRestoreInterrupts(enabled);

    return FALSE;
}

static void __DBWaitForSendMail(void) {
    while (__DBReadUSB_CSR() & 0x4) {
    }
}

void DBOpen(void) {}

void DBClose(void) {}
