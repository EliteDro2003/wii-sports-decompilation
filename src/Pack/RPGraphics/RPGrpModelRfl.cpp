#include <Pack/RPGraphics.h>

#include <RVLFaceLib.h>

#include <egg/gfxe.h>

#include <nw4r/g3d.h>

#include <revolution/GX.h>

#include <cstring>

const u8 RPGrpModelRfl::DEFAULT_OUTPUT_ALPHA = 128;

f32 RPGrpModelRfl::sBaseScale = 1.0f;

// clang-format off
nw4r::math::MTX34 RPGrpModelRfl::sMtx(
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f
);
// clang-format on

RFLDrawCoreSetting RPGrpModelRfl::sDrawCoreSetting;

#if defined(VERSION_RSPE01_01)
/**
 * @brief Creates the head of a Mii
 *
 * When the Mii cannot be loaded, the head shows the first of the default Miis.
 *
 * @param src Database that holds the Mii
 * @param index Index of the Mii in the database
 * @param pMiddleDB Middle database (for RFLDataSource_Middle)
 * @param resolution Resolution of the texture with the expression
 * @param exprFlags Expressions that the head can show (RFLExpFlag bits)
 * @param viewNum Number of views (cameras) that the head is drawn in
 */
RPGrpModelRfl* RPGrpModelRfl::Construct(RFLDataSource src, u16 index,
                                        RFLMiddleDB* pMiddleDB,
                                        RFLResolution resolution, u32 exprFlags,
                                        u8 viewNum, u32 /* arg6 */) {

    RPGrpModelRfl* p = new RPGrpModelRfl(resolution, exprFlags, viewNum);

    p->Configure();

    if (!p->GetScnRfl()->SetupCharModel(src, index, pMiddleDB)) {
        src = RFLDataSource_Default;
        index = 0;
        pMiddleDB = NULL;

        p->GetScnRfl()->SetupCharModel(RFLDataSource_Default, 0, NULL);
    }

    p->mDataSource = src;
    p->mIndex = index;
    p->mpMiddleDB = pMiddleDB;

    // Manually fire the DrawProc callback as a way to get the char model
    p->GetScnRfl()->SetDrawProc(GetCharModelDrawProc);
    p->GetScnRfl()->G3dProc(nw4r::g3d::G3dObj::G3DPROC_DRAW_OPA, 0, NULL);

    p->GetScnRfl()->SetDrawProc(DrawProc);

    return p;
}
#endif

RPGrpModelRfl::RPGrpModelRfl(RFLResolution resolution, u32 exprFlags,
                             u8 viewNum)
    : RPGrpModel(viewNum),
      mFlagsRfl(EFlag_Lighting | EFlag_DrawOpa | EFlag_DrawXlu),
      mOutputAlpha(128),
      mMaterialType(MaterialType_Normal),
      mpRflParent(NULL),
      mpCharModel(NULL),
      mExprFlags(exprFlags) {

    u32 size;
    nw4r::g3d::ScnRfl* pScnRfl = nw4r::g3d::ScnRfl::Construct(
        spAllocator, &size, resolution, exprFlags, sizeof(RPGrpModelRfl*));

    // The draw callbacks only get the ScnRfl. This leads them back to the head.
    *static_cast<RPGrpModelRfl**>(pScnRfl->GetUserData()) = this;

#if defined(VERSION_RSPE01_01)
    mpModelEx = new EGG::ModelEx(pScnRfl);
#endif
}

/**
 * @brief Sets the GX resources for the face library and the default colors
 */
void RPGrpModelRfl::Configure() {
    RPGrpModel::Configure();

    // The face library gets TEV stage 0. DrawGX uses the stages after it.
    sDrawCoreSetting.txcGenNum = 3;
    sDrawCoreSetting.txcID = GX_TEXCOORD0;
    sDrawCoreSetting.texMapID = GX_TEXMAP0;
    sDrawCoreSetting.tevStageNum = 4;
    sDrawCoreSetting.tevSwapTable = GX_TEV_SWAP0;
    sDrawCoreSetting.tevKColorID = GX_KCOLOR0;
    sDrawCoreSetting.tevOutRegID = GX_TEVREG2;
    sDrawCoreSetting.posNrmMtxID = GX_PNMTX0;
    sDrawCoreSetting.reverseCulling = false;

#if defined(VERSION_RSPE01_01)
    GetScnRfl()->SetLightSetIdx(LIGHT_SET_IDX);
    GetScnRfl()->SetFogIdx(FOG_IDX);
    GetScnRfl()->SetAmbientColor((GXColor){255, 255, 255, 255});
#endif
    mBrightnessColor = (GXColor){255, 255, 255, 255};

    InternalCalc();
}

void RPGrpModelRfl::CreateAnm() {}

/**
 * @brief Sets one of the two light maps
 *
 * @param pName Name of the light map ("lm_0" or "lm_1")
 * @param rTexture New texture
 * @return Number of textures that were replaced: 0 for any other name
 */
u16 RPGrpModelRfl::ReplaceTexture(const char* pName,
                                  const RPGrpTexture& rTexture,
                                  bool /* keepFilterWrap */) {
    if (std::strcmp(pName, "lm_0") == 0) {
        mLightTexObj0 = rTexture.GetTexObj();
        mFlagsRfl |= EFlag_HasLightTex0;
    } else if (std::strcmp(pName, "lm_1") == 0) {
        mLightTexObj1 = rTexture.GetTexObj();
        mFlagsRfl |= EFlag_HasLightTex1;
    } else {
        return 0;
    }

    return 1;
}

#if defined(VERSION_RSPE01_01)
/**
 * @brief Calculates the world matrix from the matrix of the owner and the scale
 */
void RPGrpModelRfl::InternalCalc() {
    if (!mReverseCulling) {
        nw4r::math::VEC3 scale(mBaseScale.x * sBaseScale,
                               mBaseScale.y * sBaseScale,
                               mBaseScale.z * sBaseScale);

        if (GetScnLeaf() != NULL) {
            GetScnLeaf()->SetScale(scale);
        }

        mFlagsRfl &= ~EFlag_ReverseCulling;
    } else {
        // Mirror the head along its X axis
        const nw4r::math::_VEC3& rMag = GEOMETRY_MAGNIFY[mReverseCulling - 1];

        nw4r::math::VEC3 scale(mBaseScale.x * rMag.x * sBaseScale,
                               mBaseScale.y * rMag.y * sBaseScale,
                               mBaseScale.z * rMag.z * sBaseScale);

        if (GetScnLeaf() != NULL) {
            GetScnLeaf()->SetScale(scale);
        }

        mFlagsRfl |= EFlag_ReverseCulling;
    }

    if (GetScnObj() != NULL) {
        GetScnObj()->G3dProc(nw4r::g3d::G3dObj::G3DPROC_CALC_WORLD, 0, NULL);
    }

    // Let the recorder save the world matrix, or replace it in a replay
    if (mpRecord != NULL) {
        nw4r::math::MTX34 worldMtx;
        spCalcWorldMtxArray = &worldMtx;

        GetScnRfl()->GetMtx(nw4r::g3d::ScnObj::MTX_WORLD, spCalcWorldMtxArray);
        mpRecord->Calc(this);
        GetScnRfl()->SetMtx(nw4r::g3d::ScnObj::MTX_WORLD, spCalcWorldMtxArray);

        spCalcWorldMtxArray = NULL;
    }
}
#endif

namespace {
inline bool OnBit(const u16& rFlags, u16 mask) { return rFlags & mask; }
inline void SetBit(u16& rFlags, u16 mask) { rFlags |= mask; }
inline void ResetBit(u16& rFlags, u16 mask) { rFlags &= ~mask; }
} // namespace

#if defined(VERSION_RSPE01_01)
/**
 * @brief Applies the visibility right before the scene is drawn
 */
void RPGrpModelRfl::CalcBeforeDraw() {
    RPGrpModel::CalcBeforeDraw();

    if (OnBit(mFlagsRfl, EFlag_DrawByChild)) {
        mpModelEx->setVisible(false);
        SetBit(mFlagsRfl, EFlag_Hidden);
    } else {
        ResetBit(mFlagsRfl, EFlag_Hidden);
    }
}
#endif

/**
 * @brief Draws a head for its ScnRfl
 *
 * @param pScnRfl Scene object of the head
 * @param pModel Model of the face library
 * @param diffMask Lights of the light set (GXLightID bits)
 * @param specMask Lights of the light set for highlights (not used)
 * @param ambColor Ambient light
 * @param opa Whether this is the opaque pass (or the translucent one)
 */
void RPGrpModelRfl::DrawProc(nw4r::g3d::ScnRfl* pScnRfl,
                             const RFLCharModel* pModel, u32 diffMask,
                             u32 specMask, GXColor ambColor, bool opa) {

    RPGrpModelRfl* p = *static_cast<RPGrpModelRfl**>(pScnRfl->GetUserData());
    p->DrawGX(pModel, diffMask, specMask, ambColor, opa, false);
}

/**
 * @brief Stores the model of the face library and draws nothing
 *
 * Construct uses it as the draw callback once, because ScnRfl has no getter for
 * the model.
 */
void RPGrpModelRfl::GetCharModelDrawProc(nw4r::g3d::ScnRfl* pScnRfl,
                                         const RFLCharModel* pModel,
                                         u32 /* diffMask */, u32 /* specMask */,
                                         GXColor /* ambColor */,
                                         bool /* opa */) {
    RPGrpModelRfl* p = *static_cast<RPGrpModelRfl**>(pScnRfl->GetUserData());
    p->mpCharModel = pModel;
}

/**
 * @brief Draws the head for one pass of the scene
 *
 * The face library draws the parts and sets up TEV stage 0, which puts the
 * color of the part into TEVREG2. The stages after it light that color with the
 * two light maps. The normals serve as texture coordinates for the light maps.
 *
 * Opaque parts: face, nose, beard, forehead, hair and cap. Translucent parts:
 * the mask with the expression, the line of the nose and the glasses.
 *
 * @param pModel Model of the face library. Only passed on: the function draws
 * mpCharModel.
 * @param diffMask Lights of the light set (GXLightID bits)
 * @param specMask Lights for highlights. Only passed on.
 * @param ambColor Ambient light
 * @param opa Whether this is the opaque pass (or the translucent one)
 * @param isParent Whether another head draws this one as its mpRflParent.
 * Always false, because mpRflParent is never set.
 */
void RPGrpModelRfl::DrawGX(const RFLCharModel* pModel, u32 diffMask,
                           u32 specMask, GXColor ambColor, bool opa,
                           bool isParent) {
    // Head whose material is loaded.
    // MATCH: It has to be a static of the function. The compiler then knows
    // that it is not part of this object, and may move the read of
    // mMaterialType across the store. With a static of the class the order
    // differs.
    static RPGrpModel* spDrawModel = NULL;

    // Find out what to draw in this pass. A parent may use the material that
    // its child has loaded.
    bool isLoad = !(mFlagsRfl & EFlag_DrawByChild) ||
                  (isParent && spDrawModel == NULL);
    bool visible =
        !isParent || (isParent && (IsEntered() ? true : false) && IsVisible());
    bool useMat =
        !(EGG::ModelEx::getDrawFlag() & EGG::ModelEx::cDrawFlag_IgnoreMaterial);

    // Heads in draw group 1, the first one that is drawn, are complete after
    // the opaque pass. Their translucent parts leave out pixels up to half
    // alpha.
    bool isXluInOpa = ((mOptionFlags & OptionFlag_HeadXluInOpa) ||
                       ((mFlagsRfl & EFlag_XluInOpa) ? true : false)) ||
                      mDrawGroup == 1;
    bool isCutout = (mFlagsRfl & EFlag_XluCutout) || mDrawGroup == 1;
    bool drawXlu =
        ((opa && isXluInOpa) || (!opa && !isXluInOpa)) ? true : false;
    opa &= (mFlagsRfl & EFlag_DrawOpa) ? true : false;
    drawXlu &= (mFlagsRfl & EFlag_DrawXlu) ? true : false;

    // A shadow texture can ask for the shape without the material
    if (!useMat) {
        if (opa) {
            RFLDrawShape(mpCharModel);
        }
        return;
    }

    u32 lightMask = diffMask;

    if (visible & (opa || drawXlu)) {
        if (isLoad) {
            // Settings of the face library
            static const u8 TEV_STAGE_NUM[MaterialType_Max] = {4, 4, 3};
            spDrawModel = this;
            sDrawCoreSetting.tevStageNum = TEV_STAGE_NUM[mMaterialType];
            sDrawCoreSetting.reverseCulling =
                (mFlagsRfl & EFlag_ReverseCulling) ? true : false;

            RFLLoadMaterialSetting(&sDrawCoreSetting);
            RFLLoadVertexSetting(&sDrawCoreSetting);

            // Lights: channel color 0 only gives the ambient color. Channel
            // alpha 0 adds up the lights, as the strength of the light maps.
            // An ambient alpha of 255 gives the full strength at once.
            if (mMaterialType == MaterialType_NoSceneLight) {
                ambColor = (GXColor){0, 0, 0, 255};
            }

            lightMask = diffMask;

            if (!(mFlagsRfl & EFlag_Lighting)) {
                lightMask = 0;
                ambColor.a = 255;
            }

            diffMask = 0;

            GXSetNumChans(1);

            GXSetChanCtrl(GX_COLOR0, GX_TRUE, GX_SRC_REG, GX_SRC_REG,
                          GX_LIGHT_NULL, GX_DF_CLAMP, GX_AF_SPOT);
            GXSetChanCtrl(GX_ALPHA0,
                          (mFlagsRfl & EFlag_Lighting) ? GX_TRUE : GX_FALSE,
                          GX_SRC_REG, GX_SRC_REG,
                          static_cast<GXLightID>(lightMask), GX_DF_CLAMP,
                          GX_AF_SPOT);
            GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG,
                          GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);

            GXSetChanAmbColor(GX_COLOR0A0, ambColor);
            GXSetChanMatColor(GX_COLOR0A0, (GXColor){255, 255, 255, 255});

            GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);

            // Light maps, looked up by the normal
            GXLoadTexObj(&mLightTexObj0, GX_TEXMAP1);
            GXLoadTexObj(&mLightTexObj1, GX_TEXMAP2);

            GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX3x4, GX_TG_NRM, GX_TEXMTX0,
                              GX_TRUE, GX_PTTEXMTX0);
        }

        // Turn the normals into view space, without the translation
        nw4r::math::MTX34 viewMtx;
#if defined(VERSION_RSPE01_01)
        GetScnRfl()->GetMtx(nw4r::g3d::ScnObj::MTX_VIEW, &viewMtx);
#endif
        viewMtx._03 = viewMtx._13 = viewMtx._23 = 0.0f;

        GXLoadTexMtxImm(viewMtx, GX_TEXMTX0, GX_MTX_3x4);

        // Map X and Y of the normal from -1..1 to 0..1, with Y upside down
        nw4r::math::MTX34 trans, scale;
        PSMTXScale(scale, 0.5f, -0.5f, 0.0f);
        PSMTXTrans(trans, 0.5f, 0.5f, 1.0f);

        nw4r::math::MTX34 postMtx;
        nw4r::math::MTX34Mult(&postMtx, &trans, &scale);
        GXLoadTexMtxImm(postMtx, GX_PTTEXMTX0, GX_MTX_3x4);

        // TEV stages for the lighting. "stage" is the last one, which gives the
        // alpha.
        GXTevStageID stage = GX_TEVSTAGE1;

        if (isLoad) {
            GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_RED, GX_CH_GREEN,
                                  GX_CH_BLUE, GX_CH_ALPHA);

            GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_RED, GX_CH_RED, GX_CH_RED,
                                  GX_CH_ALPHA);

            GXSetTevDirect(GX_TEVSTAGE0);

            switch (mMaterialType) {
            case MaterialType_Normal: {
            case MaterialType_NoSceneLight:
                // Light = ambient color + light map 0 * strength of the lights
                GXSetTevDirect(GX_TEVSTAGE1);
                GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP2, GX_TEV_SWAP2);
                GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP1,
                              GX_COLOR0A0);
                GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC,
                                GX_CC_RASA, GX_CC_RASC);
                GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO,
                                GX_CA_ZERO, GX_CA_A2);
                GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, 1, GX_TEVPREV);

                // Color of the part * light
                GXSetTevDirect(GX_TEVSTAGE2);
                GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP2, GX_TEV_SWAP2);
                GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                              GX_COLOR_NULL);
                GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_C2, GX_CC_CPREV,
                                GX_CC_ZERO);
                GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, 1, GX_TEVPREV);
                GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO,
                                GX_CA_ZERO, GX_CA_APREV);
                GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, 1, GX_TEVPREV);

                // Add light map 1 * strength of the lights
                GXSetTevDirect(GX_TEVSTAGE3);
                GXSetTevSwapMode(GX_TEVSTAGE3, GX_TEV_SWAP2, GX_TEV_SWAP2);
                GXSetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD1, GX_TEXMAP2,
                              GX_COLOR0A0);
                GXSetTevColorIn(GX_TEVSTAGE3, GX_CC_ZERO, GX_CC_TEXC,
                                GX_CC_RASA, GX_CC_CPREV);
                GXSetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, 1, GX_TEVPREV);
                GXSetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO,
                                GX_CA_ZERO, GX_CA_APREV);
                GXSetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, 1, GX_TEVPREV);

                stage = GX_TEVSTAGE3;
                break;
            }

            case MaterialType_FlatColor: {
                // The brightness color replaces the color of the part
                GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K2);
                GXSetTevKColor(GX_KCOLOR2, mBrightnessColor);

                GXSetTevDirect(GX_TEVSTAGE1);
                GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP2, GX_TEV_SWAP2);
                GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                              GX_COLOR_NULL);
                GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_ZERO,
                                GX_CC_ZERO, GX_CC_KONST);
                GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, 1, GX_TEVPREV);
                GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO,
                                GX_CA_ZERO, GX_CA_A2);
                GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

                // Pass the color on unchanged
                GXSetTevDirect(GX_TEVSTAGE2);
                GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP2, GX_TEV_SWAP2);
                GXSetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD_NULL, GX_TEXMAP_NULL,
                              GX_COLOR_NULL);
                GXSetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_ZERO,
                                GX_CC_ZERO, GX_CC_CPREV);
                GXSetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
                GXSetTevAlphaIn(GX_TEVSTAGE2, GX_CA_ZERO, GX_CA_ZERO,
                                GX_CA_ZERO, GX_CA_APREV);
                GXSetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO,
                                GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

                stage = GX_TEVSTAGE2;
                break;
            }

            default: {
                break;
            }
            }
        }

        // Opaque parts: no blending, the alpha of every pixel is mOutputAlpha
        if (opa) {
            if (isLoad) {
                GXSetZCompLoc(GX_TRUE);
                GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_NEVER, 0);
                GXSetTevKAlphaSel(stage, GX_TEV_KASEL_K3_A);
                GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                                GX_CA_KONST);
                GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
                               GX_LO_COPY);
            }

            GXSetTevKColor(GX_KCOLOR3, (GXColor){0, 0, 0, mOutputAlpha});
            RFLDrawOpaCore(mpCharModel, &sDrawCoreSetting);
        }

        // Translucent parts: blended. The depth test comes after the alpha
        // test, so that clear pixels do not write depth.
        if (drawXlu) {
            if (isLoad) {
                GXSetZCompLoc(GX_FALSE);

                if (!isCutout) {
                    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_OR, GX_NEVER, 0);
                } else {
                    GXSetAlphaCompare(GX_GREATER, 128, GX_AOP_OR, GX_NEVER, 0);
                }

                GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                                GX_CA_APREV);
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA,
                               GX_LO_COPY);
            }

            RFLDrawXluCore(mpCharModel, &sDrawCoreSetting);
        }
    }

    if (mpRflParent != NULL) {
        mpRflParent->DrawGX(pModel, diffMask, specMask, ambColor, opa, true);
    }

    if (spDrawModel == this) {
        spDrawModel = NULL;
    }
}

#if defined(VERSION_RSPE01_01)
const char* RPGrpModelRfl::GetJointName(u16 /* idx */) const {
    static const char JOINT_NAME[] = "dummy";
    return JOINT_NAME;
}

const char* RPGrpModelRfl::GetMaterialName(u16 /* idx */) const {
    static const char MATERIAL_NAME[] = "dummy";
    return MATERIAL_NAME;
}

const char* RPGrpModelRfl::GetShapeName(u16 /* idx */) const {
    static const char SHAPE_NAME[] = "dummy";
    return SHAPE_NAME;
}
#endif
