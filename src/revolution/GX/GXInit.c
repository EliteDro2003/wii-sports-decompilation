#include <revolution/BASE.h>
#include <revolution/GX.h>
#include <revolution/OS.h>
#include <revolution/VI.h>

const char* __GXVersion =
    "<< RVL_SDK - GX \trelease build: Nov 30 2006 03:30:39 (0x4199_60831) >>";

static u8 DefaultTexData[] ALIGN(32) = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static GXVtxAttrFmtList GXDefaultVATList[] = {
    {GX_VA_POS, GX_POS_XYZ, GX_F32, 0},
    {GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0},
    {GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0},
    {GX_VA_CLR1, GX_CLR_RGBA, GX_RGBA8, 0},
    {GX_VA_TEX0, GX_TEX_ST, GX_F32, 0},
    {GX_VA_TEX1, GX_TEX_ST, GX_F32, 0},
    {GX_VA_TEX2, GX_TEX_ST, GX_F32, 0},
    {GX_VA_TEX3, GX_TEX_ST, GX_F32, 0},
    {GX_VA_TEX4, GX_TEX_ST, GX_F32, 0},
    {GX_VA_TEX5, GX_TEX_ST, GX_F32, 0},
    {GX_VA_TEX6, GX_TEX_ST, GX_F32, 0},
    {GX_VA_TEX7, GX_TEX_ST, GX_F32, 0},
    {GX_VA_NULL, 0, 0, 0}};

static f32 GXDefaultProjData[] = {1.0f,  0.0f,  1.0f, 0.0f,
                                  -1.0f, -2.0f, 0.0f, 0.0f};

// Even and odd TMEM address of the eight regions in each group
static u32 GXTexRegionAddrTable[] = {
    0x00000, 0x10000, 0x20000, 0x30000, 0x40000, 0x50000, 0x60000, 0x70000,
    0x08000, 0x18000, 0x28000, 0x38000, 0x48000, 0x58000, 0x68000, 0x78000,
    0x00000, 0x90000, 0x20000, 0xB0000, 0x40000, 0x98000, 0x60000, 0xB8000,
    0x80000, 0x10000, 0xA0000, 0x30000, 0x88000, 0x50000, 0xA8000, 0x70000,
    0x00000, 0x90000, 0x20000, 0xB0000, 0x40000, 0x90000, 0x60000, 0xB0000,
    0x80000, 0x10000, 0xA0000, 0x30000, 0x80000, 0x50000, 0xA0000, 0x70000};

BOOL __GXShutdown(BOOL final, u32 event);

static OSShutdownFunctionInfo GXShutdownFuncInfo = {__GXShutdown, 127, NULL,
                                                    NULL};

static GXFifoObj FifoObj;
static GXData gxData;
GXData* const __GXData = &gxData;

volatile u32* __piReg = NULL;
volatile u16* __cpReg = NULL;
volatile u16* __peReg = NULL;
volatile u16* __memReg = NULL;

GXTexRegion* __GXDefaultTexRegionCallback(const GXTexObj* obj, GXTexMapID map) {
    GXTexFmt fmt = GXGetTexObjFmt(obj);
    GXBool mipmap = GXGetTexObjMipMap(obj);

    map = (GXTexMapID)((s32)map % 8);

    switch (fmt) {
    case GX_TF_RGBA8: {
        if (mipmap) {
            return &gxdt->texRegions2[map];
        }

        return &gxdt->texRegions1[map];
    }

    case GX_TF_C4:
    case GX_TF_C8:
    case GX_TF_C14X2: {
        return &gxdt->texRegions0[map];
    }

    default: {
        if (mipmap) {
            return &gxdt->texRegions1[map];
        }

        return &gxdt->texRegions0[map];
    }
    }
}

GXTlutRegion* __GXDefaultTlutRegionCallback(u32 id) {
    if (id >= 20) {
        return NULL;
    }

    return &gxdt->tlutRegions[id];
}

// The name of this function is a guess. GXMisc has the same one.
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

BOOL __GXShutdown(BOOL final, u32 event) {
#pragma unused(event)

    static u32 peCount;
    static OSTime time;
    static BOOL calledOnce = FALSE;

    u32 newCount;
    OSTime now;

    if (!final) {
        if (!calledOnce) {
            peCount = __GXReadMemCounter();
            time = OSGetTime();
            calledOnce = TRUE;
            return FALSE;
        }

        now = OSGetTime();
        newCount = __GXReadMemCounter();

        if (now - time < 10) {
            return FALSE;
        }

        if (newCount != peCount) {
            peCount = newCount;
            time = now;
            return FALSE;
        }
    } else {
        GXSetBreakPtCallback(NULL);
        GXSetDrawSyncCallback(NULL);
        GXSetDrawDoneCallback(NULL);

        WGPIPE.i = 0;
        WGPIPE.i = 0;
        WGPIPE.i = 0;
        WGPIPE.i = 0;
        WGPIPE.i = 0;
        WGPIPE.i = 0;
        WGPIPE.i = 0;
        WGPIPE.i = 0;
        PPCSync();

        __cpReg[GX_CP_MMIO_CONTROL] = 0;
        __cpReg[GX_CP_MMIO_CLEAR] = 3;

        gxdt->abortWait = TRUE;
        __GXAbort();
    }

    return TRUE;
}

void __GXInitRevisionBits(void) {
    u32 i;

    for (i = 0; i < GX_MAX_VTXFMT; i++) {
        GX_CP_SET_VAT_GROUP0_BYTEDEQUANT(gxdt->vatA[i], TRUE);
        // Unknown bit
        gxdt->vatB[i] = GX_BITSET(gxdt->vatB[i], 0, 1, TRUE);
        GX_CP_LOAD_REG(GX_CP_REG_VAT_GROUP1 | i, gxdt->vatB[i]);
    }

    // The fields of these registers are unknown
    {
        u32 reg = 0;
        reg = GX_BITSET(reg, 31, 1, TRUE);
        reg = GX_BITSET(reg, 30, 1, TRUE);
        reg = GX_BITSET(reg, 29, 1, TRUE);
        reg = GX_BITSET(reg, 28, 1, TRUE);
        reg = GX_BITSET(reg, 27, 1, TRUE);
        reg = GX_BITSET(reg, 26, 1, TRUE);
        GX_XF_LOAD_REG(GX_XF_REG_ERROR, reg);
    }

    {
        u32 reg = 0;
        reg = GX_BITSET(reg, 31, 1, TRUE);
        GX_XF_LOAD_REG(GX_XF_REG_DUALTEXTRAN, reg);
    }

    {
        u32 reg = 0;
        reg = GX_BITSET(reg, 31, 1, TRUE);
        reg = GX_BITSET(reg, 30, 1, TRUE);
        reg = GX_BITSET(reg, 29, 1, TRUE);
        reg = GX_BITSET(reg, 28, 1, TRUE);
        GX_BP_SET_OPCODE(reg, GX_BP_REG_REVISIONBITS);
        GX_BP_LOAD_REG(reg);
    }
}

GXFifoObj* GXInit(void* base, u32 size) {
    static BOOL shutdownFuncRegistered = FALSE;

    u32 i;
    u32 reg;
    u32 freq;
    u32 hid2;

    OSRegisterVersion(__GXVersion);

    gxdt->dlistActive = FALSE;
    gxdt->dlistSave = TRUE;
    gxdt->abortWait = TRUE;
    gxdt->tcsManual = 0;
    gxdt->tcsEnabled = 0;
    GXSetMisc(1, 0);

    __piReg = (volatile u32*)OSPhysicalToUncached(0x0C003000);
    __cpReg = (volatile u16*)OSPhysicalToUncached(0x0C000000);
    __peReg = (volatile u16*)OSPhysicalToUncached(0x0C001000);
    __memReg = (volatile u16*)OSPhysicalToUncached(0x0C004000);

    __GXFifoInit();
    GXInitFifoBase(&FifoObj, base, size);
    GXSetCPUFifo(&FifoObj);
    GXSetGPFifo(&FifoObj);

    if (!shutdownFuncRegistered) {
        OSRegisterShutdownFunction(&GXShutdownFuncInfo);
        shutdownFuncRegistered = TRUE;
    }

    __GXPEInit();

    hid2 = PPCMfhid2();
    PPCMtwpar(GX_WGPIPE_PHYS_ADDR);
    PPCMthid2(hid2 | HID2_WPE);

    gxdt->genMode = 0;
    GX_BP_SET_OPCODE(gxdt->genMode, GX_BP_REG_GENMODE);

    gxdt->ind_imask = 0xFF;
    GX_BP_SET_OPCODE(gxdt->ind_imask, GX_BP_REG_INDIMASK);

    gxdt->linePtWidth = 0;
    GX_BP_SET_OPCODE(gxdt->linePtWidth, GX_BP_REG_LINEPTWIDTH);

    for (i = 0; i < GX_MAX_TEVSTAGE; i++) {
        gxdt->tevc[i] = 0;
        gxdt->teva[i] = 0;
        gxdt->tref[i / 2] = 0;
        gxdt->texMapId[i] = GX_TEXMAP_NULL;

        GX_BP_SET_OPCODE(gxdt->tevc[i], GX_BP_REG_TEVCOLORCOMBINER0 + i * 2);
        GX_BP_SET_OPCODE(gxdt->teva[i], GX_BP_REG_TEVALPHACOMBINER0 + i * 2);
        GX_BP_SET_OPCODE(gxdt->tevKSel[i / 2], GX_BP_REG_TEVKSEL0 + i / 2);
        GX_BP_SET_OPCODE(gxdt->tref[i / 2], GX_BP_REG_RAS1_TREF0 + i / 2);
    }

    gxdt->ras1_iref = 0;
    GX_BP_SET_OPCODE(gxdt->ras1_iref, GX_BP_REG_RAS1_IREF);

    for (i = 0; i < GX_MAX_TEXCOORD; i++) {
        gxdt->txcRegs[i] = 0;
        gxdt->txcRegsT[i] = 0;

        GX_BP_SET_OPCODE(gxdt->txcRegs[i], GX_BP_REG_SU_SSIZE0 + i * 2);
        GX_BP_SET_OPCODE(gxdt->txcRegsT[i], GX_BP_REG_SU_TSIZE0 + i * 2);
    }

    GX_BP_SET_OPCODE(gxdt->scissorTL, GX_BP_REG_SCISSORTL);
    GX_BP_SET_OPCODE(gxdt->scissorBR, GX_BP_REG_SCISSORBR);
    GX_BP_SET_OPCODE(gxdt->blendMode, GX_BP_REG_BLENDMODE);
    GX_BP_SET_OPCODE(gxdt->dstAlpha, GX_BP_REG_DSTALPHA);
    GX_BP_SET_OPCODE(gxdt->zMode, GX_BP_REG_ZMODE);
    GX_BP_SET_OPCODE(gxdt->zControl, GX_BP_REG_ZCONTROL);

    GX_BP_SET_COPYEXECUTE_GAMMA(gxdt->texCopyCtrl, 0);

    gxdt->scaleZ = 16777216.0f;
    gxdt->offsetZ = 0.0f;
    gxdt->gxDirtyFlags = 0;
    gxdt->vatDirtyFlags = 0;

    freq = OS_BUS_CLOCK_SPEED / 500;

    __GXFlushTextureState();
    reg = GX_BP_REG_REFRESH1 << GX_BP_OPCODE_SHIFT | freq >> 11 | 0x400;
    GX_BP_LOAD_REG(reg);

    __GXFlushTextureState();
    reg = GX_BP_REG_REFRESH0 << GX_BP_OPCODE_SHIFT | freq / 4224 | 0x200;
    GX_BP_LOAD_REG(reg);

    __GXInitRevisionBits();

    for (i = 0; i < GX_MAX_TEXMAP; i++) {
        GXInitTexCacheRegion(&gxdt->texRegions0[i], GX_FALSE,
                             GXTexRegionAddrTable[i], GX_TEXCACHE_32K,
                             GXTexRegionAddrTable[i + 8], GX_TEXCACHE_32K);
        GXInitTexCacheRegion(&gxdt->texRegions1[i], GX_FALSE,
                             GXTexRegionAddrTable[i + 16], GX_TEXCACHE_32K,
                             GXTexRegionAddrTable[i + 24], GX_TEXCACHE_32K);
        GXInitTexCacheRegion(&gxdt->texRegions2[i], GX_TRUE,
                             GXTexRegionAddrTable[i + 32], GX_TEXCACHE_32K,
                             GXTexRegionAddrTable[i + 40], GX_TEXCACHE_32K);
    }

    for (i = 0; i < 16; i++) {
        GXInitTlutRegion(&gxdt->tlutRegions[i], 0xC0000 + i * 0x2000,
                         GX_TLUT_256);
    }

    for (i = 0; i < 4; i++) {
        GXInitTlutRegion(&gxdt->tlutRegions[i + 16], 0xE0000 + i * 0x8000,
                         GX_TLUT_1K);
    }

    __cpReg[GX_CP_MMIO_PERFSEL] = 0;
    GX_CP_SET_PERFSEL_SEL(gxdt->perfSel, 0);
    GX_CP_LOAD_REG(GX_CP_REG_PERFSEL, gxdt->perfSel);
    GX_XF_LOAD_REG(GX_XF_REG_PERF0, 0);
    GX_BP_LOAD_REG(GX_BP_REG_PERF0TRI << GX_BP_OPCODE_SHIFT);
    GX_BP_LOAD_REG(GX_BP_REG_PERF0QUAD << GX_BP_OPCODE_SHIFT);
    GX_BP_LOAD_REG(GX_BP_REG_PERF1 << GX_BP_OPCODE_SHIFT);

    __GXSetIndirectMask(0);
    __GXSetTmemConfig(2);
    __GXInitGX();

    return &FifoObj;
}

void __GXInitGX(void) {
    GXRenderModeObj* mode;
    GXTexObj texObj;
    Mtx mtx;
    GXColor clear = {64, 64, 64, 255};
    GXColor black = {0, 0, 0, 0};
    GXColor white = {255, 255, 255, 255};
    u32 i;

    switch (VIGetTvFormat()) {
    case VI_TVFORMAT_NTSC: {
        mode = &GXNtsc480IntDf;
        break;
    }

    case VI_TVFORMAT_PAL: {
        mode = &GXPal528IntDf;
        break;
    }

    case VI_TVFORMAT_EURGB60: {
        mode = &GXEurgb60Hz480IntDf;
        break;
    }

    case VI_TVFORMAT_MPAL: {
        mode = &GXMpal480IntDf;
        break;
    }

    default: {
        mode = &GXNtsc480IntDf;
        break;
    }
    }

    GXSetCopyClear(clear, GX_CLEAR_Z_MAX);

    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY,
                      GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY,
                      GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_TEX2, GX_IDENTITY,
                      GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD3, GX_TG_MTX2x4, GX_TG_TEX3, GX_IDENTITY,
                      GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD4, GX_TG_MTX2x4, GX_TG_TEX4, GX_IDENTITY,
                      GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD5, GX_TG_MTX2x4, GX_TG_TEX5, GX_IDENTITY,
                      GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD6, GX_TG_MTX2x4, GX_TG_TEX6, GX_IDENTITY,
                      GX_FALSE, GX_PTIDENTITY);
    GXSetTexCoordGen2(GX_TEXCOORD7, GX_TG_MTX2x4, GX_TG_TEX7, GX_IDENTITY,
                      GX_FALSE, GX_PTIDENTITY);

    GXSetNumTexGens(1);
    GXClearVtxDesc();
    GXInvalidateVtxCache();

    for (i = GX_VA_POS; i <= GX_LIGHT_ARRAY; i++) {
        GXSetArray((GXAttr)i, gxdt, 0);
    }

    for (i = 0; i < GX_MAX_VTXFMT; i++) {
        GXSetVtxAttrFmtv((GXVtxFmt)i, GXDefaultVATList);
    }

    GXSetLineWidth(6, 0);
    GXSetPointSize(6, 0);
    GXEnableTexOffsets(GX_TEXCOORD0, GX_FALSE, GX_FALSE);
    GXEnableTexOffsets(GX_TEXCOORD1, GX_FALSE, GX_FALSE);
    GXEnableTexOffsets(GX_TEXCOORD2, GX_FALSE, GX_FALSE);
    GXEnableTexOffsets(GX_TEXCOORD3, GX_FALSE, GX_FALSE);
    GXEnableTexOffsets(GX_TEXCOORD4, GX_FALSE, GX_FALSE);
    GXEnableTexOffsets(GX_TEXCOORD5, GX_FALSE, GX_FALSE);
    GXEnableTexOffsets(GX_TEXCOORD6, GX_FALSE, GX_FALSE);
    GXEnableTexOffsets(GX_TEXCOORD7, GX_FALSE, GX_FALSE);

    mtx[0][0] = 1.0f;
    mtx[0][1] = 0.0f;
    mtx[0][2] = 0.0f;
    mtx[0][3] = 0.0f;
    mtx[1][0] = 0.0f;
    mtx[1][1] = 1.0f;
    mtx[1][2] = 0.0f;
    mtx[1][3] = 0.0f;
    mtx[2][0] = 0.0f;
    mtx[2][1] = 0.0f;
    mtx[2][2] = 1.0f;
    mtx[2][3] = 0.0f;
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXLoadNrmMtxImm(mtx, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXLoadTexMtxImm(mtx, GX_IDENTITY, GX_MTX_3x4);
    GXLoadTexMtxImm(mtx, GX_PTIDENTITY, GX_MTX_3x4);

    GXSetViewport(0.0f, 0.0f, mode->fbWidth, mode->xfbHeight, 0.0f, 1.0f);
    GXSetProjectionv(GXDefaultProjData);
    GXSetCoPlanar(GX_FALSE);
    GXSetCullMode(GX_CULL_BACK);
    GXSetClipMode(GX_CLIP_ENABLE);
    GXSetScissor(0, 0, mode->fbWidth, mode->efbHeight);
    GXSetScissorBoxOffset(0, 0);

    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL,
                  GX_DF_NONE, GX_AF_NONE);
    GXSetChanAmbColor(GX_COLOR0A0, black);
    GXSetChanMatColor(GX_COLOR0A0, white);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL,
                  GX_DF_NONE, GX_AF_NONE);
    GXSetChanAmbColor(GX_COLOR1A1, black);
    GXSetChanMatColor(GX_COLOR1A1, white);

    GXInvalidateTexAll();
    GXSetTexRegionCallback(__GXDefaultTexRegionCallback);
    GXSetTlutRegionCallback(__GXDefaultTlutRegionCallback);

    GXInitTexObj(&texObj, DefaultTexData, 4, 4, GX_TF_IA8, GX_CLAMP, GX_CLAMP,
                 GX_FALSE);
    GXLoadTexObj(&texObj, GX_TEXMAP0);
    GXLoadTexObj(&texObj, GX_TEXMAP1);
    GXLoadTexObj(&texObj, GX_TEXMAP2);
    GXLoadTexObj(&texObj, GX_TEXMAP3);
    GXLoadTexObj(&texObj, GX_TEXMAP4);
    GXLoadTexObj(&texObj, GX_TEXMAP5);
    GXLoadTexObj(&texObj, GX_TEXMAP6);
    GXLoadTexObj(&texObj, GX_TEXMAP7);

    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD2, GX_TEXMAP2, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD3, GX_TEXMAP3, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE4, GX_TEXCOORD4, GX_TEXMAP4, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE5, GX_TEXCOORD5, GX_TEXMAP5, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE6, GX_TEXCOORD6, GX_TEXMAP6, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE7, GX_TEXCOORD7, GX_TEXMAP7, GX_COLOR0A0);
    GXSetTevOrder(GX_TEVSTAGE8, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                  GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE9, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                  GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE10, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                  GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE11, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                  GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE12, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                  GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE13, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                  GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE14, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                  GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE15, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                  GX_COLOR_NULL);

    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZTexture(GX_ZT_DISABLE, GX_TF_Z8, 0);

    for (i = 0; i < GX_MAX_TEVSTAGE; i++) {
        GXSetTevKColorSel((GXTevStageID)i, GX_TEV_KCSEL_1_4);
        GXSetTevKAlphaSel((GXTevStageID)i, GX_TEV_KASEL_1);
        GXSetTevSwapMode((GXTevStageID)i, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }

    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE,
                          GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED,
                          GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN,
                          GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE,
                          GX_CH_ALPHA);

    for (i = 0; i < GX_MAX_TEVSTAGE; i++) {
        GXSetTevDirect((GXTevStageID)i);
    }

    GXSetNumIndStages(0);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE1, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE2, GX_ITS_1, GX_ITS_1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE3, GX_ITS_1, GX_ITS_1);

    GXSetFog(GX_FOG_NONE, 0.0f, 1.0f, 0.1f, 1.0f, black);
    GXSetFogRangeAdj(GX_FALSE, 0, NULL);
    GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetZCompLoc(GX_TRUE);
    GXSetDither(GX_TRUE);
    GXSetDstAlpha(GX_FALSE, 0);
    GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    GXSetFieldMask(GX_TRUE, GX_TRUE);
    GXSetFieldMode(mode->field_rendering,
                   mode->viHeight == 2 * mode->xfbHeight ? GX_TRUE : GX_FALSE);

    GXSetDispCopySrc(0, 0, mode->fbWidth, mode->efbHeight);
    GXSetDispCopyDst(mode->fbWidth, mode->efbHeight);
    GXSetDispCopyYScale((f32)mode->xfbHeight / (f32)mode->efbHeight);
    GXSetCopyClamp(GX_CLAMP_ALL);
    GXSetCopyFilter(mode->aa, mode->sample_pattern, GX_TRUE, mode->vfilter);
    GXSetDispCopyGamma(0);
    GXSetDispCopyFrame2Field(0);
    GXClearBoundingBox();

    GXPokeColorUpdate(GX_TRUE);
    GXPokeAlphaUpdate(GX_TRUE);
    GXPokeDither(GX_FALSE);
    GXPokeBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ONE, GX_LO_SET);
    GXPokeAlphaMode(GX_ALWAYS, 0);
    GXPokeAlphaRead(1);
    GXPokeDstAlpha(GX_FALSE, 0);
    GXPokeZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);

    GXSetGPMetric(GX_PERF0_35, GX_PERF1_22);
    GXClearGPMetric();
}
