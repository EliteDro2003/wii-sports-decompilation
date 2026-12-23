#ifndef RP_SPORTS_BOX_PUNCH_H
#define RP_SPORTS_BOX_PUNCH_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxHitTarget;
struct RPBoxPose;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses. RPBoxPunchHit is the view that the targets have of this class.

/**
 * @brief Punch of one arm
 */
class RPBoxPunch {
public:
    /**
     * @brief Kind of punch
     */
    enum EKind {
        EKind_0,
        EKind_1,
        EKind_2,
        EKind_3,
        EKind_4,
        EKind_5,

        EKind_Max
    };

    EKind GetKind() const {
        return static_cast<EKind>(mKind);
    }
    int GetResult() const {
        return mResult;
    }
    /**
     * @brief Gets the progress of the stop after a hit
     */
    f32 GetStopRatio() const {
        return unk108;
    }
    f32 GetHitRatio() const {
        return mHitRatio;
    }
    f32 GetHitRatioMax() const {
        return mHitRatioMax;
    }

    /**
     * @brief Part of the punch
     */
    enum EState {
        EState_Start,
        EState_Wait, //!< Not punching
        EState_Go,
        EState_Hit, //!< Stopped by what it hit
        EState_Back,
    };

    /**
     * @brief Result of the punch
     */
    enum EResult {
        EResult_None,
        EResult_Glove,
        EResult_Block,
        EResult_Head,
        EResult_Body,
        EResult_Cross,
        EResult_Ball,
        EResult_7,
        EResult_8,
        EResult_Sandbag,
        EResult_10,
    };

    enum {
        EFlag_First = 1 << 2, //!< First punch of a combination (guess)
        EFlag_3 = 1 << 3,
        EFlag_Front = 1 << 5,
        EFlag_Tired = 1 << 6,
        EFlag_7 = 1 << 7, //!< Counters the other boxer (guess)
        EFlag_HitEnd = 1 << 8,
    };

public:
    int mSide;                        // at 0x0
    RPBoxStateMgr<EState> mStateMgr;  // at 0x4
    int mKind;                        // at 0x24
    f32 mPower;                       // at 0x28
    nw4r::math::VEC3 mDir;            // at 0x2C
    char unk38[0x44 - 0x38];
    nw4r::math::VEC3 mStartPos;       // at 0x44
    nw4r::math::VEC3 mTargetPos;      // at 0x50
    nw4r::math::VEC3 mTilt;           // at 0x5C
    f32 mTargetTurn;                  // at 0x68, in half turns
    f32 mOffsetTurn;                  // at 0x6C, in half turns
    f32 mAccel;                       // at 0x70
    f32 mHeight;                      // at 0x74
    u16 mCombo;                       // at 0x78
    nw4r::math::MTX34 mMtx;           // at 0x7C, along the punch
    f32 mOffsetRatio;                 // at 0xAC
    f32 mHitOffsetRatio;              // at 0xB0
    nw4r::math::VEC3 mOffsetDir;      // at 0xB4
    nw4r::math::VEC3 mOffset;         // at 0xC0, side of the straight line
    u16 mStartFrame;                  // at 0xCC
    f32 unkD0;                        // at 0xD0
    f32 mDistanceInv;                 // at 0xD4
    f32 mForceRate;                   // at 0xD8
    f32 unkDC;                        // at 0xDC
    f32 unkE0;                        // at 0xE0
    f32 mSpeed;                       // at 0xE4
    f32 mGoSpeed;                     // at 0xE8
    f32 mBackSpeed;                   // at 0xEC
    f32 mHitPower;                    // at 0xF0, from 0 to 1
    f32 mHitRatio;                    // at 0xF4
    f32 mHitPosRatio;                 // at 0xF8
    f32 mHitRotRatio;                 // at 0xFC
    f32 mHitRatioMax;                 // at 0x100
    f32 unk104;                       // at 0x104
    f32 unk108;                       // at 0x108, progress of the stop
    u16 mFlags;                       // at 0x10C
    u16 mHitStop;                     // at 0x10E
    int mResult;                      // at 0x110
    int unk114;                       // at 0x114, strength of the hit (guess)
    nw4r::math::VEC3 mHitPos;         // at 0x118
    nw4r::math::VEC3 mForce;          // at 0x124
    nw4r::math::VEC3 mHitOtherPos;    // at 0x130
    RPBoxHitTarget* mpTarget;         // at 0x13C

public:
    RPBoxPunch(int side);
    virtual ~RPBoxPunch() {} // at 0x8

    void Reset();
    void Cancel();
    void Calc();

    /**
     * @brief Starts a punch
     *
     * @param kind Kind of punch
     * @param pTilt Tilt of the controller
     * @param pPos Start of the punch
     * @param pTarget Where it goes
     * @param pMtx Matrix of the arm
     * @param isFront Whether the arm is the front one
     * @param combo Number of punches before this one
     * @param speed Speed of the controller
     * @param rate Power of the boxer
     * @param height Scale of the speed
     */
    void Start(int kind, const nw4r::math::VEC3* pTilt,
               const nw4r::math::VEC3* pPos, const RPBoxPose* pTarget,
               const nw4r::math::MTX34* pMtx, BOOL isFront, u16 combo,
               f32 speed, f32 rate, f32 height);
    /**
     * @brief Calculates the matrix of the glove at the target
     *
     * @param[out] pMtx Matrix
     */
    void CalcTarget(nw4r::math::MTX34* pMtx);

    /**
     * @brief Calculates how far the arm is along the punch
     *
     * @param[in,out] pRatio Progress of the punch
     * @param[out] pPosRatio Progress of the position
     * @param[out] pRotRatio Progress of the rotation
     * @param min Least progress on the way back
     */
    void CalcRatio(f32* pRatio, f32* pPosRatio, f32* pRotRatio, f32 min);

    /**
     * @brief Records what the punch hit
     *
     * @return Whether the punch could hit
     */
    BOOL Hit(RPBoxHitTarget* pTarget, int result,
             const nw4r::math::VEC3* pPos, const nw4r::math::VEC3* pOtherPos,
             f32 power);
    /**
     * @brief Gives the punch to the target that it hit
     */
    void ApplyHit();

    /**
     * @brief Makes the punch slow, for a boxer without stamina
     */
    void SetTired();
    /**
     * @brief Shortens the stop when both arms punch
     */
    void ClearHitStop();

    /**
     * @brief Gets the frame of the last possible hit
     */
    u16 GetHitFrame() const;
    /**
     * @brief Gets how far the arm reaches past the target
     */
    f32 GetReach(int kind) const;

    /**
     * @brief Gets the scale of the damage to stamina (guess)
     */
    f32 GetStaminaRate() const;

    f32 GetDamage() const {
        f32 power = mPower * mHitPower;
        return unkD0 * power + unkE0;
    }

    f32 GetPower() const {
        return mPower * unkD0;
    }
};

//! @}

#endif
