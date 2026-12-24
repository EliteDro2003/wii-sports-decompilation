#include <Pack/RPGraphics.h>

#include <egg/gfxe.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

#include <revolution/GX.h>

const RPGrpModelMaterial::MatPix RPGrpModelMaterial::DEFAULT_MAT_PIX = {
    GX_ALWAYS,         // alphaComp0
    GX_ALWAYS,         // alphaComp1
    0,                 // alphaRef0
    0,                 // alphaRef1
    GX_AOP_OR,         // alphaOp
    true,              // zCompare
    true,              // zUpdate
    GX_LEQUAL,         // zFunc
    GX_BM_NONE,        // blendMode
    GX_BL_SRCALPHA,    // blendSrcFactor
    GX_BL_INVSRCALPHA, // blendDstFactor
    GX_LO_CLEAR,       // blendLogicOp
    false,             // dstAlphaEnable
    0                  // dstAlpha
};

/**
 * @brief Gets a color channel's control settings
 *
 * @param id Channel ID
 * @param[out] pChanCtrl Channel control settings
 * @return Whether the material resource has the channel
 */
inline bool RPGrpModelMaterial::GetChanCtrl(u8 id, ChanCtrl* pChanCtrl) {
    GXBool enable;
    GXColorSrc ambSrc;
    GXColorSrc matSrc;
    GXLightID lightMask;
    GXDiffuseFn diffuseFn;
    GXAttnFn attnFn;

    if (GetResMatChan().GXGetChanCtrl(static_cast<GXChannelID>(id), &enable,
                                      &ambSrc, &matSrc, &lightMask, &diffuseFn,
                                      &attnFn)) {
        pChanCtrl->enable = enable;
        pChanCtrl->lightMask = lightMask;
        pChanCtrl->ambSrc = ambSrc;
        pChanCtrl->matSrc = matSrc;
        pChanCtrl->diffuseFn = diffuseFn;
        pChanCtrl->attnFn = attnFn;
        return true;
    }

    return false;
}

/**
 * @brief Writes a color channel's control settings
 *
 * @param id Channel ID
 * @param rChanCtrl Channel control settings
 */
inline void RPGrpModelMaterial::SetChanCtrl(u8 id, const ChanCtrl& rChanCtrl) {
    GetResMatChan().GXSetChanCtrl(
        static_cast<GXChannelID>(id), rChanCtrl.enable,
        static_cast<GXColorSrc>(rChanCtrl.ambSrc),
        static_cast<GXColorSrc>(rChanCtrl.matSrc),
        static_cast<GXLightID>(rChanCtrl.lightMask),
        static_cast<GXDiffuseFn>(rChanCtrl.diffuseFn),
        static_cast<GXAttnFn>(rChanCtrl.attnFn));

    if (mCopiedMatAccess.IsValid()) {
        mCopiedMatAccess.GetResMatChan(false).EndEdit();
    }
}

/**
 * @brief Writes the pixel settings to the material resource
 *
 * @param rMatPix Pixel settings
 */
inline void RPGrpModelMaterial::SetMatPix(const MatPix& rMatPix) {
    nw4r::g3d::ResMatPix pix = GetResMatPix();

    pix.GXSetAlphaCompare(static_cast<GXCompare>(rMatPix.alphaComp0),
                          rMatPix.alphaRef0,
                          static_cast<GXAlphaOp>(rMatPix.alphaOp),
                          static_cast<GXCompare>(rMatPix.alphaComp1),
                          rMatPix.alphaRef1);

    pix.GXSetZMode(rMatPix.zCompare, static_cast<GXCompare>(rMatPix.zFunc),
                   rMatPix.zUpdate);

    pix.GXSetBlendMode(static_cast<GXBlendMode>(rMatPix.blendMode),
                       static_cast<GXBlendFactor>(rMatPix.blendSrcFactor),
                       static_cast<GXBlendFactor>(rMatPix.blendDstFactor),
                       static_cast<GXLogicOp>(rMatPix.blendLogicOp));

    pix.GXSetDstAlpha(rMatPix.dstAlphaEnable, rMatPix.dstAlpha);
    pix.EndEdit();
}

/**
 * @brief Reads the TEV colors from the material resource
 *
 * @param[out] pMatTevColor TEV color settings
 */
inline void RPGrpModelMaterial::GetMatTevColor(MatTevColor* pMatTevColor) {
    nw4r::g3d::ResMatTevColor tevColor = GetResMatTevColor();

    for (int i = 0; i < ETevKColor_Max; i++) {
        tevColor.GXGetTevKColor(static_cast<GXTevKColorID>(i),
                                &pMatTevColor->kColors[i]);
    }

    for (int i = 0; i < ETevColor_Max; i++) {
        tevColor.GXGetTevColorS10(static_cast<GXTevRegID>(i + GX_TEVREG0),
                                  &pMatTevColor->colors[i]);
    }
}

/**
 * @brief Writes the TEV colors to the material resource
 *
 * @param rMatTevColor TEV color settings
 */
inline void
RPGrpModelMaterial::SetMatTevColor(const MatTevColor& rMatTevColor) {
    nw4r::g3d::ResMatTevColor tevColor = GetResMatTevColor();

    for (int i = 0; i < ETevKColor_Max; i++) {
        tevColor.GXSetTevKColor(static_cast<GXTevKColorID>(i),
                                rMatTevColor.kColors[i]);
    }

    for (int i = 0; i < ETevColor_Max; i++) {
        tevColor.GXSetTevColorS10(static_cast<GXTevRegID>(i + GX_TEVREG0),
                                  rMatTevColor.colors[i]);
    }

    tevColor.EndEdit();
}

/**
 * @brief Reads the TEV swap mode tables from the material resource
 *
 * @param[out] pSwapModes TEV swap mode tables
 */
inline void RPGrpModelMaterial::GetTevSwapModes(TevSwapMode* pSwapModes) {
    nw4r::g3d::ResTev tev = GetResTev();

    for (int i = 0; i < GX_MAX_TEVSWAP; i++) {
        GXTevColorChan r, g, b, a;

        if (tev.GXGetTevSwapModeTable(static_cast<GXTevSwapSel>(i), &r, &g, &b,
                                      &a)) {
            pSwapModes[i].r = r;
            pSwapModes[i].g = g;
            pSwapModes[i].b = b;
            pSwapModes[i].a = a;
        }
    }
}

/**
 * @brief Writes the TEV swap mode tables to the material resource
 *
 * @param pSwapModes TEV swap mode tables
 */
inline void RPGrpModelMaterial::SetTevSwapModes(const TevSwapMode* pSwapModes) {
    for (int i = 0; i < GX_MAX_TEVSWAP; i++) {
        GetResTev().GXSetTevSwapModeTable(
            static_cast<GXTevSwapSel>(i),
            static_cast<GXTevColorChan>(pSwapModes[i].r),
            static_cast<GXTevColorChan>(pSwapModes[i].g),
            static_cast<GXTevColorChan>(pSwapModes[i].b),
            static_cast<GXTevColorChan>(pSwapModes[i].a));
    }

    GetResTev().EndEdit();
}

/**
 * @brief Gets the texture effect matrices in the material resource
 *
 * @param[out] ppEffectMtxs Texture effect matrices
 */
inline void
RPGrpModelMaterial::GetEffectMtxs(nw4r::math::MTX34** ppEffectMtxs) {
    nw4r::g3d::ResTexSrt srt = GetResTexSrt();
    nw4r::math::MTX34 mtx;

    for (u32 i = 0; i < GX_MAX_TEXMAP; i++) {
        if (srt.GetEffectMtx(i, &mtx)) {
            ppEffectMtxs[i] =
                static_cast<nw4r::math::MTX34*>(&srt.ref().effect[i].effectMtx);
        }
    }
}

/**
 * @brief Marks the texture effect matrices in the material resource as changed
 *
 * The matrices already lie in the resource, so the copy itself does nothing.
 * But SetEffectMtx also clears the flag that marks a matrix as the identity.
 */
inline void RPGrpModelMaterial::SetEffectMtxs() {
    nw4r::g3d::ResTexSrt srt = GetResTexSrt();

    for (int i = 0; i < GX_MAX_TEXMAP; i++) {
        if (mpEffectMtxs[i] != NULL) {
            srt.SetEffectMtx(static_cast<u8>(i), mpEffectMtxs[i]);
        }
    }
}

/**
 * @brief Copies the settings out of the material resource
 *
 * @param pModel Model that the material belongs to
 * @param idx Material index
 */
RPGrpModelMaterial::RPGrpModelMaterial(RPGrpModel* pModel, u16 idx)
    : mSyncFlags(0),
      unk4(0),
      mFlags(EFlag_Visible | EFlag_PrevVisible),
      mMatPix(DEFAULT_MAT_PIX),
      unk78(NULL),
      mResMat(pModel->GetScnMdlSimple() != NULL
                  ? pModel->GetScnMdlSimple()->GetResMdl().GetResMat(idx)
                  : nw4r::g3d::ResMat(NULL)),
      mCopiedMatAccess(pModel->GetScnMdl() != NULL ? pModel->GetScnMdl() : NULL,
                       idx) {

    for (int i = 0; i < GX_MAX_TEXMAP; i++) {
        mpEffectMtxs[i] = NULL;
    }

    for (int i = 0; i < CHAN_CTRL_NUM; i++) {
        mpChanCtrls[i] = NULL;
    }

    for (int i = 0; i < CHAN_NUM; i++) {
        mpChanColors[i] = NULL;
    }

    for (int i = 0; i < GX_MAX_TEVSWAP; i++) {
        mTevSwapModes[i].r = GX_CH_RED;
        mTevSwapModes[i].g = GX_CH_GREEN;
        mTevSwapModes[i].b = GX_CH_BLUE;
        mTevSwapModes[i].a = GX_CH_ALPHA;
    }

    GetGenMode(&mGenMode);

    for (int i = 0; i < CHAN_CTRL_NUM; i++) {
        ChanCtrl chanCtrl;

        if (GetChanCtrl(i, &chanCtrl)) {
            if (mpChanCtrls[i] == NULL) {
                mpChanCtrls[i] = new ChanCtrl();
            }

            *mpChanCtrls[i] = chanCtrl;
        }
    }

    for (int i = 0; i < CHAN_NUM; i++) {
        ChanColor chanColor;

        if (GetChanColor(i, &chanColor)) {
            if (mpChanColors[i] == NULL) {
                mpChanColors[i] = new ChanColor();
            }

            *mpChanColors[i] = chanColor;
        }
    }

    GetMatPix(&mMatPix);
    unk78 = new u8[mGenMode.numTevStages];
    GetMatTevColor(&mMatTevColor);
    GetTevSwapModes(mTevSwapModes);
    GetEffectMtxs(mpEffectMtxs);

    for (int i = 0; i < GX_MAX_TEXMAP; i++) {
        nw4r::g3d::ResTexSrt srt = GetResTexSrt();
        u32 mode;
        int camRef;
        int lightRef;

        // Replace a reference to camera 0 by none (-1). NW4R then maps the
        // texture from the current camera, or from its light.
        if (srt.GetMapMode(static_cast<u8>(i), &mode, &camRef, &lightRef) &&
            camRef == 0) {

            camRef = -1;
            srt.SetMapMode(static_cast<u8>(i), mode, camRef, lightRef);
        }
    }
}

/**
 * @brief Writes the flagged settings back to the material resource
 */
void RPGrpModelMaterial::Calc() {
    bool same = TestVisible() == TestPrevVisible();

    if ((mSyncFlags & ESyncFlag_ResGenMode) || !same) {
        SetGenMode(mGenMode);
    }

    if (mSyncFlags & ESyncFlag_ResMatChan) {
        for (int i = 0; i < CHAN_CTRL_NUM; i++) {
            if (mpChanCtrls[i] != NULL) {
                SetChanCtrl(i, *mpChanCtrls[i]);
            }
        }
    }

    if (mSyncFlags & ESyncFlag_ChanColor) {
        for (int i = 0; i < CHAN_NUM; i++) {
            if (mpChanColors[i] != NULL) {
                SetChanColor(i, *mpChanColors[i]);
            }
        }
    }

    if (mSyncFlags & ESyncFlag_ResMatPix) {
        SetMatPix(mMatPix);
    }

    if (mSyncFlags & ESyncFlag_ResMatTev) {
        SetMatTevColor(mMatTevColor);
    }

    if (mSyncFlags & ESyncFlag_TevSwapMode) {
        SetTevSwapModes(mTevSwapModes);
    }

    if (mSyncFlags & ESyncFlag_ResTexSrt) {
        SetEffectMtxs();
    }

    mSyncFlags = 0;
    unk4 = 0;
}

/**
 * @brief Reads the general settings from the material resource
 *
 * @param[out] pGenMode General settings
 */
void RPGrpModelMaterial::GetGenMode(GenMode* pGenMode) {
    pGenMode->numChans = GetResGenMode().GXGetNumChans();
    pGenMode->numTevStages = GetResGenMode().GXGetNumTevStages();
    pGenMode->numTexGens = GetResGenMode().GXGetNumTexGens();
    pGenMode->numIndStages = GetResGenMode().GXGetNumIndStages();
    pGenMode->cullMode = GetResGenMode().GXGetCullMode();
}

/**
 * @brief Reads the pixel settings from the material resource
 *
 * @param[out] pMatPix Pixel settings
 */
void RPGrpModelMaterial::GetMatPix(MatPix* pMatPix) {
    nw4r::g3d::ResMatPix pix = GetResMatPix();

    GXCompare alphaComp0, alphaComp1;
    GXAlphaOp alphaOp;
    u8 alphaRef0, alphaRef1;

    if (pix.GXGetAlphaCompare(&alphaComp0, &alphaRef0, &alphaOp, &alphaComp1,
                              &alphaRef1)) {
        pMatPix->alphaComp0 = alphaComp0;
        pMatPix->alphaComp1 = alphaComp1;
        pMatPix->alphaRef0 = alphaRef0;
        pMatPix->alphaRef1 = alphaRef1;
        pMatPix->alphaOp = alphaOp;
    }

    GXBool zCompare, zUpdate;
    GXCompare zFunc;

    if (pix.GXGetZMode(&zCompare, &zFunc, &zUpdate)) {
        pMatPix->zCompare = zCompare;
        pMatPix->zUpdate = zUpdate;
        pMatPix->zFunc = zFunc;
    }

    GXBlendMode blendMode;
    GXBlendFactor blendSrcFactor, blendDstFactor;
    GXLogicOp blendLogicOp;

    if (pix.GXGetBlendMode(&blendMode, &blendSrcFactor, &blendDstFactor,
                           &blendLogicOp)) {
        pMatPix->blendMode = blendMode;
        pMatPix->blendSrcFactor = blendSrcFactor;
        pMatPix->blendDstFactor = blendDstFactor;
        pMatPix->blendLogicOp = blendLogicOp;
    }

    GXBool dstAlphaEnable;
    u8 dstAlpha;

    if (pix.GXGetDstAlpha(&dstAlphaEnable, &dstAlpha)) {
        pMatPix->dstAlphaEnable = dstAlphaEnable;
        pMatPix->dstAlpha = dstAlpha;
    }
}

/**
 * @brief Reads a color channel's colors from the material resource
 *
 * @param idx Channel index
 * @param[out] pChanColor Channel colors
 * @return Whether the material resource has any of the colors
 */
bool RPGrpModelMaterial::GetChanColor(u8 idx, ChanColor* pChanColor) {
    static const u8 CHANNELS[CHAN_NUM][2] = {{GX_COLOR0, GX_ALPHA0},
                                             {GX_COLOR1, GX_ALPHA1}};

    bool found = false;

    for (int i = 0; i < 2; i++) {
        GXColor matColor;
        GXColor ambColor;

        bool hasMat = GetResMatChan().GXGetChanMatColor(
            static_cast<GXChannelID>(CHANNELS[idx][i]), &matColor);
        bool hasAmb = GetResMatChan().GXGetChanAmbColor(
            static_cast<GXChannelID>(CHANNELS[idx][i]), &ambColor);

        if (hasMat || hasAmb) {
            found = true;

            if (i == 0) {
                if (hasMat) {
                    pChanColor->matColor.r = matColor.r;
                    pChanColor->matColor.g = matColor.g;
                    pChanColor->matColor.b = matColor.b;
                } else {
                    pChanColor->matColor.r = pChanColor->matColor.g =
                        pChanColor->matColor.b = 255;
                }

                if (hasAmb) {
                    pChanColor->ambColor.r = ambColor.r;
                    pChanColor->ambColor.g = ambColor.g;
                    pChanColor->ambColor.b = ambColor.b;
                } else {
                    pChanColor->ambColor.r = pChanColor->ambColor.g =
                        pChanColor->ambColor.b = 255;
                }
            } else {
                if (hasMat) {
                    pChanColor->matColor.a = matColor.a;
                } else {
                    pChanColor->matColor.a = 255;
                }

                if (hasAmb) {
                    pChanColor->ambColor.a = ambColor.a;
                } else {
                    pChanColor->ambColor.a = 255;
                }
            }
        }
    }

    return found;
}

/**
 * @brief Writes a color channel's colors
 *
 * @param idx Channel index
 * @param rChanColor Channel colors
 */
void RPGrpModelMaterial::SetChanColor(u8 idx, const ChanColor& rChanColor) {
    static const u8 CHANNELS[CHAN_NUM][2] = {{GX_COLOR0, GX_ALPHA0},
                                             {GX_COLOR1, GX_ALPHA1}};

    GetResMatChan().GXSetChanMatColor(
        static_cast<GXChannelID>(CHANNELS[idx][0]), rChanColor.matColor);
    GetResMatChan().GXSetChanMatColor(
        static_cast<GXChannelID>(CHANNELS[idx][1]), rChanColor.matColor);
    GetResMatChan().GXSetChanAmbColor(
        static_cast<GXChannelID>(CHANNELS[idx][0]), rChanColor.ambColor);
    GetResMatChan().GXSetChanAmbColor(
        static_cast<GXChannelID>(CHANNELS[idx][1]), rChanColor.ambColor);

    if (mCopiedMatAccess.IsValid()) {
        mCopiedMatAccess.GetResMatChan(false).EndEdit();
    }
}

/**
 * @brief Writes the general settings to the material resource
 *
 * @param rGenMode General settings
 */
void RPGrpModelMaterial::SetGenMode(const GenMode& rGenMode) {
    nw4r::g3d::ResGenMode genMode = GetResGenMode();

    genMode.GXSetNumChans(rGenMode.numChans);
    genMode.GXSetNumTexGens(rGenMode.numTexGens);
    genMode.GXSetNumTevStages(rGenMode.numTevStages);
    genMode.GXSetNumIndStages(rGenMode.numIndStages);
    // An invisible material culls all polygons
    genMode.GXSetCullMode(TestVisible()
                              ? static_cast<GXCullMode>(rGenMode.cullMode)
                              : GX_CULL_ALL);

    if (mFlags & EFlag_Visible) {
        mFlags |= EFlag_PrevVisible;
    } else {
        mFlags &= ~EFlag_PrevVisible;
    }
}

/**
 * @brief Lets the game project a texture onto the model
 *
 * The effect matrix of the texture then maps world positions to texture
 * coordinates.
 *
 * @param id Texture index
 */
void RPGrpModelMaterial::SetManualMapMode(u32 id) {
    EGG::G3DUtility::setManualMapMode(GetResTexSrt(), id);
}
