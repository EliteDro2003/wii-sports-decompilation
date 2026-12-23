#include <revolution/GX.h>
#include <revolution/VI.h>

GXRenderModeObj GXNtsc480IntDf = {
    VI_TVMODE_NTSC_INT,
    640,
    480,
    480,
    40,
    0,
    640,
    480,
    VI_XFBMODE_DF,
    GX_FALSE,
    GX_FALSE,
    {{6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6},
     {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}},
    {8, 8, 10, 12, 10, 8, 8}};

GXRenderModeObj GXMpal480IntDf = {
    VI_TVMODE_MPAL_INT,
    640,
    480,
    480,
    40,
    0,
    640,
    480,
    VI_XFBMODE_DF,
    GX_FALSE,
    GX_FALSE,
    {{6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6},
     {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}},
    {8, 8, 10, 12, 10, 8, 8}};

GXRenderModeObj GXPal528IntDf = {
    VI_TVMODE_PAL_INT,
    640,
    528,
    528,
    40,
    23,
    640,
    528,
    VI_XFBMODE_DF,
    GX_FALSE,
    GX_FALSE,
    {{6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6},
     {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}},
    {8, 8, 10, 12, 10, 8, 8}};

GXRenderModeObj GXEurgb60Hz480IntDf = {
    VI_TVMODE_EURGB60_INT,
    640,
    480,
    480,
    40,
    0,
    640,
    480,
    VI_XFBMODE_DF,
    GX_FALSE,
    GX_FALSE,
    {{6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6},
     {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}, {6, 6}},
    {8, 8, 10, 12, 10, 8, 8}};

void GXSetDispCopySrc(u16 x, u16 y, u16 w, u16 h) {
    u32 srcXY;
    u32 srcWH;

    srcXY = 0;
    GX_BP_SET_COPYSRCXY_LEFT(srcXY, x);
    GX_BP_SET_COPYSRCXY_TOP(srcXY, y);
    GX_BP_SET_OPCODE(srcXY, GX_BP_REG_TEXCOPYSRCXY);

    srcWH = 0;
    GX_BP_SET_COPYSRCWH_WIDTH(srcWH, w - 1);
    GX_BP_SET_COPYSRCWH_HEIGHT(srcWH, h - 1);
    GX_BP_SET_OPCODE(srcWH, GX_BP_REG_TEXCOPYSRCWH);

    gxdt->dispCopySrcXY = srcXY;
    gxdt->dispCopySrcWH = srcWH;
}

void GXSetTexCopySrc(u16 x, u16 y, u16 w, u16 h) {
    u32 srcXY;
    u32 srcWH;

    srcXY = 0;
    GX_BP_SET_COPYSRCXY_LEFT(srcXY, x);
    GX_BP_SET_COPYSRCXY_TOP(srcXY, y);
    GX_BP_SET_OPCODE(srcXY, GX_BP_REG_TEXCOPYSRCXY);

    srcWH = 0;
    GX_BP_SET_COPYSRCWH_WIDTH(srcWH, w - 1);
    GX_BP_SET_COPYSRCWH_HEIGHT(srcWH, h - 1);
    GX_BP_SET_OPCODE(srcWH, GX_BP_REG_TEXCOPYSRCWH);

    gxdt->texCopySrcXY = srcXY;
    gxdt->texCopySrcWH = srcWH;
}

void GXSetDispCopyDst(u16 w, u16 numXfbLines) {
#pragma unused(numXfbLines)

    gxdt->dispCopyStride = 0;
    GX_BP_SET_COPYSTRIDE_STRIDE(gxdt->dispCopyStride, (u16)(w * 2) >> 5);
    GX_BP_SET_OPCODE(gxdt->dispCopyStride, GX_BP_REG_DISPCOPYSTRIDE);
}

void GXSetTexCopyDst(u16 w, u16 h, GXTexFmt fmt, GXBool mipmap) {
    u32 tilesX, tilesY, planes;
    u32 hwFmt = fmt & 0xF;

    gxdt->texCopyZ = FALSE;

    if (fmt == GX_TF_Z16) {
        hwFmt = 11;
    }

    switch (fmt) {
    case GX_TF_I4:
    case GX_TF_I8:
    case GX_TF_IA4:
    case GX_TF_IA8:
    case GX_CTF_YUVA8: {
        GX_BP_SET_COPYEXECUTE_YUV(gxdt->texCopyCtrl, 3);
        break;
    }

    default: {
        GX_BP_SET_COPYEXECUTE_YUV(gxdt->texCopyCtrl, 2);
        break;
    }
    }

    gxdt->texCopyZ = (fmt & 0x10) == 0x10;
    GX_BP_SET_COPYEXECUTE_FORMAT_HI(gxdt->texCopyCtrl, hwFmt >> 3);

    __GetImageTileCount(fmt, w, h, &tilesX, &tilesY, &planes);

    gxdt->texCopyStride = 0;
    GX_BP_SET_COPYSTRIDE_STRIDE(gxdt->texCopyStride, tilesX * planes);
    GX_BP_SET_OPCODE(gxdt->texCopyStride, GX_BP_REG_DISPCOPYSTRIDE);

    GX_BP_SET_COPYEXECUTE_MIPMAP(gxdt->texCopyCtrl, mipmap);
    GX_BP_SET_COPYEXECUTE_FORMAT(gxdt->texCopyCtrl, hwFmt);
}

void GXSetDispCopyFrame2Field(u32 mode) {
    GX_BP_SET_COPYEXECUTE_FIELD(gxdt->dispCopyCtrl, mode);
    GX_BP_SET_COPYEXECUTE_FIELD(gxdt->texCopyCtrl, 0);
}

void GXSetCopyClamp(GXCopyClamp clamp) {
    GX_BP_SET_COPYEXECUTE_CLAMP_TOP(gxdt->dispCopyCtrl, clamp);
    gxdt->dispCopyCtrl = GX_BITSET_TRUNC(gxdt->dispCopyCtrl, 30, 1, clamp);
    GX_BP_SET_COPYEXECUTE_CLAMP_TOP(gxdt->texCopyCtrl, clamp);
    gxdt->texCopyCtrl = GX_BITSET_TRUNC(gxdt->texCopyCtrl, 30, 1, clamp);
}

static u32 __GXGetNumXfbLines(u32 efbHeight, u32 scale) {
    u32 lines = (efbHeight - 1) * 256 / scale + 1;

    if (scale > 128 && scale < 256) {
        while (scale % 2 == 0) {
            scale /= 2;
        }

        if (efbHeight % scale == 0) {
            lines++;
        }
    }

    if (lines > 1024) {
        lines = 1024;
    }

    return lines;
}

u32 GXGetNumXfbLines(u16 efbHeight, f32 scaleY) {
    u32 scale = (u32)(256.0f / scaleY) & 0x1FF;
    return (u16)__GXGetNumXfbLines(efbHeight, scale);
}

f32 GXGetYScaleFactor(u16 efbHeight, u16 xfbHeight) {
    f32 result;
    f32 scaleY;
    u32 scale;
    u32 target;
    u32 lines;

    target = xfbHeight;
    scaleY = (f32)target / (f32)efbHeight;
    scale = (u32)(256.0f / scaleY) & 0x1FF;
    lines = __GXGetNumXfbLines(efbHeight, scale);

    while (lines > xfbHeight) {
        target--;
        scaleY = (f32)target / (f32)efbHeight;
        scale = (u32)(256.0f / scaleY) & 0x1FF;
        lines = __GXGetNumXfbLines(efbHeight, scale);
    }

    result = scaleY;

    while (lines < xfbHeight) {
        result = scaleY;
        target++;
        scaleY = (f32)target / (f32)efbHeight;
        scale = (u32)(256.0f / scaleY) & 0x1FF;
        lines = __GXGetNumXfbLines(efbHeight, scale);
    }

    return result;
}

u32 GXSetDispCopyYScale(f32 scaleY) {
    u32 scale = (u32)(256.0f / scaleY) & 0x1FF;
    u32 height;
    u32 scaleReg;

    scaleReg = 0;
    GX_BP_SET_COPYSCALEY_SCALE(scaleReg, scale);
    GX_BP_SET_OPCODE(scaleReg, GX_BP_REG_DISPCOPYSCALEY);
    GX_BP_LOAD_REG(scaleReg);
    gxdt->lastWriteWasXF = FALSE;

    GX_BP_SET_COPYEXECUTE_SCALE_Y(gxdt->dispCopyCtrl, scale != 256);

    height = GX_BP_GET_COPYSRCWH_HEIGHT(gxdt->dispCopySrcWH) + 1;
    return __GXGetNumXfbLines(height, scale);
}

void GXSetCopyClear(GXColor color, u32 z) {
    u32 clearReg;

    clearReg = 0;
    GX_BP_SET_COPYCLEARAR_RED(clearReg, color.r);
    GX_BP_SET_COPYCLEARAR_ALPHA(clearReg, color.a);
    GX_BP_SET_OPCODE(clearReg, GX_BP_REG_COPYCLEARAR);
    GX_BP_LOAD_REG(clearReg);

    clearReg = 0;
    GX_BP_SET_COPYCLEARGB_BLUE(clearReg, color.b);
    GX_BP_SET_COPYCLEARGB_GREEN(clearReg, color.g);
    GX_BP_SET_OPCODE(clearReg, GX_BP_REG_COPYCLEARGB);
    GX_BP_LOAD_REG(clearReg);

    clearReg = 0;
    GX_BP_SET_COPYCLEARZ_Z(clearReg, z);
    GX_BP_SET_OPCODE(clearReg, GX_BP_REG_COPYCLEARZ);
    GX_BP_LOAD_REG(clearReg);

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetCopyFilter(GXBool aa, const u8 sample_pattern[12][2], GXBool vf,
                     const u8 vfilter[GX_VFILTER_SZ]) {
    u32 filter[4];
    u32 weight0;
    u32 weight1;

    if (aa) {
        filter[0] = 0;
        GX_BP_SET_DISPCOPYFILTER_X0(filter[0], sample_pattern[0][0]);
        GX_BP_SET_DISPCOPYFILTER_Y0(filter[0], sample_pattern[0][1]);
        GX_BP_SET_DISPCOPYFILTER_X1(filter[0], sample_pattern[1][0]);
        GX_BP_SET_DISPCOPYFILTER_Y1(filter[0], sample_pattern[1][1]);
        GX_BP_SET_DISPCOPYFILTER_X2(filter[0], sample_pattern[2][0]);
        GX_BP_SET_DISPCOPYFILTER_Y2(filter[0], sample_pattern[2][1]);
        GX_BP_SET_OPCODE(filter[0], GX_BP_REG_DISPCOPYFILTER0);

        filter[1] = 0;
        GX_BP_SET_DISPCOPYFILTER_X0(filter[1], sample_pattern[3][0]);
        GX_BP_SET_DISPCOPYFILTER_Y0(filter[1], sample_pattern[3][1]);
        GX_BP_SET_DISPCOPYFILTER_X1(filter[1], sample_pattern[4][0]);
        GX_BP_SET_DISPCOPYFILTER_Y1(filter[1], sample_pattern[4][1]);
        GX_BP_SET_DISPCOPYFILTER_X2(filter[1], sample_pattern[5][0]);
        GX_BP_SET_DISPCOPYFILTER_Y2(filter[1], sample_pattern[5][1]);
        GX_BP_SET_OPCODE(filter[1], GX_BP_REG_DISPCOPYFILTER1);

        filter[2] = 0;
        GX_BP_SET_DISPCOPYFILTER_X0(filter[2], sample_pattern[6][0]);
        GX_BP_SET_DISPCOPYFILTER_Y0(filter[2], sample_pattern[6][1]);
        GX_BP_SET_DISPCOPYFILTER_X1(filter[2], sample_pattern[7][0]);
        GX_BP_SET_DISPCOPYFILTER_Y1(filter[2], sample_pattern[7][1]);
        GX_BP_SET_DISPCOPYFILTER_X2(filter[2], sample_pattern[8][0]);
        GX_BP_SET_DISPCOPYFILTER_Y2(filter[2], sample_pattern[8][1]);
        GX_BP_SET_OPCODE(filter[2], GX_BP_REG_DISPCOPYFILTER2);

        filter[3] = 0;
        GX_BP_SET_DISPCOPYFILTER_X0(filter[3], sample_pattern[9][0]);
        GX_BP_SET_DISPCOPYFILTER_Y0(filter[3], sample_pattern[9][1]);
        GX_BP_SET_DISPCOPYFILTER_X1(filter[3], sample_pattern[10][0]);
        GX_BP_SET_DISPCOPYFILTER_Y1(filter[3], sample_pattern[10][1]);
        GX_BP_SET_DISPCOPYFILTER_X2(filter[3], sample_pattern[11][0]);
        GX_BP_SET_DISPCOPYFILTER_Y2(filter[3], sample_pattern[11][1]);
        GX_BP_SET_OPCODE(filter[3], GX_BP_REG_DISPCOPYFILTER3);
    } else {
        // Every sample at the pixel center
        filter[0] = GX_BP_REG_DISPCOPYFILTER0 << GX_BP_OPCODE_SHIFT | 0x666666;
        filter[1] = GX_BP_REG_DISPCOPYFILTER1 << GX_BP_OPCODE_SHIFT | 0x666666;
        filter[2] = GX_BP_REG_DISPCOPYFILTER2 << GX_BP_OPCODE_SHIFT | 0x666666;
        filter[3] = GX_BP_REG_DISPCOPYFILTER3 << GX_BP_OPCODE_SHIFT | 0x666666;
    }

    GX_BP_LOAD_REG(filter[0]);
    GX_BP_LOAD_REG(filter[1]);
    GX_BP_LOAD_REG(filter[2]);
    GX_BP_LOAD_REG(filter[3]);

    weight0 = 0;
    GX_BP_SET_OPCODE(weight0, GX_BP_REG_COPYFILTER0);
    weight1 = 0;
    GX_BP_SET_OPCODE(weight1, GX_BP_REG_COPYFILTER1);

    if (vf) {
        GX_BP_SET_COPYFILTER0_W0(weight0, vfilter[0]);
        GX_BP_SET_COPYFILTER0_W1(weight0, vfilter[1]);
        GX_BP_SET_COPYFILTER0_W2(weight0, vfilter[2]);
        GX_BP_SET_COPYFILTER0_W3(weight0, vfilter[3]);
        GX_BP_SET_COPYFILTER1_W4(weight1, vfilter[4]);
        GX_BP_SET_COPYFILTER1_W5(weight1, vfilter[5]);
        GX_BP_SET_COPYFILTER1_W6(weight1, vfilter[6]);
    } else {
        GX_BP_SET_COPYFILTER0_W0(weight0, 0);
        GX_BP_SET_COPYFILTER0_W1(weight0, 0);
        GX_BP_SET_COPYFILTER0_W2(weight0, 21);
        GX_BP_SET_COPYFILTER0_W3(weight0, 22);
        GX_BP_SET_COPYFILTER1_W4(weight1, 21);
        GX_BP_SET_COPYFILTER1_W5(weight1, 0);
        GX_BP_SET_COPYFILTER1_W6(weight1, 0);
    }

    GX_BP_LOAD_REG(weight0);
    GX_BP_LOAD_REG(weight1);

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetDispCopyGamma(u32 gamma) {
    GX_BP_SET_COPYEXECUTE_GAMMA(gxdt->dispCopyCtrl, gamma);
}

void GXCopyDisp(void* dest, GXBool clear) {
    u32 reg;
    GXBool zControlChanged;

    if (clear) {
        reg = gxdt->zMode;
        GX_BP_SET_ZMODE_TEST_ENABLE(reg, TRUE);
        GX_BP_SET_ZMODE_COMPARE(reg, GX_ALWAYS);
        GX_BP_LOAD_REG(reg);

        reg = gxdt->blendMode;
        GX_BP_SET_BLENDMODE_BLEND_ENABLE(reg, FALSE);
        GX_BP_SET_BLENDMODE_LOGIC_OP_ENABLE(reg, FALSE);
        GX_BP_LOAD_REG(reg);
    }

    zControlChanged = FALSE;

    if ((clear ||
         GX_BP_GET_ZCONTROL_PIXEL_FMT(gxdt->zControl) == GX_PF_Z24) &&
        GX_BP_GET_ZCONTROL_BEFORE_TEX(gxdt->zControl) == TRUE) {
        zControlChanged = TRUE;
        reg = gxdt->zControl;
        GX_BP_SET_ZCONTROL_BEFORE_TEX(reg, FALSE);
        GX_BP_LOAD_REG(reg);
    }

    GX_BP_LOAD_REG(gxdt->dispCopySrcXY);
    GX_BP_LOAD_REG(gxdt->dispCopySrcWH);
    GX_BP_LOAD_REG(gxdt->dispCopyStride);

    reg = 0;
    GX_BP_SET_COPYDST_BASE(reg, (u32)dest >> 5);
    GX_BP_SET_OPCODE(reg, GX_BP_REG_TEXCOPYDST);
    GX_BP_LOAD_REG(reg);

    GX_BP_SET_COPYEXECUTE_CLEAR(gxdt->dispCopyCtrl, clear);
    GX_BP_SET_COPYEXECUTE_TO_XFB(gxdt->dispCopyCtrl, TRUE);
    GX_BP_SET_OPCODE(gxdt->dispCopyCtrl, GX_BP_REG_COPYEXECUTE);
    GX_BP_LOAD_REG(gxdt->dispCopyCtrl);

    if (clear) {
        GX_BP_LOAD_REG(gxdt->zMode);
        GX_BP_LOAD_REG(gxdt->blendMode);
    }

    if (zControlChanged) {
        GX_BP_LOAD_REG(gxdt->zControl);
    }

    gxdt->lastWriteWasXF = FALSE;
}

void GXCopyTex(void* dest, GXBool clear) {
    u32 reg;
    u32 zControl;
    GXBool zControlChanged;

    if (clear) {
        reg = gxdt->zMode;
        GX_BP_SET_ZMODE_TEST_ENABLE(reg, TRUE);
        GX_BP_SET_ZMODE_COMPARE(reg, GX_ALWAYS);
        GX_BP_LOAD_REG(reg);

        reg = gxdt->blendMode;
        GX_BP_SET_BLENDMODE_BLEND_ENABLE(reg, FALSE);
        GX_BP_SET_BLENDMODE_LOGIC_OP_ENABLE(reg, FALSE);
        GX_BP_LOAD_REG(reg);
    }

    zControlChanged = FALSE;
    zControl = gxdt->zControl;

    if (gxdt->texCopyZ && GX_BP_GET_ZCONTROL_PIXEL_FMT(zControl) != GX_PF_Z24) {
        zControlChanged = TRUE;
        GX_BP_SET_ZCONTROL_PIXEL_FMT(zControl, GX_PF_Z24);
    }

    if ((clear || GX_BP_GET_ZCONTROL_PIXEL_FMT(zControl) == GX_PF_Z24) &&
        GX_BP_GET_ZCONTROL_BEFORE_TEX(zControl) == TRUE) {
        zControlChanged = TRUE;
        GX_BP_SET_ZCONTROL_BEFORE_TEX(zControl, FALSE);
    }

    if (zControlChanged) {
        GX_BP_LOAD_REG(zControl);
    }

    GX_BP_LOAD_REG(gxdt->texCopySrcXY);
    GX_BP_LOAD_REG(gxdt->texCopySrcWH);
    GX_BP_LOAD_REG(gxdt->texCopyStride);

    reg = 0;
    GX_BP_SET_COPYDST_BASE(reg, (u32)dest >> 5);
    GX_BP_SET_OPCODE(reg, GX_BP_REG_TEXCOPYDST);
    GX_BP_LOAD_REG(reg);

    GX_BP_SET_COPYEXECUTE_CLEAR(gxdt->texCopyCtrl, clear);
    GX_BP_SET_COPYEXECUTE_TO_XFB(gxdt->texCopyCtrl, FALSE);
    GX_BP_SET_OPCODE(gxdt->texCopyCtrl, GX_BP_REG_COPYEXECUTE);
    GX_BP_LOAD_REG(gxdt->texCopyCtrl);

    if (clear) {
        GX_BP_LOAD_REG(gxdt->zMode);
        GX_BP_LOAD_REG(gxdt->blendMode);
    }

    if (zControlChanged) {
        GX_BP_LOAD_REG(gxdt->zControl);
    }

    gxdt->lastWriteWasXF = FALSE;
}

void GXClearBoundingBox(void) {
    GX_BP_LOAD_REG(GX_BP_REG_BOUNDINGBOX0 << GX_BP_OPCODE_SHIFT | 0x3FF);
    GX_BP_LOAD_REG(GX_BP_REG_BOUNDINGBOX1 << GX_BP_OPCODE_SHIFT | 0x3FF);
    gxdt->lastWriteWasXF = FALSE;
}
