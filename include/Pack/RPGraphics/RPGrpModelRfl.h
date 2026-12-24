#ifndef RP_GRAPHICS_MODEL_RFL_H
#define RP_GRAPHICS_MODEL_RFL_H
#include <Pack/types_pack.h>

#include <Pack/RPAssert.h>
#include <Pack/RPGraphics/RPGrpModel.h>

#include <RVLFaceLib.h>

#include <nw4r/g3d.h>

#include <revolution/GX.h>

//! @addtogroup rp_graphics
//! @{

/**
 * @brief Head of a Mii, made by the face library (RVLFaceLib)
 *
 * RPSysKokeshiManager::CreateNigaoeModel creates the heads. nw4r::g3d::ScnRfl
 * holds the model of the face library, and calls DrawProc to draw it. That way
 * the head gets the same light maps as the body, instead of the plain lighting
 * of the face library.
 *
 * A head has no joints, materials or shapes that the game can access: there is
 * one matrix for the whole head, and the names are dummies. The callback of
 * RPGrpModel::SetCallback is not called.
 */
class RPGrpModelRfl : public RPGrpModel, public nw4r::g3d::IScnObjCallback {
public:
    // NOTE: Names are guesses.
    /**
     * @brief How the head is lit
     */
    enum MaterialType {
        //! Light maps, lights and ambient light of the scene
        MaterialType_Normal,
        //! Light maps at full strength, without the lights and the ambient
        //! light of the scene (Mii icons)
        MaterialType_NoSceneLight,
        //! The whole head in one color, see SetBrightnessColor (Miis that are
        //! already selected)
        MaterialType_FlatColor,

        MaterialType_Max
    };

    //! Output alpha until a scene sets another one
    static const u8 DEFAULT_OUTPUT_ALPHA;

public:
    static RPGrpModelRfl* Construct(RFLDataSource src, u16 index,
                                    RFLMiddleDB* pMiddleDB,
                                    RFLResolution resolution, u32 exprFlags,
                                    u8 viewNum, u32 arg6 = 0);

    RPGrpModelRfl(RFLResolution resolution, u32 exprFlags, u8 viewNum);

    virtual ~RPGrpModelRfl() override {} // at 0x88

    virtual Kind GetKind() override { // at 0x14
        return Kind_RFL;
    }

    virtual u16 ReplaceTexture(const char* pName, const RPGrpTexture& rTexture,
                               bool keepFilterWrap) override; // at 0x20

    virtual void SetCallbackJointIndex(u16 /* idx */) override {} // at 0x24

    virtual u16 GetCallbackJointIndex() const override { // at 0x28
        return 0;
    }

#if defined(VERSION_RSPE01_01)
    /**
     * @brief Gets the local matrix, which does not contain the base scale
     */
    virtual void
    GetWorldMtx(u16 /* idx */,
                nw4r::math::MTX34* pMtx) const override { // at 0x3C

        nw4r::math::MTX34Copy(
            pMtx, GetScnObj()->GetMtxPtr(nw4r::g3d::ScnObj::MTX_LOCAL));
    }
#endif

    virtual nw4r::math::MTX34*
    ReferWorldMtx(u16 /* nodeIdx */) const override { // at 0x44
        return &spCalcWorldMtxArray[0];
    }

#if defined(VERSION_RSPE01_01)
    /**
     * @brief Gets the local matrix, which does not contain the base scale
     */
    virtual const nw4r::math::MTX34*
    GetWorldMtxPtr(u16 /* nodeIdx */) const override { // at 0x40
        return GetScnObj()->GetMtxPtr(nw4r::g3d::ScnObj::MTX_LOCAL);
    }

    virtual void GetViewMtx(nw4r::math::MTX34* pMtx) const override { // at 0x4C
        GetScnObj()->GetMtx(nw4r::g3d::ScnObj::MTX_VIEW, pMtx);
    }

    virtual void GetViewMtx(u16 /* nodeIdx */,
                            nw4r::math::MTX34* pMtx) const override { // at 0x48
        GetViewMtx(pMtx);
    }
#endif

    virtual const char* GetJointName(u16 idx) const override; // at 0x54

    virtual u16
    GetJointIndex(const char* /* pName */) const override { // at 0x58
        return 0;
    }

    virtual const char* GetMaterialName(u16 idx) const override; // at 0x60

    virtual u16
    GetMaterialIndex(const char* /* pName */) const override { // at 0x64
        return 0;
    }

    virtual const char* GetShapeName(u16 idx) const override; // at 0x6C

    virtual u16
    GetShapeIndex(const char* /* pName */) const override { // at 0x70
        return 0;
    }

    virtual void CalcBeforeDraw() override; // at 0x80

    virtual void Configure() override;    // at 0x8C
    virtual void CreateAnm() override;    // at 0x90
    virtual void InternalCalc() override; // at 0x94

    // The callbacks of the scene object are not used

    virtual void ExecCallback_CALC_WORLD(nw4r::g3d::ScnObj::Timing /* timing */,
                                         nw4r::g3d::ScnObj* /* pObj */,
                                         u32 /* param */,
                                         void* /* pInfo */) override { // at 0xC
    }

    virtual void ExecCallback_CALC_MAT(nw4r::g3d::ScnObj::Timing /* timing */,
                                       nw4r::g3d::ScnObj* /* pObj */,
                                       u32 /* param */,
                                       void* /* pInfo */) override { // at 0x10
    }

    virtual void ExecCallback_CALC_VIEW(nw4r::g3d::ScnObj::Timing /* timing */,
                                        nw4r::g3d::ScnObj* /* pObj */,
                                        u32 /* param */,
                                        void* /* pInfo */) override { // at 0x14
    }

    virtual void ExecCallback_DRAW_OPA(nw4r::g3d::ScnObj::Timing /* timing */,
                                       nw4r::g3d::ScnObj* /* pObj */,
                                       u32 /* param */,
                                       void* /* pInfo */) override { // at 0x18
    }

    virtual void ExecCallback_DRAW_XLU(nw4r::g3d::ScnObj::Timing /* timing */,
                                       nw4r::g3d::ScnObj* /* pObj */,
                                       u32 /* param */,
                                       void* /* pInfo */) override { // at 0x1C
    }

    // The purpose of these three is unknown (see RPGrpModel)
    virtual UNKTYPE VF_0x8(UNKTYPE) override {}  // at 0x8
    virtual UNKTYPE VF_0x10(UNKTYPE) override {} // at 0x10
    virtual UNKTYPE VF_0xC(UNKTYPE) override {}  // at 0xC

    /**
     * @brief Sets the color for MaterialType_FlatColor
     */
    void SetBrightnessColor(const GXColor& rColor) {
        mBrightnessColor = rColor;
    }

    /**
     * @brief Sets the alpha that the opaque parts write to the framebuffer
     */
    void SetOutputAlpha(u8 alpha) {
        mOutputAlpha = alpha;
    }

    void SetMaterialType(MaterialType type) {
        mMaterialType = type;
    }

    /**
     * @brief Sets the scale that all heads get in addition to their base scale
     */
    static void SetBaseScale(f32 scale) {
        RP_ASSERT(scale > 0.0f);
        sBaseScale = scale;
    }

    static void SetMtx(const nw4r::math::MTX34& rMtx) {
        nw4r::math::MTX34Copy(&sMtx, &rMtx);
    }

private:
    // NOTE: Names are guesses.
    /**
     * @brief Flags of mFlagsRfl
     */
    enum {
        //! Set when ReplaceTexture has set mLightTexObj0. Not read.
        EFlag_HasLightTex0 = 1 << 0,
        //! Set when ReplaceTexture has set mLightTexObj1. Not read.
        EFlag_HasLightTex1 = 1 << 1,
        //! Same effect as OptionFlag_HeadXluInOpa. Never set.
        EFlag_XluInOpa = 1 << 3,
        //! The head is mirrored, so the other side of the polygons is culled
        EFlag_ReverseCulling = 1 << 4,
        //! Use the lights of the scene. Always set.
        EFlag_Lighting = 1 << 5,
        //! Draw the opaque parts. Always set.
        EFlag_DrawOpa = 1 << 6,
        //! Draw the translucent parts. Always set.
        EFlag_DrawXlu = 1 << 7,
        //! Not in the scene itself, but drawn together with the head that has
        //! this one as mpRflParent. Never set.
        EFlag_DrawByChild = 1 << 8,
        //! Set while EFlag_DrawByChild hides the head. Not read.
        EFlag_Hidden = 1 << 9,
        //! Leave out the pixels of the translucent parts up to half alpha.
        //! Never set, but draw group 1 has the same effect.
        EFlag_XluCutout = 1 << 10,
    };

private:
    static void GetCharModelDrawProc(nw4r::g3d::ScnRfl* pScnRfl,
                                     const RFLCharModel* pModel, u32 diffMask,
                                     u32 specMask, GXColor ambColor, bool opa);

    static void DrawProc(nw4r::g3d::ScnRfl* pScnRfl, const RFLCharModel* pModel,
                         u32 diffMask, u32 specMask, GXColor ambColor,
                         bool opa);

    void DrawGX(const RFLCharModel* pModel, u32 diffMask, u32 specMask,
                GXColor ambColor, bool opa, bool isParent);

private:
    //! Light set of the scene that lights the heads
    static const int LIGHT_SET_IDX = 2;
    //! Fog of the scene that the heads use
    static const int FOG_IDX = 0;

    //! GX resources that the face library may use for its part of the drawing
    static RFLDrawCoreSetting sDrawCoreSetting;
    //! Scale of all heads
    static f32 sBaseScale;
    //! Matrix from SetMtx. Not read, its purpose is unknown.
    static nw4r::math::MTX34 sMtx;

private:
    //! Light map "lm_0". It is multiplied with the colors of the head.
    GXTexObj mLightTexObj0; // at 0x4C
    //! Light map "lm_1". It is added on top.
    GXTexObj mLightTexObj1; // at 0x6C
    //! Color for MaterialType_FlatColor
    GXColor mBrightnessColor; // at 0x8C
    u16 mFlagsRfl;            // at 0x90
    //! Alpha that the opaque parts write to the framebuffer
    u8 mOutputAlpha;            // at 0x92
    MaterialType mMaterialType; // at 0x94
    //! Head to draw together with this one. Always NULL.
    RPGrpModelRfl* mpRflParent; // at 0x98
    //! Model of the face library, held by the ScnRfl
    const RFLCharModel* mpCharModel; // at 0x9C

    // Arguments of Construct, not read

    //! Database that the Mii came from
    RFLDataSource mDataSource; // at 0xA0
    //! Index of the Mii in the database
    u16 mIndex; // at 0xA4
    //! Middle database (for RFLDataSource_Middle)
    RFLMiddleDB* mpMiddleDB; // at 0xA8
    //! Expressions that the head can show (RFLExpFlag bits)
    u32 mExprFlags; // at 0xAC
};

//! @}

#endif
