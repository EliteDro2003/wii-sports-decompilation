#ifndef RP_SPORTS_BOX_GLOVE_H
#define RP_SPORTS_BOX_GLOVE_H
#include <Pack/types_pack.h>

#include <Pack/RPGraphics/IRPGrpModelCallback.h>
#include <nw4r/math.h>

#include <revolution/GX.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;
class RPGrpModel;
class RPGrpShadowTexture;
class RPSportsFaceChanger;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Models of a boxer: the Mii and what it wears on the hands
 * @details Each RPBoxBoxer owns one. It moves the pose between the models and
 * the simulated parts of the boxer. Before the simulation, CalcMotion poses the
 * body model with an animation and copies that pose to the parts. After it,
 * Calc poses the models with the result and gives them to the scene. Both use
 * the callbacks for the joints of the models.
 */
class RPBoxGlove : public IRPGrpModelCallback {
public:
    /**
     * @brief Models
     */
    enum EModel {
        EModel_Head,
        EModel_Body,
        EModel_GloveL, //!< Glove or mitt
        EModel_GloveR,
        EModel_HandL, //!< Bare hand of the Mii
        EModel_HandR,

        EModel_Max
    };

    /**
     * @brief What the boxer wears on the hands
     */
    enum EType {
        EType_Glove, //!< Everyone but the trainer
        EType_Mitt,  //!< The trainer in the mitt training
        EType_Hand,  //!< The trainer in the other modes
    };

    /**
     * @brief Flags of the animation that plays
     */
    enum {
        //! The posture and the hips of the boxer are the base of the animation
        EFlag_OnPosture = 1 << 0,
        //! The posture moves the root joint, only for motions that never start
        EFlag_PostureRoot = 1 << 1,
    };

    //! Color of the gloves of a champion
    static const int COLOR_CHAMPION = 4;

public:
    RPBoxGlove(RPBoxBoxer* pBoxer);
    virtual ~RPBoxGlove(); // at 0x8

    virtual void EditJointLocalMtx(RPGrpModel* pModel, u16 joint,
                                   nw4r::math::MTX34* pMtx,
                                   nw4r::math::VEC3* pScale); // at 0xC
    virtual void EditJointWorldMtx(RPGrpModel* pModel, u16 joint,
                                   nw4r::math::MTX34* pMtx); // at 0x10
    virtual void EditWorldMtx(RPGrpModel* pModel);           // at 0x14
    virtual void ReferViewMtx(RPGrpModel* pModel);           // at 0x18

    void StorePose();
    void ApplyPose();

    void GetChestMtx(nw4r::math::MTX34* pMtx) const;
    void GetHandMtx(int side, nw4r::math::MTX34* pMtx) const;
    void GetHeadModelMtx(nw4r::math::MTX34* pMtx) const;
    void GetHeadMtx(nw4r::math::MTX34* pMtx) const;

    void DrawShadow() const;
    void UserDraw();

    void StoreReplay(u16 index);
    void ApplyReplay(f32 index);

    void Calc();
    void CalcMotion();
    void Reset();
    void LoadResource();
    /**
     * @brief Does nothing, RPBoxBoxer calls it
     */
    void Stub_802E58DC();

private:
    inline void GetJointMtx(int joint, nw4r::math::MTX34* pMtx) const;
    inline void SetJointMtx(int joint, const nw4r::math::MTX34* pMtx);

public:
    RPBoxBoxer* mpBoxer;                 // at 0x4
    RPGrpModel* mpModels[EModel_Max];    // at 0x8
    RPGrpShadowTexture* mpShadowTexture; // at 0x20
    RPSportsFaceChanger* mpFaceChanger;  // at 0x24
    u8 mMiiNo;                 // at 0x28, entry in RPBoxMiiManager
    u8* mpExpressions;         // at 0x2C, RFLExpression per replay frame
    s16 mAnm;                  // at 0x30, of the body, -1 for none
    s16 mPrevAnm;              // at 0x32, blends out
    f32 mPrevFrame;            // at 0x34, of mPrevAnm when the blend began
    u16 mFlags;                // at 0x38
    f32 mBlendFrame;           // at 0x3C, -1 without a blend
    u16 mBlendLength;          // at 0x40, in frames
    EType mType;               // at 0x44
    //! Slot of the boxer in a match, number of the player in a training, or
    //! COLOR_CHAMPION
    int mColor;                // at 0x48
    GXColor mShadowColor;      // at 0x4C
    //! Root joint of the animation in the boxer's space, but with its height
    //! above RPBoxPosture::GetRigidHeight
    nw4r::math::MTX34 mRootMtx; // at 0x50
    f32 mFaceTimer;            // at 0x80, frames until the normal face
};

//! @}

#endif
