#ifndef RP_SPORTS_TNS_SWING_H
#define RP_SPORTS_TNS_SWING_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBall;
class RPTnsPlayer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Swing of a player's racket
 *
 * @details Every RPTnsPlayer has one. At the start of a swing, FindHit
 * simulates it to see whether it will hit the ball. SubCalc then turns the
 * racket and hits the ball at that moment.
 *
 * The angles are in radians, in the player's own half: 0 points at the net and
 * positive angles are on the right side. The pitch turns the racket up or down
 * around that direction, and its sign is turned on the left side.
 */
class RPTnsSwing : public RP_DEBUG_STUB_2 {
public:
    enum EState {
        EState_Forehand, //!< Swing on the right side, also for the left hand
        EState_Backhand, //!< Swing on the left side
        EState_Serve,    //!< Swing on the side of the player's hand
        EState_None,     //!< No swing
    };

public:
    RPTnsSwing();
    virtual ~RPTnsSwing(); // at 0x8

    void Reset();

    void PreCalc();
    void SubCalc();
    void Calc();

    BOOL Step();
    void Start(int type);

    BOOL IsInArea(const nw4r::math::VEC3* pBallPos,
                  const nw4r::math::VEC3* pCenter, f32 angle, f32 min, f32 max,
                  f32 pitchRange, f32 angleRange) const;
    BOOL IsHit(const nw4r::math::VEC3* pBallPos);

    void SaveState();
    void RestoreState();

    RPTnsBall* Simulate(int type, f32* pAngle, nw4r::math::VEC3* pHitPos,
                        f32* pPitch, int delay);
    RPTnsBall* FindHit();

    void CalcReach(const nw4r::math::VEC3* pPos, f32* pPitch,
                   f32* pReach) const;
    void CalcRacket();

    void DisableHit();

public:
    RPTnsPlayer* mpPlayer;       // at 0x4
    int mState;                  // at 0x8, EState
    f32 mAngle;                  // at 0xC
    f32 mHitAngle;               // at 0x10
    f32 mHitPitch;               // at 0x14
    f32 mHitReach;               // at 0x18, from the center to the ball
    f32 mPitch;                  // at 0x1C, follows mTargetPitch
    f32 mTargetPitch;            // at 0x20
    nw4r::math::VEC3 mRacketPos; // at 0x24, of the handle, on the court
    RPUtlDir mRacketDir;         // at 0x30, on the court
    f32 mRemotePitch;            // at 0x54, set by RPTnsCtrlPlayer
    BOOL mIsMiss;                // at 0x58, the swing hits no ball
    int mSoundTime;              // at 0x5C, frames until the sound
    f32 mHeightRate;             // at 0x60, vertical reach (0-1)
    BOOL mIsHitEnable;           // at 0x64, FALSE from a toss to the swing
    f32 mStartAngle;             // at 0x68
    f32 mEndAngle;               // at 0x6C
    int mSavedState;             // at 0x70
    f32 mSavedAngle;             // at 0x74
};

//! @}

#endif
