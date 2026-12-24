#ifndef RP_GRAPHICS_MODEL_ANM_IMPLEMENT_H
#define RP_GRAPHICS_MODEL_ANM_IMPLEMENT_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>

#include <nw4r/g3d.h>

//! @addtogroup rp_graphics
//! @{

/******************************************************************************
 *
 * RPGrpModelAnmImplement
 *
 ******************************************************************************/

/**
 * @brief Model animation implementation
 */
template <RPGrpModel::Kind K> class RPGrpModelAnmImplement;

/******************************************************************************
 *
 * RPGrpModelAnmG3D
 *
 ******************************************************************************/

// Shorthand name for specialization
typedef RPGrpModelAnmImplement<RPGrpModel::Kind_G3D> RPGrpModelAnmG3D;

/**
 * @brief Animations of an RPGrpModelG3D, played by nw4r::g3d
 *
 * The model creates it in CreateAnm. Each registered animation is an NW4R
 * animation object, but an NW4R model takes only one object per type. This is
 * how several animations of a type play at once:
 * - Joints and shapes: a blender mixes up to eight of them by weight.
 * - Material colors and textures: an "override" object. When two animations
 *   change the same material, the one with the higher index wins.
 * - Visibility: an "OR" object. A joint is visible when no animation hides it.
 *
 * With a single material, texture or visibility animation, the model gets its
 * object directly. Shape animations only work on an nw4r::g3d::ScnMdl.
 */
template <RPGrpModel::Kind K>
class RPGrpModelAnmImplement : public RPGrpModelAnm {
public:
    // MATCH: This has to be a member of the primary template, defined outside
    // the class. MWCC then keeps the call in RPGrpModelG3D::CreateAnm out of
    // line.
    static RPGrpModelAnm* Construct(RPGrpModel* pModel);

    virtual void Configure() override; // at 0x8

    virtual void Regist(Anm anm, AnmIdx idx, RPGrpHandle handle,
                        u32 arg3 = 0) override; // at 0xC
    virtual void RegistFromResFile(Anm anm, AnmIdx idx, RPGrpHandle handle,
                                   const char* pName,
                                   u32 arg4 = 0) override; // at 0x10
    virtual void RegistFromResFile(Anm anm, AnmIdx idx, RPGrpHandle handle,
                                   u32 id) override; // at 0x14

    virtual s16 SetBlendAnm(Anm anm, u8 slot, AnmIdx idx) override; // at 0x18
    virtual s16 RemoveBlendAnm(Anm anm, u8 slot,
                               u8 blender) override; // at 0x1C

    virtual void SetBlendWeight(Anm anm, u8 slot, f32 weight,
                                u8 blender) override; // at 0x20
    virtual s16 GetBlendAnm(Anm anm, u8 slot, u8 blender) override; // at 0x24
    virtual f32 GetBlendWeight(Anm anm, u8 slot,
                               u8 blender) override; // at 0x28

    virtual void ReBindChrAnmNode(u16 idx, u16 nodeIdx,
                                  BindType type); // at 0x2C
    virtual void ReleaseChrAnmNode(u16 idx, u16 nodeIdx,
                                   BindType type) override; // at 0x30

    // StartNoBlend (0x34) and StartBlend (0x38) are not overridden.

    virtual bool Cancel(Anm anm, AnmIdx idx) override; // at 0x3C
    virtual bool Start(Anm anm, AnmIdx idx,
                       f32 frame = 0.0f) override; // at 0x40

    // Stubs, see RPGrpModelAnm
    virtual f32 VF_0x44(UNKTYPE) override; // at 0x44
    virtual f32 VF_0x48(UNKTYPE) override; // at 0x48

    virtual int GetNumFrame(Anm anm, AnmIdx idx) const override; // at 0x4C

    virtual AnmPlayPolicy
    GetAnmPlayPolicy(Anm anm,
                     AnmIdx idx) const override; // at 0x50

    virtual void SetFrame(Anm anm, AnmIdx idx, f32 frame) override; // at 0x54
    virtual f32 GetFrame(Anm anm, AnmIdx idx) const override;       // at 0x58

    virtual void SetUpdateRate(Anm anm, AnmIdx idx,
                               f32 rate) override;                 // at 0x5C
    virtual f32 GetUpdateRate(Anm anm, AnmIdx idx) const override; // at 0x60

    virtual void SetEnableQuaternionBlend(bool enable) override; // at 0x64

    virtual void SetEnableChrAnm(bool enable) override; // at 0x68
    virtual void UpdateFrame() override;                // at 0x6C

    // Stubs, see RPGrpModelAnm
    virtual void VF_0x70(UNKTYPE) override; // at 0x70
    virtual void VF_0x74(UNKTYPE) override; // at 0x74

    virtual nw4r::g3d::AnmObj* GetAnmObj(Anm anm,
                                         AnmIdx idx) const override; // at 0x78

    void Init();

    nw4r::g3d::AnmObj* InternalGetAnmObj(Anm anm, AnmIdx idx) const;
    void InternalSetAnmObj(Anm anm);

    /**
     * @brief Tests whether an animation is attached to the NW4R model
     */
    bool IsPlayingG3D(Anm anm, u16 idx) const {
        return mpAnmFlags[anm][idx] & AnmFlag_PlayingG3D;
    }

private:
    //! Animations that a blender can mix
    static const int BLEND_SLOT_NUM = 8;

    /**
     * @brief Blender for joint animations
     */
    struct ChrBlendInfo {
        nw4r::g3d::AnmObjChrBlend* pAnmObj; // at 0x0
        //! Animation in each slot (-1 if none)
        s16 toAnmIdx[BLEND_SLOT_NUM]; // at 0x4
    };

    /**
     * @brief Blender for shape animations
     */
    struct ShpBlendInfo {
        nw4r::g3d::AnmObjShpBlend* pAnmObj; // at 0x0
        //! Animation in each slot (-1 if none)
        s16 toAnmIdx[BLEND_SLOT_NUM]; // at 0x4
    };

private:
    explicit RPGrpModelAnmImplement(RPGrpModel* pModel);
    virtual ~RPGrpModelAnmImplement() override; // at 0x7C

    virtual void SetAnmObj(Anm anm,
                           nw4r::g3d::AnmObj** ppAnmObjs) override; // at 0x80
    virtual void InternalCalc() override;                           // at 0x84

    // Each of these creates the animation object for a resource and binds it to
    // the joints or materials of the model.

    void RegistAnmChr(AnmIdx idx, const nw4r::g3d::ResAnmChr chr);

    void RegistAnmClr(AnmIdx idx, const nw4r::g3d::ResAnmClr clr);

    void RegistAnmTexPat(AnmIdx idx, const nw4r::g3d::ResAnmTexPat pat);

    void RegistAnmTexSrt(AnmIdx idx, const nw4r::g3d::ResAnmTexSrt srt);

    void RegistAnmVis(AnmIdx idx, const nw4r::g3d::ResAnmVis vis);

    void RegistAnmShp(AnmIdx idx, const nw4r::g3d::ResAnmShp shp);

private:
    //! NW4R type of each animation type (Anm_6 and Anm_7 are missing)
    static const nw4r::g3d::ScnMdlSimple::AnmObjType TO_G3D_TYPE[];
    //! Play policy of each NW4R policy
    static const AnmPlayPolicy FROM_G3D_POLICY[];

    //! Scene model that this animation controls
    nw4r::g3d::ScnMdlSimple* mpScnMdlSimple; // at 0x6C

    // Animation objects by index, one list per type. CreateBuffer makes the
    // list, and the Regist functions fill it.

    nw4r::g3d::AnmObjChrRes** mppAnmObjChrRes;       // at 0x70
    nw4r::g3d::AnmObjMatClrRes** mppAnmObjMatClrRes; // at 0x74
    nw4r::g3d::AnmObjTexPatRes** mppAnmObjTexPatRes; // at 0x78
    nw4r::g3d::AnmObjTexSrtRes** mppAnmObjTexSrtRes; // at 0x7C
    nw4r::g3d::AnmObjVisRes** mppAnmObjVisRes;       // at 0x80
    nw4r::g3d::AnmObjShpRes** mppAnmObjShpRes;       // at 0x84

    nw4r::g3d::AnmObjVisRes** unk88; // list for Anm_6, never filled
    nw4r::g3d::AnmObjVisRes** unk8C; // list for Anm_7, never filled
    u32 unk90[Anm_Max];              // set to 0, not read

    //! Slot of each animation in the objects below (-1 if none), per type.
    //! Start can store a wrong slot.
    s8* mpToIndexG3D[Anm_Max]; // at 0xB0

    // Combine the animations of a type. CreateBuffer creates each of them, but
    // only for two or more animations.

    nw4r::g3d::AnmObjMatClrOverride* mpAnmObjMatClrOverride; // at 0xD0
    nw4r::g3d::AnmObjTexPatOverride* mpAnmObjTexPatOverride; // at 0xD4
    nw4r::g3d::AnmObjTexSrtOverride* mpAnmObjTexSrtOverride; // at 0xD8
    nw4r::g3d::AnmObjVisOR* mpAnmObjVisOR;                   // at 0xDC

    ChrBlendInfo* mpChrBlendInfo; // at 0xE0
    ShpBlendInfo* mpShpBlendInfo; // at 0xE4
};

template <>
inline void RPGrpModelAnmG3D::RegistAnmChr(AnmIdx idx,
                                    const nw4r::g3d::ResAnmChr chr) {
    const nw4r::g3d::ResMdl mdl = mpScnMdlSimple->GetResMdl();

    u32 size;
    mppAnmObjChrRes[idx] = nw4r::g3d::AnmObjChrRes::Construct(
        RPGrpModel::GetAllocator(), &size, chr, mdl, false);

    mppAnmObjChrRes[idx]->Bind(mdl);
}

template <>
inline void RPGrpModelAnmG3D::RegistAnmClr(AnmIdx idx,
                                    const nw4r::g3d::ResAnmClr clr) {
    const nw4r::g3d::ResMdl mdl = mpScnMdlSimple->GetResMdl();

    u32 size;
    mppAnmObjMatClrRes[idx] = nw4r::g3d::AnmObjMatClrRes::Construct(
        RPGrpModel::GetAllocator(), &size, clr, mdl, false);

    mppAnmObjMatClrRes[idx]->Bind(mdl);
}

template <>
inline void RPGrpModelAnmG3D::RegistAnmTexPat(AnmIdx idx,
                                       const nw4r::g3d::ResAnmTexPat pat) {
    const nw4r::g3d::ResMdl mdl = mpScnMdlSimple->GetResMdl();

    u32 size;
    mppAnmObjTexPatRes[idx] = nw4r::g3d::AnmObjTexPatRes::Construct(
        RPGrpModel::GetAllocator(), &size, pat, mdl, false);

    mppAnmObjTexPatRes[idx]->Bind(mdl);
}

template <>
inline void RPGrpModelAnmG3D::RegistAnmTexSrt(AnmIdx idx,
                                       const nw4r::g3d::ResAnmTexSrt srt) {
    const nw4r::g3d::ResMdl mdl = mpScnMdlSimple->GetResMdl();

    u32 size;
    mppAnmObjTexSrtRes[idx] = nw4r::g3d::AnmObjTexSrtRes::Construct(
        RPGrpModel::GetAllocator(), &size, srt, mdl, false);

    mppAnmObjTexSrtRes[idx]->Bind(mdl);
}

template <>
inline void RPGrpModelAnmG3D::RegistAnmVis(AnmIdx idx,
                                    const nw4r::g3d::ResAnmVis vis) {
    const nw4r::g3d::ResMdl mdl = mpScnMdlSimple->GetResMdl();

    u32 size;
    mppAnmObjVisRes[idx] = nw4r::g3d::AnmObjVisRes::Construct(
        RPGrpModel::GetAllocator(), &size, vis, mdl);

    mppAnmObjVisRes[idx]->Bind(mdl);
}

template <>
inline void RPGrpModelAnmG3D::RegistAnmShp(AnmIdx idx,
                                    const nw4r::g3d::ResAnmShp chr) {
    const nw4r::g3d::ResMdl mdl = mpScnMdlSimple->GetResMdl();

    u32 size;
    mppAnmObjShpRes[idx] = nw4r::g3d::AnmObjShpRes::Construct(
        RPGrpModel::GetAllocator(), &size, chr, mdl, false);

    mppAnmObjShpRes[idx]->Bind(mdl);
}

template <RPGrpModel::Kind K>
RPGrpModelAnm* RPGrpModelAnmImplement<K>::Construct(RPGrpModel* pModel) {
    RPGrpModelAnm* pAnm = new RPGrpModelAnmImplement(pModel);
    pAnm->Configure();
    return pAnm;
}

//! @}

#endif
