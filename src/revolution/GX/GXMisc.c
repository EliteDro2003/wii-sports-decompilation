#include <revolution/GX.h>
#include <revolution/OS.h>

static GXDrawSyncCallback TokenCB;
static GXDrawDoneCallback DrawDoneCB;
static volatile GXBool DrawDone;
static OSThreadQueue FinishQueue;

void GXSetMisc(UNKWORD token, UNKWORD val) {
    switch (token) {
    case 0: {
        break;
    }

    case 1: {
        gxdt->SHORT_0x4 = val;
        gxdt->SHORT_0x0 = gxdt->SHORT_0x4 == 0;
        gxdt->lastWriteWasXF = TRUE;

        if (gxdt->SHORT_0x4 != 0) {
            gxdt->gxDirtyFlags |= GX_DIRTY_VCD;
        }
        break;
    }

    case 2: {
        gxdt->dlistSave = val != 0;
        break;
    }

    case 3: {
        gxdt->abortWait = val != 0;
        break;
    }
    }
}

void GXFlush(void) {
    if (gxdt->gxDirtyFlags != 0) {
        __GXSetDirtyState();
    }

    WGPIPE.i = 0;
    WGPIPE.i = 0;
    WGPIPE.i = 0;
    WGPIPE.i = 0;
    WGPIPE.i = 0;
    WGPIPE.i = 0;
    WGPIPE.i = 0;
    WGPIPE.i = 0;

    PPCSync();
}

void GXResetWriteGatherPipe(void) {
    while (PPCMfwpar() & 1) {
        ;
    }

    PPCMtwpar(GX_WGPIPE_PHYS_ADDR);
}

// The names of the static functions below are guesses.

static inline u32 __GXReadMemCounter(void) {
    u32 hi;
    u32 prevHi;
    u32 lo;

    hi = __memReg[GX_MEM_MMIO_COUNTER_HI];

    do {
        prevHi = hi;
        lo = __memReg[GX_MEM_MMIO_COUNTER_LO];
        hi = __memReg[GX_MEM_MMIO_COUNTER_HI];
    } while (hi != prevHi);

    return hi << 16 | lo;
}

static inline void __GXWaitTicks(u32 ticks) {
    OSTime start = OSGetTime();

    while (OSGetTime() - start <= ticks) {
        ;
    }
}

static inline void __GXWaitMemIdle(u32 ticks) {
    u32 count;
    u32 prevCount;

    count = __GXReadMemCounter();

    do {
        prevCount = count;
        __GXWaitTicks(ticks);
        count = __GXReadMemCounter();
    } while (count != prevCount);
}

void __GXAbort(void) {
    if (gxdt->abortWait && __GXIsGPFifoReady()) {
        __GXWaitMemIdle(8);
    }

    PI_HW_REGS[PI_REG_0x18] = 1;
    __GXWaitTicks(50);
    PI_HW_REGS[PI_REG_0x18] = 0;
    __GXWaitTicks(5);
}

void GXAbortFrame(void) {
    __GXAbort();

    if (__GXIsGPFifoReady()) {
        __GXCleanGPFifo();
        __GXInitRevisionBits();
        gxdt->gxDirtyFlags = 0;
        GXFlush();
    }
}

void GXSetDrawSync(u16 token) {
    BOOL enabled;
    u32 reg;

    enabled = OSDisableInterrupts();

    reg = GX_BP_REG_PETOKENINT << GX_BP_OPCODE_SHIFT | token;
    GX_BP_LOAD_REG(reg);

    GX_BP_SET_PETOKEN_TOKEN(reg, token);
    GX_BP_SET_OPCODE(reg, GX_BP_REG_PETOKEN);
    GX_BP_LOAD_REG(reg);

    GXFlush();
    OSRestoreInterrupts(enabled);

    gxdt->lastWriteWasXF = FALSE;
}

static inline void __GXSetDrawDone(void) {
    BOOL enabled = OSDisableInterrupts();

    GX_BP_LOAD_REG(GX_BP_REG_DRAWDONE << GX_BP_OPCODE_SHIFT | 2);
    GXFlush();
    DrawDone = FALSE;

    OSRestoreInterrupts(enabled);
}

static inline void __GXWaitDrawDone(void) {
    BOOL enabled = OSDisableInterrupts();

    while (!DrawDone) {
        OSSleepThread(&FinishQueue);
    }

    OSRestoreInterrupts(enabled);
}

void GXDrawDone(void) {
    __GXSetDrawDone();
    __GXWaitDrawDone();
}

void GXPixModeSync(void) {
    GX_BP_LOAD_REG(gxdt->zControl);
    gxdt->lastWriteWasXF = FALSE;
}

void GXPokeAlphaMode(GXCompare func, u8 threshold) {
    __peReg[GX_PE_MMIO_ALPHAMODE] = func << 8 | threshold;
}

void GXPokeAlphaRead(u32 mode) {
    u32 reg = 0;
    GX_PE_SET_ALPHAREAD_MODE(reg, mode);
    reg |= 4;
    __peReg[GX_PE_MMIO_ALPHAREAD] = reg;
}

void GXPokeAlphaUpdate(GXBool enable) {
    u32 reg = __peReg[GX_PE_MMIO_BLENDMODE];
    GX_BP_SET_BLENDMODE_ALPHA_UPDATE(reg, enable);
    __peReg[GX_PE_MMIO_BLENDMODE] = reg;
}

void GXPokeBlendMode(GXBlendMode mode, GXBlendFactor src, GXBlendFactor dst,
                     GXLogicOp op) {
    u32 reg = __peReg[GX_PE_MMIO_BLENDMODE];
    GX_BP_SET_BLENDMODE_BLEND_ENABLE(reg, mode == GX_BM_BLEND ||
                                              mode == GX_BM_SUBTRACT);
    GX_BP_SET_BLENDMODE_SUBTRACT(reg, mode == GX_BM_SUBTRACT);
    GX_BP_SET_BLENDMODE_LOGIC_OP_ENABLE(reg, mode == GX_BM_LOGIC);
    GX_BP_SET_BLENDMODE_LOGIC_MODE(reg, op);
    GX_BP_SET_BLENDMODE_SRC_FACTOR(reg, src);
    GX_BP_SET_BLENDMODE_DST_FACTOR(reg, dst);
    GX_BP_SET_OPCODE(reg, GX_BP_REG_BLENDMODE);
    __peReg[GX_PE_MMIO_BLENDMODE] = reg;
}

void GXPokeColorUpdate(GXBool enable) {
    u32 reg = __peReg[GX_PE_MMIO_BLENDMODE];
    GX_BP_SET_BLENDMODE_COLOR_UPDATE(reg, enable);
    __peReg[GX_PE_MMIO_BLENDMODE] = reg;
}

void GXPokeDstAlpha(GXBool enable, u8 alpha) {
    u32 reg = 0;
    GX_BP_SET_DSTALPHA_ALPHA(reg, alpha);
    GX_BP_SET_DSTALPHA_ENABLE(reg, enable);
    __peReg[GX_PE_MMIO_DSTALPHA] = reg;
}

void GXPokeDither(GXBool enable) {
    u32 reg = __peReg[GX_PE_MMIO_BLENDMODE];
    GX_BP_SET_BLENDMODE_DITHER(reg, enable);
    __peReg[GX_PE_MMIO_BLENDMODE] = reg;
}

void GXPokeZMode(GXBool enableTest, GXCompare func, GXBool enableUpdate) {
    u32 reg = 0;
    GX_BP_SET_ZMODE_TEST_ENABLE(reg, enableTest);
    GX_BP_SET_ZMODE_COMPARE(reg, func);
    GX_BP_SET_ZMODE_UPDATE_ENABLE(reg, enableUpdate);
    __peReg[GX_PE_MMIO_ZMODE] = reg;
}

GXDrawSyncCallback GXSetDrawSyncCallback(GXDrawSyncCallback callback) {
    GXDrawSyncCallback old = TokenCB;
    BOOL enabled = OSDisableInterrupts();

    TokenCB = callback;

    OSRestoreInterrupts(enabled);
    return old;
}

void GXTokenInterruptHandler(s16 intr, OSContext* ctx) {
#pragma unused(intr)

    OSContext tempCtx;
    u16 token = __peReg[GX_PE_MMIO_TOKEN];
    u32 reg;

    if (TokenCB != NULL) {
        OSClearContext(&tempCtx);
        OSSetCurrentContext(&tempCtx);

        TokenCB(token);

        OSClearContext(&tempCtx);
        OSSetCurrentContext(ctx);
    }

    reg = __peReg[GX_PE_MMIO_INTSTATUS];
    reg |= GX_PE_INTSTATUS_TOKEN;
    __peReg[GX_PE_MMIO_INTSTATUS] = reg;
}

GXDrawDoneCallback GXSetDrawDoneCallback(GXDrawDoneCallback callback) {
    GXDrawDoneCallback old = DrawDoneCB;
    BOOL enabled = OSDisableInterrupts();

    DrawDoneCB = callback;

    OSRestoreInterrupts(enabled);
    return old;
}

void GXFinishInterruptHandler(s16 intr, OSContext* ctx) {
#pragma unused(intr)

    OSContext tempCtx;
    u32 reg;

    reg = __peReg[GX_PE_MMIO_INTSTATUS];
    reg |= GX_PE_INTSTATUS_FINISH;
    __peReg[GX_PE_MMIO_INTSTATUS] = reg;

    DrawDone = TRUE;

    if (DrawDoneCB != NULL) {
        OSClearContext(&tempCtx);
        OSSetCurrentContext(&tempCtx);

        DrawDoneCB();

        OSClearContext(&tempCtx);
        OSSetCurrentContext(ctx);
    }

    OSWakeupThread(&FinishQueue);
}

void __GXPEInit(void) {
    u32 reg;

    __OSSetInterruptHandler(OS_INTR_PI_PE_TOKEN, GXTokenInterruptHandler);
    __OSSetInterruptHandler(OS_INTR_PI_PE_FINISH, GXFinishInterruptHandler);
    OSInitThreadQueue(&FinishQueue);
    __OSUnmaskInterrupts(OS_INTR_MASK(OS_INTR_PI_PE_TOKEN));
    __OSUnmaskInterrupts(OS_INTR_MASK(OS_INTR_PI_PE_FINISH));

    reg = __peReg[GX_PE_MMIO_INTSTATUS];
    reg |= GX_PE_INTSTATUS_TOKEN_ENABLE | GX_PE_INTSTATUS_FINISH_ENABLE |
           GX_PE_INTSTATUS_TOKEN | GX_PE_INTSTATUS_FINISH;
    __peReg[GX_PE_MMIO_INTSTATUS] = reg;
}
