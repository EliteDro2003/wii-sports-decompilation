#ifndef RP_SPORTS_BOX_ARM_H
#define RP_SPORTS_BOX_ARM_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>
#include <Pack/RPSports/RPBoxScene/RPBoxPunch.h>
#include <Pack/RPUtility/RPUtlAccAnalyzer.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxMtxBlendArm;
class RPBoxMtxBlendLoop;

// NOTE: No official symbols exist for these classes. They are in the unit of
// RPBoxBoxer. Every name is a guess.

/**
 * @brief Arm
 */
class RPBoxArm : public RPBoxBodyPart {
public:
    static const int SIDE_MAX = 2;

    //! Doing nothing in particular (guess)
    static const int ACTION_9 = 9;

    /**
     * @brief Part of a punch, and other moves of the arm
     */
    enum EPunch {
        EPunch_Guard,
        EPunch_Go,
        EPunch_Hit,
        EPunch_Back,
        EPunch_TiredIn,
        EPunch_Tired,
        EPunch_TiredOut,
        EPunch_7, //!< Guards while the other arm punches (guess)
        EPunch_8, //!< Guards (guess)
        EPunch_9,
        EPunch_10,
        EPunch_11,
        EPunch_12,
        EPunch_13,
        EPunch_14,
    };

    /**
     * @brief What the arm is doing
     */
    enum EAction {
        EAction_Guard = 1,
        EAction_Punch,
        EAction_Tired,
        EAction_4,
        EAction_5,
        EAction_6,
        EAction_7,
        EAction_8,
        EAction_9,
    };

    /**
     * @brief Where the tilt of the controller comes from (guess)
     */
    enum ETilt { ETilt_Free, ETilt_1, ETilt_2 };

    enum EUnk514 {};

    /**
     * @brief Questions for IsState
     */
    enum {
        EIs_Hit,
        EIs_PunchStart,
        EIs_Punch,
        EIs_Back,
        EIs_CanPunch,
        EIs_CanGuardPunch,
        EIs_Tired,
        EIs_7,
        EIs_12,
        EIs_9Start,
        EIs_14,
    };

    enum {
        EFlag2_1 = 1 << 1,
        EFlag2_2 = 1 << 2,
        EFlag2_3 = 1 << 3,
        EFlag2_4 = 1 << 4,
        EFlag2_5 = 1 << 5,
        EFlag2_6 = 1 << 6,
        EFlag2_7 = 1 << 7,
        EFlag2_8 = 1 << 8,
        EFlag2_9 = 1 << 9,
        EFlag2_10 = 1 << 10,
        EFlag2_11 = 1 << 11,
        EFlag2_12 = 1 << 12,
        EFlag2_13 = 1 << 13,
        EFlag2_14 = 1 << 14,
        EFlag2_15 = 1 << 15,
        EFlag2_16 = 1 << 16,
        EFlag2_17 = 1 << 17,
        EFlag2_18 = 1 << 18,
        EFlag2_19 = 1 << 19,
        EFlag2_20 = 1 << 20,
        EFlag2_21 = 1 << 21,
        EFlag2_22 = 1 << 22,
        EFlag2_23 = 1 << 23,
        EFlag2_24 = 1 << 24,
        EFlag2_25 = 1 << 25,
    };

public:
    RPBoxArm(RPBoxBoxer* pBoxer, int side);
    virtual ~RPBoxArm(); // at 0x8

    virtual void LoadResource();
    virtual void Reset();
    virtual void VF_0x14();
    virtual void Calc();
    virtual void VF_0x1C();
    virtual void CalcMtx();
    virtual void AddGravity(f32 accel);
    virtual void ClearHit();
    virtual void CalcPose();
    virtual void CalcSpring();
    virtual void ApplyCollision();
    virtual void SetHitFlag(u32 flag);
    virtual BOOL IsCollide();
    virtual BOOL IsState(int state);
    virtual EKind GetKind() { return EKind_Arm; }
    virtual void Integrate(f32 linRate, f32 angRate);
    /**
     * @brief Called when this arm touches an arm of the other boxer
     */
    virtual void TouchArm(RPBoxArm* pArm); // at 0x50

    /**
     * @brief Sets the radius of the collider
     *
     * @param kind 0 for the sandbags, 1 for the balls
     */
    void SetColliderKind(int kind);

    /**
     * @brief Gets the ratio of mpBlendArm, only for the trainer
     */
    f32 GetBlendArmRatio() const;
    /**
     * @brief Gets how far the punch is, from 0 to 2 (guess)
     */
    f32 GetPunchFrame() const;

    /**
     * @brief Calculates where a punch would end
     *
     * @param[out] pTargets Miss, hit and block (guess)
     */
    void CalcTargets(nw4r::math::VEC3* pTargets);
    void CalcGuardPose(RPBoxPose* pPose);
    void CalcGuardMtx(nw4r::math::MTX34* pMtx,
                      const nw4r::math::VEC3* pAngle);
    void CalcGuardPos(nw4r::math::VEC3* pPos, const nw4r::math::VEC3* pTilt);
    void CalcPunchHit();
    inline void CalcTiredRatio();

    /**
     * @brief Gets the other arm of the same boxer
     */
    inline RPBoxArm* GetOther() const;

    /**
     * @brief Gets the side of this arm, see gRPBoxSideSigns
     */
    int GetSide() const {
        return mSide;
    }
    bool IsFlag2(u32 flag) const {
        return mFlags2 & flag;
    }
    //! Tests whether the punch broke the sandbag (guess)
    BOOL IsCrash() const {
        return (mFlags2 >> 9) & 1;
    }
    int GetPunchKind() const {
        return mPunch.mKind;
    }
    int GetAction() const {
        return mActionMgr.GetState();
    }
    //! Gets the result of the punch in the terms of RPBoxDirector
    int GetHitStrength() const {
        return mPunch.unk114;
    }

public:
    int mSide;                          // at 0x148
    int mPunchNo;                       // at 0x14C
    RPBoxSpring* mpSpring;              // at 0x150
    RPUtlCollider* mpCollider;          // at 0x154
    f32 mPunchRatio;                    // at 0x158
    f32 mPosRatio;                      // at 0x15C
    f32 mRotRatio;                      // at 0x160
    f32 unk164;                         // at 0x164
    RPBoxPose mGuardPose;               // at 0x168, in world space
    RPBoxPose mLocalPose;               // at 0x1A4, guard before mUpperMtx
    RPBoxPose mStartPose;               // at 0x1E0
    RPBoxPose mTargetPose;              // at 0x21C
    RPBoxPose mPose;                    // at 0x258
    char unk294[0x2A0 - 0x294];
    nw4r::math::VEC3 unk2A0;            // at 0x2A0
    f32 unk2AC;                         // at 0x2AC
    RPBoxStateMgr<EPunch> mPunchMgr;    // at 0x2B0
    RPBoxPunch mPunch;                  // at 0x2D0
    nw4r::math::VEC3 mFixedTilt;        // at 0x414
    f32 mFixedRatio;                    // at 0x420
    f32 mPosRate;                       // at 0x424
    f32 mRotRate;                       // at 0x428
    nw4r::math::VEC3 mTilt;             // at 0x42C
    nw4r::math::VEC3 mSmoothTilt;       // at 0x438
    nw4r::math::VEC3 mGuardPos;         // at 0x444
    nw4r::math::VEC3 mAngle;            // at 0x450
    nw4r::math::VEC3 unk45C;            // at 0x45C
    nw4r::math::VEC3 mShoulderPos;      // at 0x468
    nw4r::math::VEC3 unk474;            // at 0x474
    nw4r::math::VEC3 unk480;            // at 0x480
    nw4r::math::VEC3 mElbowPos;         // at 0x48C
    nw4r::math::VEC3 mElbowDir;         // at 0x498
    nw4r::math::VEC3 unk4A4;            // at 0x4A4
    nw4r::math::VEC3 mTargets[3];       // at 0x4B0
    RPBoxStateMgr<EAction> mActionMgr;  // at 0x4D4
    RPBoxStateMgr<ETilt> mTiltMgr;      // at 0x4F4
    RPBoxStateMgr<EUnk514> unk514;      // at 0x514
    f32 unk534;                         // at 0x534
    RPBoxMtxBlendLoop* mpBlendLoop;     // at 0x538
    RPBoxMtxBlendArm* mpBlendArm;       // at 0x53C
    RPBoxMtxComplementer mLowerMtx;     // at 0x540, elbow to hand
    RPBoxMtxComplementer mUpperMtx;     // at 0x5DC, shoulder to elbow
    int mTouchSide;                     // at 0x678
    f32 mTouchRight;                    // at 0x67C
    u32 mFlags2;                        // at 0x680
    RPUtlRingBuffer<nw4r::math::VEC3>* mpPosHistory;  // at 0x684
    RPUtlRingBuffer<nw4r::math::VEC3>* mpTiltHistory; // at 0x688

public:
    /**
     * @brief Collider of an arm
     */
    class Collider : public RPUtlCollider {
    public:
        Collider(RPBoxArm* pArm) : mpArm(pArm) {}
        virtual ~Collider(); // at 0x8

        virtual void VF_0xC();
        virtual void OnHit(RPUtlCollider* pOther, const RPUtlColliderHit* pHit,
                           f32 step);

    private:
        RPBoxArm* mpArm; // at 0x60
        f32 mSpeed;      // at 0x64
    };
};

inline RPBoxArm::~RPBoxArm() {}
inline RPBoxArm::Collider::~Collider() {}

//! @}

#endif
