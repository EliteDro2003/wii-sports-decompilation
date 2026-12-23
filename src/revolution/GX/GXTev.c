#include <revolution/GX.h>

// Combiner inputs for GXSetTevOp, indexed by GXTevMode. The first stage has no
// previous color, so it reads the rasterized color instead.
u32 TEVCOpTableST0[] = {0xC008F8AF, 0xC008A89F, 0xC008AC8F, 0xC008FFF8,
                        0xC008FFFA};
u32 TEVCOpTableST1[] = {0xC008F80F, 0xC008089F, 0xC0080C8F, 0xC008FFF8,
                        0xC008FFF0};
u32 TEVAOpTableST0[] = {0xC108F2F0, 0xC108FFD0, 0xC108F2F0, 0xC108FFC0,
                        0xC108FFD0};
u32 TEVAOpTableST1[] = {0xC108F070, 0xC108FF80, 0xC108F070, 0xC108FFC0,
                        0xC108FF80};

void GXSetTevOp(GXTevStageID stage, GXTevMode mode) {
    u32* colorOp;
    u32* alphaOp;
    u32 tevReg;

    if (stage == GX_TEVSTAGE0) {
        colorOp = TEVCOpTableST0 + mode;
        alphaOp = TEVAOpTableST0 + mode;
    } else {
        colorOp = TEVCOpTableST1 + mode;
        alphaOp = TEVAOpTableST1 + mode;
    }

    tevReg = gxdt->tevc[stage];
    tevReg = (*colorOp & 0xFFFFFF) | (tevReg & 0xFF000000);
    GX_BP_LOAD_REG(tevReg);
    gxdt->tevc[stage] = tevReg;

    // Keep the swap mode
    tevReg = gxdt->teva[stage];
    tevReg = (tevReg & 0xFF00000F) | (*alphaOp & ~0xFF00000F);
    GX_BP_LOAD_REG(tevReg);
    gxdt->teva[stage] = tevReg;

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevColorIn(GXTevStageID stage, GXTevColorArg a, GXTevColorArg b,
                     GXTevColorArg c, GXTevColorArg d) {
    u32 tevReg = gxdt->tevc[stage];
    GX_BP_SET_TEVCOLORCOMBINER_A(tevReg, a);
    GX_BP_SET_TEVCOLORCOMBINER_B(tevReg, b);
    GX_BP_SET_TEVCOLORCOMBINER_C(tevReg, c);
    GX_BP_SET_TEVCOLORCOMBINER_D(tevReg, d);

    GX_BP_LOAD_REG(tevReg);
    gxdt->tevc[stage] = tevReg;

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevAlphaIn(GXTevStageID stage, GXTevAlphaArg a, GXTevAlphaArg b,
                     GXTevAlphaArg c, GXTevAlphaArg d) {
    u32 tevReg = gxdt->teva[stage];
    GX_BP_SET_TEVALPHACOMBINER_A(tevReg, a);
    GX_BP_SET_TEVALPHACOMBINER_B(tevReg, b);
    GX_BP_SET_TEVALPHACOMBINER_C(tevReg, c);
    GX_BP_SET_TEVALPHACOMBINER_D(tevReg, d);

    GX_BP_LOAD_REG(tevReg);
    gxdt->teva[stage] = tevReg;

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevColorOp(GXTevStageID stage, GXTevOp op, GXTevBias bias,
                     GXTevScale scale, GXBool clamp, GXTevRegID outReg) {
    u32 tevReg = gxdt->tevc[stage];
    GX_BP_SET_TEVCOLORCOMBINER_OP_OR_COMPARISON(tevReg, op);

    if (op <= GX_TEV_SUB) {
        GX_BP_SET_TEVCOLORCOMBINER_SCALE_OR_COMPARE_MODE(tevReg, scale);
        GX_BP_SET_TEVCOLORCOMBINER_BIAS(tevReg, bias);
    } else {
        // op >> 1 & 3, but the macro adds a shift
        tevReg = __rlwimi(tevReg, op, 19, 10, 11);
        GX_BP_SET_TEVCOLORCOMBINER_BIAS(tevReg, GX_MAX_TEVBIAS);
    }

    GX_BP_SET_TEVCOLORCOMBINER_CLAMP(tevReg, clamp);
    GX_BP_SET_TEVCOLORCOMBINER_DEST(tevReg, outReg);

    GX_BP_LOAD_REG(tevReg);
    gxdt->tevc[stage] = tevReg;

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevAlphaOp(GXTevStageID stage, GXTevOp op, GXTevBias bias,
                     GXTevScale scale, GXBool clamp, GXTevRegID outReg) {
    u32 tevReg = gxdt->teva[stage];
    GX_BP_SET_TEVALPHACOMBINER_OP_OR_COMPARISON(tevReg, op);

    if (op <= GX_TEV_SUB) {
        GX_BP_SET_TEVALPHACOMBINER_SCALE_OR_COMPARE_MODE(tevReg, scale);
        GX_BP_SET_TEVALPHACOMBINER_BIAS(tevReg, bias);
    } else {
        // op >> 1 & 3, but the macro adds a shift
        tevReg = __rlwimi(tevReg, op, 19, 10, 11);
        GX_BP_SET_TEVALPHACOMBINER_BIAS(tevReg, GX_MAX_TEVBIAS);
    }

    GX_BP_SET_TEVALPHACOMBINER_CLAMP(tevReg, clamp);
    GX_BP_SET_TEVALPHACOMBINER_DEST(tevReg, outReg);

    GX_BP_LOAD_REG(tevReg);
    gxdt->teva[stage] = tevReg;

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevColor(GXTevRegID id, GXColor color) {
    u32 rgba = *(u32*)&color;
    u32 regLo = (GX_BP_REG_TEVREG0LO + id * 2) << GX_BP_OPCODE_SHIFT;
    u32 regHi = (GX_BP_REG_TEVREG0HI + id * 2) << GX_BP_OPCODE_SHIFT;

    GX_BP_SET_TEVREGLO8_RED(regLo, rgba >> 24);
    GX_BP_SET_TEVREGLO8_ALPHA(regLo, rgba);
    GX_BP_SET_TEVREGHI8_BLUE(regHi, rgba >> 8);
    GX_BP_SET_TEVREGHI8_GREEN(regHi, rgba >> 16);

    GX_BP_LOAD_REG(regLo);
    // The hardware needs the second half three times
    GX_BP_LOAD_REG(regHi);
    GX_BP_LOAD_REG(regHi);
    GX_BP_LOAD_REG(regHi);

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevColorS10(GXTevRegID id, GXColorS10 color) {
    u32 rg, ba, regLo, regHi;
    rg = ((u32*)&color)[0];
    regLo = (GX_BP_REG_TEVREG0LO + id * 2) << GX_BP_OPCODE_SHIFT;
    GX_BP_SET_TEVREGLO_RED(regLo, rg >> 16);
    ba = ((u32*)&color)[1];
    GX_BP_SET_TEVREGLO_ALPHA(regLo, ba);
    regHi = (GX_BP_REG_TEVREG0HI + id * 2) << GX_BP_OPCODE_SHIFT;
    GX_BP_SET_TEVREGHI_BLUE(regHi, ba >> 16);
    GX_BP_SET_TEVREGHI_GREEN(regHi, rg);

    GX_BP_LOAD_REG(regLo);
    // The hardware needs the second half three times
    GX_BP_LOAD_REG(regHi);
    GX_BP_LOAD_REG(regHi);
    GX_BP_LOAD_REG(regHi);

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevKColor(GXTevKColorID id, GXColor color) {
    u32 rgba = *(u32*)&color;
    u32 regLo = (GX_BP_REG_TEVREG0LO + id * 2) << GX_BP_OPCODE_SHIFT;
    u32 regHi = (GX_BP_REG_TEVREG0HI + id * 2) << GX_BP_OPCODE_SHIFT;

    GX_BP_SET_TEVREGLO8_RED(regLo, rgba >> 24);
    GX_BP_SET_TEVREGLO8_ALPHA(regLo, rgba);
    GX_BP_SET_TEVREGLO8_TYPE(regLo, 8);
    GX_BP_SET_TEVREGHI8_BLUE(regHi, rgba >> 8);
    GX_BP_SET_TEVREGHI8_GREEN(regHi, rgba >> 16);
    GX_BP_SET_TEVREGHI8_TYPE(regHi, 8);

    GX_BP_LOAD_REG(regLo);
    GX_BP_LOAD_REG(regHi);

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevKColorSel(GXTevStageID stage, GXTevKColorSel sel) {
    u32* kselReg = &gxdt->tevKSel[stage >> 1];

    if (stage & 1) {
        GX_BP_SET_TEVKSEL_KCSEL_ODD(*kselReg, sel);
    } else {
        GX_BP_SET_TEVKSEL_KCSEL_EVEN(*kselReg, sel);
    }

    GX_BP_LOAD_REG(*kselReg);
    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevKAlphaSel(GXTevStageID stage, GXTevKAlphaSel sel) {
    u32* kselReg = &gxdt->tevKSel[stage >> 1];

    if (stage & 1) {
        GX_BP_SET_TEVKSEL_KASEL_ODD(*kselReg, sel);
    } else {
        GX_BP_SET_TEVKSEL_KASEL_EVEN(*kselReg, sel);
    }

    GX_BP_LOAD_REG(*kselReg);
    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevSwapMode(GXTevStageID stage, GXTevSwapSel rasSel,
                      GXTevSwapSel texSel) {
    u32* tevReg = &gxdt->teva[stage];
    GX_BP_SET_TEVALPHACOMBINER_RSWAP(*tevReg, rasSel);
    GX_BP_SET_TEVALPHACOMBINER_TSWAP(*tevReg, texSel);

    GX_BP_LOAD_REG(*tevReg);
    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevSwapModeTable(GXTevSwapSel table, GXTevColorChan red,
                           GXTevColorChan green, GXTevColorChan blue,
                           GXTevColorChan alpha) {
    u32* kselReg = &gxdt->tevKSel[table * 2];
    GX_BP_SET_TEVKSEL_SWAP_RB(*kselReg, red);
    GX_BP_SET_TEVKSEL_SWAP_GA(*kselReg, green);
    GX_BP_LOAD_REG(*kselReg);

    kselReg = &gxdt->tevKSel[table * 2 + 1];
    GX_BP_SET_TEVKSEL_SWAP_RB(*kselReg, blue);
    GX_BP_SET_TEVKSEL_SWAP_GA(*kselReg, alpha);
    GX_BP_LOAD_REG(*kselReg);

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetAlphaCompare(GXCompare comp0, u8 ref0, GXAlphaOp logic,
                       GXCompare comp1, u8 ref1) {
    u32 alphaCompReg = GX_BP_REG_ALPHACOMPARE << GX_BP_OPCODE_SHIFT;
    GX_BP_SET_ALPHACOMPARE_REF0(alphaCompReg, ref0);
    GX_BP_SET_ALPHACOMPARE_REF1(alphaCompReg, ref1);
    GX_BP_SET_ALPHACOMPARE_COMP0(alphaCompReg, comp0);
    GX_BP_SET_ALPHACOMPARE_COMP1(alphaCompReg, comp1);
    GX_BP_SET_ALPHACOMPARE_LOGIC(alphaCompReg, logic);

    GX_BP_LOAD_REG(alphaCompReg);
    gxdt->lastWriteWasXF = FALSE;
}

void GXSetZTexture(GXZTexOp op, GXTexFmt fmt, u32 bias) {
    u32 zTexReg0;
    u32 zTexReg1;
    u32 type;

    zTexReg0 = 0;
    GX_BP_SET_ZTEXTURE0_BIAS(zTexReg0, bias);
    GX_BP_SET_OPCODE(zTexReg0, GX_BP_REG_ZTEXTURE0);

    switch (fmt) {
    case GX_TF_Z8: {
        type = 0;
        break;
    }

    case GX_TF_Z16: {
        type = 1;
        break;
    }

    case GX_TF_Z24X8: {
        type = 2;
        break;
    }

    default: {
        type = 2;
        break;
    }
    }

    zTexReg1 = 0;
    GX_BP_SET_ZTEXTURE1_TYPE(zTexReg1, type);
    GX_BP_SET_ZTEXTURE1_OP(zTexReg1, op);
    GX_BP_SET_OPCODE(zTexReg1, GX_BP_REG_ZTEXTURE1);

    GX_BP_LOAD_REG(zTexReg0);
    GX_BP_LOAD_REG(zTexReg1);

    gxdt->lastWriteWasXF = FALSE;
}

void GXSetTevOrder(GXTevStageID stage, GXTexCoordID coord, GXTexMapID map,
                   GXChannelID channel) {
    static int c2r[] = {GX_RAS_COLOR0A0,   GX_RAS_COLOR1A1,
                        GX_RAS_COLOR0A0,   GX_RAS_COLOR1A1,
                        GX_RAS_COLOR0A0,   GX_RAS_COLOR1A1,
                        GX_RAS_COLOR_ZERO, GX_RAS_ALPHA_BUMP,
                        GX_RAS_ALPHA_BUMPN};

    u32* trefReg;
    u32 texMap;
    u32 texCoord;

    trefReg = &gxdt->tref[stage / 2];
    gxdt->texMapId[stage] = map;

    texMap = map & ~GX_TEX_DISABLE;
    texMap = texMap >= GX_MAX_TEXMAP ? GX_TEXMAP0 : texMap;

    if (coord >= GX_MAX_TEXCOORD) {
        texCoord = GX_TEXCOORD0;
        gxdt->tcsEnabled &= ~(1 << stage);
    } else {
        texCoord = coord;
        gxdt->tcsEnabled |= 1 << stage;
    }

    if (stage & 1) {
        GX_BP_SET_RAS1_TREF_TEXMAP_ODD(*trefReg, texMap);
        GX_BP_SET_RAS1_TREF_TEXCOORD_ODD(*trefReg, texCoord);
        GX_BP_SET_RAS1_TREF_COLORCHAN_ODD(
            *trefReg,
            channel == GX_COLOR_NULL ? GX_RAS_COLOR_ZERO : c2r[channel]);
        GX_BP_SET_RAS1_TREF_ENABLE_TEX_ODD(
            *trefReg, map != GX_TEXMAP_NULL && !(map & GX_TEX_DISABLE));
    } else {
        GX_BP_SET_RAS1_TREF_TEXMAP_EVEN(*trefReg, texMap);
        GX_BP_SET_RAS1_TREF_TEXCOORD_EVEN(*trefReg, texCoord);
        GX_BP_SET_RAS1_TREF_COLORCHAN_EVEN(
            *trefReg,
            channel == GX_COLOR_NULL ? GX_RAS_COLOR_ZERO : c2r[channel]);
        GX_BP_SET_RAS1_TREF_ENABLE_TEX_EVEN(
            *trefReg, map != GX_TEXMAP_NULL && !(map & GX_TEX_DISABLE));
    }

    GX_BP_LOAD_REG(*trefReg);
    gxdt->lastWriteWasXF = FALSE;
    gxdt->gxDirtyFlags |= GX_DIRTY_SU_TEX;
}

void GXSetNumTevStages(u8 num) {
    GX_BP_SET_GENMODE_NUMTEVSTAGES(gxdt->genMode, num - 1);
    gxdt->gxDirtyFlags |= GX_DIRTY_GEN_MODE;
}
