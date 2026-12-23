#ifndef METROTRK_DEBUGGER_PROCESSOR_TARGIMPL_H
#define METROTRK_DEBUGGER_PROCESSOR_TARGIMPL_H
#include <types.h>

#include <MetroTRK/debugger/Portable/dserror.h>
#include <MetroTRK/debugger/Portable/msgbuf.h>
#include <MetroTRK/debugger/Portable/nubevent.h>
#ifdef __cplusplus
extern "C" {
#endif

// Names of the types and of the members here are guesses

// General registers and what goes with them. The debugger reads and writes
// these as one block.
typedef struct TRKDefaultRegs {
    u32 gpr[32]; // at 0x0
    u32 pc;      // at 0x80
    u32 lr;      // at 0x84
    u32 cr;      // at 0x88
    u32 ctr;     // at 0x8C
    u32 xer;     // at 0x90
} TRKDefaultRegs;

typedef struct TRKFloatRegs {
    u64 fpr[32]; // at 0x0
    u64 fpscr;   // at 0x100
    u64 fpecr;   // at 0x108
} TRKFloatRegs;

typedef struct TRKExtended1Regs {
    u32 sr[16];      // at 0x0
    u32 tbl;         // at 0x40
    u32 tbu;         // at 0x44
    u32 hid0;        // at 0x48
    u32 hid1;        // at 0x4C
    u32 msr;         // at 0x50
    u32 pvr;         // at 0x54
    u32 ibat[8];     // at 0x58
    u32 dbat[8];     // at 0x78
    u32 miss[7];     // at 0x98
    u32 sdr1;        // at 0xB4
    u32 dar;         // at 0xB8
    u32 dsisr;       // at 0xBC
    u32 sprg[4];     // at 0xC0
    u32 dec;         // at 0xD0
    u32 iabr;        // at 0xD4
    u32 ear;         // at 0xD8
    u32 dabr;        // at 0xDC
    u32 pmc[4];      // at 0xE0
    u32 sia;         // at 0xF0
    u32 mmcr[2];     // at 0xF4
    u32 thrm[3];     // at 0xFC
    u32 ictc;        // at 0x108
    u32 l2cr;        // at 0x10C
    u32 unused[16];  // at 0x110
    u32 exceptionID; // at 0x150
    u32 gqr[8];      // at 0x154
    u32 hid2;        // at 0x174
    u32 wpar;        // at 0x178
    u32 dmaU;        // at 0x17C
    u32 dmaL;        // at 0x180
} TRKExtended1Regs;

typedef struct TRKExtended2Regs {
    u32 ps[32][2]; // at 0x0
} TRKExtended2Regs;

// The state of the program that is debugged
typedef struct TRKCPUState {
    TRKDefaultRegs def;       // at 0x0
    TRKFloatRegs fp;          // at 0x98
    TRKExtended1Regs ext1;    // at 0x1A8
    u32 UNK_0x32C;            // at 0x32C
    TRKExtended2Regs ext2;    // at 0x330
} TRKCPUState;

// The state of the nub
typedef struct TRKState {
    u32 gpr[32];               // at 0x0
    u32 lr;                    // at 0x80
    u32 ctr;                   // at 0x84
    u32 xer;                   // at 0x88
    u32 msr;                   // at 0x8C
    u32 dar;                   // at 0x90
    u32 dsisr;                 // at 0x94
    BOOL stopped;              // at 0x98
    BOOL inputActivated;       // at 0x9C
    volatile u8* inputPending; // at 0xA0
} TRKState;

extern TRKCPUState gTRKCPUState;
extern TRKState gTRKState;

DSError TRKValidMemory32(const void* addr, size_t size, BOOL write);
DSError TRKTargetAccessMemory(void* data, u32 addr, size_t* size,
                              BOOL userSpace, BOOL read);
DSError TRKTargetReadInstruction(void* data, u32 addr);
DSError TRKTargetAccessDefault(u32 first, u32 last, TRKMessageBuffer* buf,
                               size_t* size, BOOL read);
DSError TRKTargetAccessFP(u32 first, u32 last, TRKMessageBuffer* buf,
                          size_t* size, BOOL read);
DSError TRKTargetAccessExtended1(u32 first, u32 last, TRKMessageBuffer* buf,
                                 size_t* size, BOOL read);
DSError TRKTargetAccessExtended2(u32 first, u32 last, TRKMessageBuffer* buf,
                                 size_t* size, BOOL read);
void TRKPostInterruptEvent(void);
DSError TRKTargetInterrupt(TRKEvent* event);
void TRKTargetAddStopInfo(TRKMessageBuffer* buf);
void TRKTargetAddExceptionInfo(TRKMessageBuffer* buf);
DSError TRKTargetSingleStep(u32 count, BOOL stepOver);
DSError TRKTargetStepOutOfRange(u32 start, u32 end, BOOL stepOver);
u32 TRKTargetGetPC(void);
DSError TRKTargetSupportRequest(void);
BOOL TRKTargetStopped(void);
void TRKTargetSetStopped(BOOL stopped);
DSError TRKTargetStop(void);
void TRKTargetSetInputPendingPtr(volatile u8* ptr);

void WriteFPSCR(register u64* value);
void ReadFPSCR(register u64* value);
void TRKInterruptHandlerEnableInterrupts(void);
void TRKSwapAndGo(void);
void TRKExceptionHandler(void);
void TRKInterruptHandler(void);
void TRK_ppc_memcpy(register void* dst, register const void* src,
                    register int n, register u32 dstMsr, register u32 srcMsr);
void __TRK_set_MSR(register u32 msr);
u32 __TRK_get_MSR(void);

#ifdef __cplusplus
}
#endif
#endif
