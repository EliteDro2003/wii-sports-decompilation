#include <revolution/GX.h>
#include <revolution/OS.h>
#include <string.h>

static GXFifoObjImpl CPUFifo;
static GXFifoObjImpl GPFifo;

static GXBool CPGPLinked;
static OSThread* __GXCurrentThread;
static BOOL GXOverflowSuspendInProgress;
static GXBreakPtCallback BreakPointCB;
static void* __GXCurrentBP;
static u32 __GXOverflowCount;
static GXBool GPFifoReady;
static GXBool CPUFifoReady;

// The names of the inline functions in this file are guesses.

static inline void __GXWriteControl(void) {
    __cpReg[GX_CP_MMIO_CONTROL] = gxdt->cpCtrlReg;
}

static inline void __GXEnableFifoRead(void) {
    GX_CP_SET_CONTROL_READ_ENABLE(gxdt->cpCtrlReg, TRUE);
    __GXWriteControl();
}

static inline void __GXDisableFifoRead(void) {
    GX_CP_SET_CONTROL_READ_ENABLE(gxdt->cpCtrlReg, FALSE);
    __GXWriteControl();
}

static inline void __GXEnableFifoLink(void) {
    GX_CP_SET_CONTROL_LINK_ENABLE(gxdt->cpCtrlReg, TRUE);
    __GXWriteControl();
}

static inline void __GXDisableFifoLink(void) {
    GX_CP_SET_CONTROL_LINK_ENABLE(gxdt->cpCtrlReg, FALSE);
    __GXWriteControl();
}

static inline void __GXSetFifoInterrupts(GXBool overflow, GXBool underflow) {
    GX_CP_SET_CONTROL_OVERFLOW_INT(gxdt->cpCtrlReg, overflow);
    GX_CP_SET_CONTROL_UNDERFLOW_INT(gxdt->cpCtrlReg, underflow);
    __GXWriteControl();
}

static inline void __GXClearFifoInterrupts(GXBool overflow, GXBool underflow) {
    GX_CP_SET_CLEAR_OVERFLOW(gxdt->cpClearReg, overflow);
    GX_CP_SET_CLEAR_UNDERFLOW(gxdt->cpClearReg, underflow);
    __cpReg[GX_CP_MMIO_CLEAR] = gxdt->cpClearReg;
}

static inline void __GXDisableBreakPt(void) {
    GX_CP_SET_CONTROL_BREAKPOINT_ENABLE(gxdt->cpCtrlReg, FALSE);
    GX_CP_SET_CONTROL_BREAKPOINT_INT(gxdt->cpCtrlReg, FALSE);
    __GXWriteControl();
}

static inline void __GXWriteCPUFifoPtr(void) {
    u32 reg = 0;
    GX_PI_SET_FIFO_WRITE_PTR_ADDR(reg, (u32)CPUFifo.writePtr >> 5);
    __piReg[GX_PI_MMIO_FIFO_WRITE_PTR] = reg;
}

static inline void __GXWriteCPUFifo(void) {
    __piReg[GX_PI_MMIO_FIFO_BASE] = (u32)CPUFifo.base & 0x3FFFFFFF;
    __piReg[GX_PI_MMIO_FIFO_END] = (u32)CPUFifo.end & 0x3FFFFFFF;
    __GXWriteCPUFifoPtr();
}

// Read a 32-bit CP register
static inline u32 __GXReadCPReg(u32 id) {
    return __cpReg[id + 1] << 16 | __cpReg[id];
}

// Write one half of a 32-bit CP register
#define WRITE_CP_LO(id, val) __cpReg[id] = (u32)(val)
#define WRITE_CP_HI(id, val) __cpReg[(id) + 1] = (val) >> 16
#define WRITE_CP_PTR_HI(id, ptr) WRITE_CP_HI(id, (u32)(ptr) & 0x3FFFFFFF)

void GXCPInterruptHandler(s16 intr, OSContext* ctx) {
#pragma unused(intr)

    OSContext tempCtx;

    gxdt->cpStatReg = __cpReg[GX_CP_MMIO_STATUS];

    if (GX_CP_GET_CONTROL_UNDERFLOW_INT(gxdt->cpCtrlReg) &&
        GX_CP_GET_STATUS_UNDERFLOW(gxdt->cpStatReg)) {
        OSResumeThread(__GXCurrentThread);
        GXOverflowSuspendInProgress = FALSE;
        __GXClearFifoInterrupts(TRUE, TRUE);
        __GXSetFifoInterrupts(TRUE, FALSE);
    }

    if (GX_CP_GET_CONTROL_OVERFLOW_INT(gxdt->cpCtrlReg) &&
        GX_CP_GET_STATUS_OVERFLOW(gxdt->cpStatReg)) {
        __GXOverflowCount++;
        __GXSetFifoInterrupts(FALSE, TRUE);
        __GXClearFifoInterrupts(TRUE, FALSE);
        GXOverflowSuspendInProgress = TRUE;
        OSSuspendThread(__GXCurrentThread);
    }

    if (GX_CP_GET_CONTROL_BREAKPOINT_INT(gxdt->cpCtrlReg) &&
        GX_CP_GET_STATUS_BREAKPOINT(gxdt->cpStatReg)) {
        GX_CP_SET_CONTROL_BREAKPOINT_INT(gxdt->cpCtrlReg, FALSE);
        __GXWriteControl();

        if (BreakPointCB != NULL) {
            OSClearContext(&tempCtx);
            OSSetCurrentContext(&tempCtx);

            BreakPointCB();

            OSClearContext(&tempCtx);
            OSSetCurrentContext(ctx);
        }
    }
}

static inline void __GXInitFifoPtrs(GXFifoObj* fifo, void* readPtr,
                                    void* writePtr) {
    GXFifoObjImpl* impl = (GXFifoObjImpl*)fifo;
    BOOL enabled = OSDisableInterrupts();

    impl->readPtr = readPtr;
    impl->writePtr = writePtr;
    impl->count = (u8*)writePtr - (u8*)readPtr;

    if (impl->count < 0) {
        impl->count += impl->size;
    }

    OSRestoreInterrupts(enabled);
}

void GXInitFifoBase(GXFifoObj* fifo, void* base, u32 size) {
    GXFifoObjImpl* impl = (GXFifoObjImpl*)fifo;

    impl->base = base;
    impl->end = (u8*)base + size - sizeof(u32);
    impl->size = size;
    impl->count = 0;
    impl->hiWatermark = size - 0x4000;
    impl->loWatermark = size / 2 & ~0x1F;

    __GXInitFifoPtrs(fifo, base, base);
}

GXBool CPGPLinkCheck(void) {
    u32 same = 0;
    s32 cpuEndToGpBase;
    BOOL overlap;
    s32 cpuBaseToGpEnd;

    if (!CPUFifoReady || !GPFifoReady) {
        return FALSE;
    }

    if (CPUFifo.base == GPFifo.base) {
        same++;
    }

    if (CPUFifo.end == GPFifo.end) {
        same++;
    }

    if (same == 2) {
        return TRUE;
    }

    cpuEndToGpBase = (u8*)CPUFifo.end - (u8*)GPFifo.base;
    cpuBaseToGpEnd = (u8*)GPFifo.end - (u8*)CPUFifo.base;
    overlap = FALSE;

    if ((cpuEndToGpBase > 0 && cpuBaseToGpEnd > 0) ||
        (cpuEndToGpBase < 0 && cpuBaseToGpEnd < 0)) {
        overlap = TRUE;
    }

    if (overlap) {
        OSReport("CPUFifo: %08X - %08X\n", CPUFifo.base, CPUFifo.end);
        OSReport("GP Fifo: %08X - %08X\n", GPFifo.base, GPFifo.end);
    }

    return FALSE;
}

void GXSetCPUFifo(GXFifoObj* fifo) {
    GXFifoObjImpl* impl = (GXFifoObjImpl*)fifo;
    BOOL enabled = OSDisableInterrupts();

    if (impl == NULL) {
        CPUFifoReady = FALSE;
        CPGPLinked = FALSE;
        CPUFifo.gpFifo = FALSE;
        CPUFifo.cpuFifo = FALSE;
        OSRestoreInterrupts(enabled);
        return;
    }

    CPUFifo = *impl;
    CPUFifoReady = TRUE;
    CPUFifo.cpuFifo = TRUE;

    if (CPGPLinkCheck()) {
        CPGPLinked = TRUE;
        CPUFifo.gpFifo = TRUE;
        __GXWriteCPUFifo();
        __GXClearFifoInterrupts(TRUE, TRUE);
        __GXSetFifoInterrupts(TRUE, FALSE);
        __GXEnableFifoLink();
    } else {
        CPUFifo.gpFifo = FALSE;

        if (CPGPLinked) {
            __GXDisableFifoLink();
            CPGPLinked = FALSE;
        }

        __GXSetFifoInterrupts(FALSE, FALSE);
        __GXWriteCPUFifo();
    }

    PPCSync();
    OSRestoreInterrupts(enabled);
}

void GXSetGPFifo(GXFifoObj* fifo) {
    GXFifoObjImpl* impl = (GXFifoObjImpl*)fifo;
    BOOL enabled = OSDisableInterrupts();
    u32 reg;

    __GXDisableFifoRead();
    __GXSetFifoInterrupts(FALSE, FALSE);

    if (impl == NULL) {
        GPFifoReady = FALSE;
        CPGPLinked = FALSE;
        __GXDisableFifoLink();
        GPFifo.cpuFifo = FALSE;
        GPFifo.gpFifo = FALSE;
        OSRestoreInterrupts(enabled);
        return;
    }

    GPFifo = *impl;
    GPFifoReady = TRUE;
    GPFifo.gpFifo = TRUE;

    WRITE_CP_LO(GX_CP_MMIO_FIFO_BASE, GPFifo.base);
    WRITE_CP_LO(GX_CP_MMIO_FIFO_END, GPFifo.end);
    WRITE_CP_LO(GX_CP_MMIO_FIFO_COUNT, GPFifo.count);
    WRITE_CP_LO(GX_CP_MMIO_FIFO_WRITE_PTR, GPFifo.writePtr);
    WRITE_CP_LO(GX_CP_MMIO_FIFO_READ_PTR, GPFifo.readPtr);
    WRITE_CP_LO(GX_CP_MMIO_FIFO_HI_WATERMARK, GPFifo.hiWatermark);
    WRITE_CP_LO(GX_CP_MMIO_FIFO_LO_WATERMARK, GPFifo.loWatermark);
    WRITE_CP_PTR_HI(GX_CP_MMIO_FIFO_BASE, GPFifo.base);
    WRITE_CP_PTR_HI(GX_CP_MMIO_FIFO_END, GPFifo.end);
    WRITE_CP_HI(GX_CP_MMIO_FIFO_COUNT, GPFifo.count);
    WRITE_CP_PTR_HI(GX_CP_MMIO_FIFO_WRITE_PTR, GPFifo.writePtr);
    WRITE_CP_PTR_HI(GX_CP_MMIO_FIFO_READ_PTR, GPFifo.readPtr);
    WRITE_CP_HI(GX_CP_MMIO_FIFO_HI_WATERMARK, GPFifo.hiWatermark);
    WRITE_CP_HI(GX_CP_MMIO_FIFO_LO_WATERMARK, GPFifo.loWatermark);
    PPCSync();

    if (CPGPLinkCheck()) {
        CPGPLinked = TRUE;
        GPFifo.cpuFifo = TRUE;
        __GXSetFifoInterrupts(TRUE, FALSE);
        __GXEnableFifoLink();
    } else {
        CPGPLinked = FALSE;
        GPFifo.cpuFifo = FALSE;
        __GXSetFifoInterrupts(FALSE, FALSE);
        __GXDisableFifoLink();
    }

    reg = gxdt->cpCtrlReg;
    GX_CP_SET_CONTROL_BREAKPOINT_ENABLE(reg, FALSE);
    GX_CP_SET_CONTROL_BREAKPOINT_INT(reg, FALSE);
    __cpReg[GX_CP_MMIO_CONTROL] = reg;
    __GXWriteControl();
    __GXClearFifoInterrupts(TRUE, TRUE);
    __GXEnableFifoRead();

    OSRestoreInterrupts(enabled);
}

void __GXSaveFifo(void) {
    BOOL enabled = OSDisableInterrupts();

    if (CPUFifoReady) {
        u32 reg = __piReg[GX_PI_MMIO_FIFO_WRITE_PTR];
        CPUFifo.writePtr = OSPhysicalToCached(reg & 0x1FFFFFE0);
        CPUFifo.wrap = GX_PI_GET_FIFO_WRITE_PTR_WRAP(reg);
    }

    if (GPFifoReady) {
        GPFifo.readPtr =
            OSPhysicalToCached(__GXReadCPReg(GX_CP_MMIO_FIFO_READ_PTR));
        GPFifo.count = __GXReadCPReg(GX_CP_MMIO_FIFO_COUNT);
    }

    if (CPGPLinked) {
        CPUFifo.readPtr = GPFifo.readPtr;
        CPUFifo.count = GPFifo.count;
        GPFifo.writePtr = CPUFifo.writePtr;
        GPFifo.wrap = CPUFifo.wrap;
    } else if (CPUFifoReady) {
        CPUFifo.count = (u8*)CPUFifo.writePtr - (u8*)CPUFifo.readPtr;

        if (CPUFifo.count < 0) {
            CPUFifo.count += CPUFifo.size;
        }
    }

    OSRestoreInterrupts(enabled);
}

GXBool __GXIsGPFifoReady(void) {
    return GPFifoReady;
}

void GXGetGPStatus(GXBool* overhi, GXBool* underlow, GXBool* readIdle,
                   GXBool* cmdIdle, GXBool* brkpt) {
    gxdt->cpStatReg = __cpReg[GX_CP_MMIO_STATUS];
    *overhi = GX_CP_GET_STATUS_OVERFLOW(gxdt->cpStatReg);
    *underlow = GX_CP_GET_STATUS_UNDERFLOW(gxdt->cpStatReg);
    *readIdle = GX_CP_GET_STATUS_READ_IDLE(gxdt->cpStatReg);
    *cmdIdle = GX_CP_GET_STATUS_CMD_IDLE(gxdt->cpStatReg);
    *brkpt = GX_CP_GET_STATUS_BREAKPOINT(gxdt->cpStatReg);
}

BOOL GXGetCPUFifo(GXFifoObj* fifo) {
    if (!CPUFifoReady) {
        return FALSE;
    }

    GXFlush();
    __GXSaveFifo();
    *(GXFifoObjImpl*)fifo = CPUFifo;
    return TRUE;
}

BOOL GXGetGPFifo(GXFifoObj* fifo) {
    if (!GPFifoReady) {
        return FALSE;
    }

    __GXSaveFifo();
    *(GXFifoObjImpl*)fifo = GPFifo;
    return TRUE;
}

void GXGetFifoPtrs(const GXFifoObj* fifo, void** readPtr, void** writePtr) {
    const GXFifoObjImpl* impl = (const GXFifoObjImpl*)fifo;

    *readPtr = impl->readPtr;
    *writePtr = impl->writePtr;
}

u32 GXGetFifoCount(GXFifoObj* fifo) {
    return ((GXFifoObjImpl*)fifo)->count;
}

u8 GXGetFifoWrap(GXFifoObj* fifo) {
    return ((GXFifoObjImpl*)fifo)->wrap;
}

GXBreakPtCallback GXSetBreakPtCallback(GXBreakPtCallback callback) {
    GXBreakPtCallback old = BreakPointCB;
    BOOL enabled = OSDisableInterrupts();

    BreakPointCB = callback;

    OSRestoreInterrupts(enabled);
    return old;
}

void GXEnableBreakPt(void* breakPtr) {
    BOOL enabled = OSDisableInterrupts();

    __GXDisableFifoRead();

    WRITE_CP_LO(GX_CP_MMIO_FIFO_BREAK_PTR, breakPtr);
    WRITE_CP_PTR_HI(GX_CP_MMIO_FIFO_BREAK_PTR, breakPtr);

    __GXDisableBreakPt();

    GX_CP_SET_CONTROL_BREAKPOINT_ENABLE(gxdt->cpCtrlReg, TRUE);
    GX_CP_SET_CONTROL_BREAKPOINT_INT(gxdt->cpCtrlReg, TRUE);
    __GXWriteControl();

    __GXCurrentBP = breakPtr;
    __GXEnableFifoRead();

    OSRestoreInterrupts(enabled);
}

void GXDisableBreakPt(void) {
    BOOL enabled = OSDisableInterrupts();

    __GXDisableBreakPt();
    __GXCurrentBP = NULL;

    OSRestoreInterrupts(enabled);
}

void __GXFifoInit(void) {
    __OSSetInterruptHandler(OS_INTR_PI_CP, GXCPInterruptHandler);
    __OSUnmaskInterrupts(OS_INTR_MASK(OS_INTR_PI_CP));

    __GXCurrentThread = OSGetCurrentThread();
    GXOverflowSuspendInProgress = FALSE;

    memset(&CPUFifo, 0, sizeof(GXFifoObjImpl));
    memset(&GPFifo, 0, sizeof(GXFifoObjImpl));

    CPUFifoReady = FALSE;
    GPFifoReady = FALSE;
}

void __GXCleanGPFifo(void) {
    BOOL enabled;

    if (!GPFifoReady) {
        return;
    }

    enabled = OSDisableInterrupts();

    __GXDisableFifoRead();
    __GXSetFifoInterrupts(FALSE, FALSE);

    GPFifo.readPtr = GPFifo.writePtr;
    GPFifo.count = 0;

    WRITE_CP_LO(GX_CP_MMIO_FIFO_COUNT, GPFifo.count);
    WRITE_CP_LO(GX_CP_MMIO_FIFO_WRITE_PTR, GPFifo.writePtr);
    WRITE_CP_LO(GX_CP_MMIO_FIFO_READ_PTR, GPFifo.readPtr);
    WRITE_CP_HI(GX_CP_MMIO_FIFO_COUNT, GPFifo.count);
    WRITE_CP_PTR_HI(GX_CP_MMIO_FIFO_WRITE_PTR, GPFifo.writePtr);
    WRITE_CP_PTR_HI(GX_CP_MMIO_FIFO_READ_PTR, GPFifo.readPtr);
    PPCSync();

    if (CPGPLinked) {
        CPUFifo.readPtr = GPFifo.readPtr;
        CPUFifo.writePtr = GPFifo.writePtr;
        CPUFifo.count = GPFifo.count;

        __GXWriteCPUFifoPtr();
        __GXSetFifoInterrupts(TRUE, FALSE);
        __GXEnableFifoLink();
    }

    __GXDisableBreakPt();
    __GXCurrentBP = NULL;

    __GXClearFifoInterrupts(TRUE, TRUE);
    __GXEnableFifoRead();

    OSRestoreInterrupts(enabled);
}

OSThread* GXGetCurrentGXThread(void) {
    return __GXCurrentThread;
}
