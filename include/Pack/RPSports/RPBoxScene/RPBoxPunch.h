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
// guesses.

/**
 * @brief Punch of one arm: its path, its progress and what it hits
 * @details RPBoxArm owns it, starts it and blends the pose of the arm with its
 * progress. The collider of the arm calls Hit, then ApplyHit gives the punch to
 * the target as an RPBoxPunchHit. That struct has to keep the layout of this
 * class.
 *
 * The glove goes along a straight line, plus an offset to the side that makes
 * the curve of a hook or an uppercut.
 */
class RPBoxPunch {
public:
    /**
     * @brief Kind of punch
     */
    enum EKind {
        EKind_Jab, //!< Start turns a first straight of the other hand into it
        EKind_Straight,
        EKind_BodyBlow,
        EKind_Uppercut,
        EKind_Hook,
        EKind_Show, //!< Hits nothing, for a boxer outside of a fight

        EKind_Max
    };

    EKind GetKind() const {
        return static_cast<EKind>(mKind);
    }
    int GetResult() const {
        return mResult;
    }
    /**
     * @brief Gets the progress of the stop after a hit or a miss, 0 to 1
     */
    f32 GetStopRatio() const {
        return mStopRatio;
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
        EState_Start, //!< Never reached
        EState_Wait,  //!< Not punching
        EState_Go,
        EState_Hit, //!< Stopped by what it hit, or at the end of a miss
        EState_Back,
    };

    /**
     * @brief Result of the punch
     */
    enum EResult {
        EResult_None,      //!< Nothing yet, a miss, or a punch that was stopped
        EResult_Glove,     //!< Blocked by a guard
        EResult_MeetPunch, //!< Met another punch, never happens
        EResult_Head,
        EResult_Body,
        EResult_Cross, //!< Blocked by crossed arms (guess), never happens
        EResult_Dodged,
        EResult_Mitt,     //!< Mitt that was held out
        EResult_MittFoul, //!< Mitt that was not held out
        EResult_Sandbag,
        EResult_10, //!< Never set
    };

    /**
     * @brief Strength of a hit
     */
    enum EStrength {
        EStrength_None,
        EStrength_Light,
        EStrength_Middle,
        EStrength_Hard,
        EStrength_Counter,
    };

    enum {
        EFlag_First = 1 << 2,        //!< Straight that starts a combination
        EFlag_Counter = 1 << 3,      //!< Also set for a counter after a dodge
        EFlag_MainHand = 1 << 5,
        EFlag_Tired = 1 << 6,        //!< Stops for longer, never read
        EFlag_DodgeCounter = 1 << 7, //!< Counter after a dodge
        EFlag_TargetDown = 1 << 8,   //!< Knockdown, or the sandbag broke
    };

public:
    int mSide;                        // at 0x0
    RPBoxStateMgr<EState> mStateMgr;  // at 0x4
    int mKind;                        // at 0x24
    f32 mPower;                       // at 0x28, of the swing, at least 0.1
    nw4r::math::VEC3 mDir;            // at 0x2C
    char unk38[0x44 - 0x38];          // at 0x38, never used
    nw4r::math::VEC3 mStartPos;       // at 0x44, never read
    nw4r::math::VEC3 mTargetPos;      // at 0x50, never read
    nw4r::math::VEC3 mTilt;           // at 0x5C, of the controller
    f32 mTargetTurn;                  // at 0x68, of the glove, in half turns
    f32 mOffsetTurn;                  // at 0x6C, of mOffsetDir, in half turns
    f32 mAccel;                       // at 0x70, blend to the speed per step
    f32 mNearRatio;                   // at 0x74, never read
    u16 mCombo;                       // at 0x78, punches before this one
    nw4r::math::MTX34 mMtx;           // at 0x7C, Z goes along the punch
    f32 mOffsetRatio;                 // at 0xAC, length of mOffset
    f32 mHitOffsetRatio;              // at 0xB0, mOffsetRatio at the hit
    nw4r::math::VEC3 mOffsetDir;      // at 0xB4, in the space of mMtx
    nw4r::math::VEC3 mOffset;         // at 0xC0, away from the straight line
    u16 mStartFrame;                  // at 0xCC, always 0
    f32 mDamageRate;                  // at 0xD0, damage of the kind
    f32 mDistanceInv;                 // at 0xD4, 1 / length of the line
    f32 mForceRate;                   // at 0xD8, 1 for every punch
    f32 unkDC;                        // at 0xDC, set to 0, never read
    f32 mDamageBase;                  // at 0xE0, added by a counter
    // In units per frame
    f32 mSpeed;                       // at 0xE4
    f32 mGoSpeed;                     // at 0xE8
    f32 mBackSpeed;                   // at 0xEC
    f32 mHitPower;                    // at 0xF0, how straight it hit, 0.1 to 1
    // Progress at the hit, or at the end of a miss
    f32 mHitRatio;                    // at 0xF4
    f32 mHitPosRatio;                 // at 0xF8
    f32 mHitRotRatio;                 // at 0xFC
    f32 mHitRatioMax;                 // at 0x100, end of a miss, always 1
    f32 unk104;                       // at 0x104, set to 0, never read
    f32 mStopRatio;                   // at 0x108, see GetStopRatio
    u16 mFlags;                       // at 0x10C
    u16 mHitStop;                     // at 0x10E, length of the stop in frames
    int mResult;                      // at 0x110
    int mStrength;                    // at 0x114, see EStrength
    nw4r::math::VEC3 mHitPos;         // at 0x118
    nw4r::math::VEC3 mForce;          // at 0x124, push for the target
    nw4r::math::VEC3 mHitOtherPos;    // at 0x130, never read
    RPBoxHitTarget* mpTarget;         // at 0x13C, until ApplyHit

public:
    RPBoxPunch(int side);
    virtual ~RPBoxPunch() {} // at 0x8

    void Reset();
    void Cancel();
    void Calc();

    void Start(int kind, const nw4r::math::VEC3* pTilt,
               const nw4r::math::VEC3* pPos, const RPBoxPose* pTarget,
               const nw4r::math::MTX34* pMtx, BOOL isMainHand, u16 combo,
               f32 power, f32 rate, f32 nearRatio);
    void CalcTarget(nw4r::math::MTX34* pMtx);

    void CalcRatio(f32* pRatio, f32* pPosRatio, f32* pRotRatio, f32 min);

    BOOL Hit(RPBoxHitTarget* pTarget, int result,
             const nw4r::math::VEC3* pPos, const nw4r::math::VEC3* pOtherPos,
             f32 power);
    void ApplyHit();

    void SetTired();
    void ClearHitStop();

    u16 GetHitFrame() const;
    f32 GetReach(int isShow) const;
    f32 GetHealthRate() const;

    /**
     * @brief Gets the damage of the hit, with the power of a counter
     */
    f32 GetDamage() const {
        f32 power = mPower * mHitPower;
        return mDamageRate * power + mDamageBase;
    }

    /**
     * @brief Gets the damage of a perfect hit, without the power of a counter
     * @details RPBoxStamina::Consume takes it as the size of the punch.
     */
    f32 GetPower() const {
        return mPower * mDamageRate;
    }
};

//! @}

#endif
