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
 * @details Moves the pose between the models and the simulated parts of the
 * boxer. The motion goes from the models to the parts first (CalcMotion), the
 * result comes back when the models are drawn (Calc).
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
        EModel_HandL, //!< Bare hand
        EModel_HandR,

        EModel_Max
    };

    /**
     * @brief What the boxer wears on the hands
     */
    enum EType { EType_Glove, EType_Mitt, EType_Hand };

    enum {
        EFlag_SaveMtx = 1 << 0,    //!< The motion moves the whole body (guess)
        EFlag_PostureMtx = 1 << 1, //!< The posture moves the root (guess)
    };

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

    /**
     * @brief Copies the pose of the motion to the parts of the boxer
     */
    void StorePose();
    /**
     * @brief Copies the parts of the boxer to the body model
     */
    void ApplyPose();

    /**
     * @brief Gets the matrix of the chest, turned to the front (guess)
     */
    void GetChestMtx(nw4r::math::MTX34* pMtx) const;
    /**
     * @brief Gets the matrix of a glove or a mitt
     */
    void GetHandMtx(int side, nw4r::math::MTX34* pMtx) const;
    /**
     * @brief Gets the matrix of a joint near the head (guess)
     */
    void GetMtx(nw4r::math::MTX34* pMtx) const;
    /**
     * @brief Gets the matrix of the middle of the head (guess)
     */
    void GetHeadMtx(nw4r::math::MTX34* pMtx) const;

    /**
     * @brief Draws the shadow on the floor
     */
    void DrawShadow();
    /**
     * @brief Shows or hides the models in the current view
     */
    void UserDraw();

    void StoreReplay(u16 index);
    void ApplyReplay(f32 index);

    /**
     * @brief Poses the models and enters them
     */
    void Calc();
    /**
     * @brief Advances the motion
     */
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
    u8 unk28;                  // at 0x28, index for RPBoxMiiManager::GetBoxId
    u8* mpExpressions;         // at 0x2C, for the replay
    s16 mAnm;                  // at 0x30, -1 for none
    s16 mPrevAnm;              // at 0x32, blends out
    f32 mPrevFrame;            // at 0x34
    u16 mFlags;                // at 0x38
    f32 mBlendFrame;           // at 0x3C, -1 without a blend
    u16 mBlendLength;          // at 0x40
    EType mType;               // at 0x44
    int mColor;                // at 0x48, 4 is the champion
    GXColor mShadowColor;      // at 0x4C
    nw4r::math::MTX34 mRootMtx; // at 0x50, root joint in the boxer's space
    f32 mFaceTimer;            // at 0x80
};

// TODO: Name this. An arm stores the number of the sandbag that it hit here.
extern "C" u16 lbl_804BF978;

//! @}

#endif
