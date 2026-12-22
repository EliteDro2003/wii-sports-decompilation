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
 */
class RPTnsSwing : public RP_DEBUG_STUB_2 {
public:
    enum EState {
        EState_Forehand,
        EState_Backhand,
        EState_Serve,
        EState_None,
    };

public:
    RPTnsSwing();
    virtual ~RPTnsSwing(); // at 0x8

    void Reset();

    void PreCalc();
    /**
     * @brief Moves the racket and hits the ball
     */
    void SubCalc();
    void Calc();

    /**
     * @brief Moves the racket by one ball step
     *
     * @return Whether the swing ended
     */
    BOOL Step();
    /**
     * @brief Starts a swing
     *
     * @param type EState
     */
    void Start(int type);

    /**
     * @brief Tests whether a ball is in the area that a swing covers
     *
     * @param pBallPos Position of the ball
     * @param pCenter Center of the swing
     * @param angle Angle of the racket
     * @param min Minimum distance
     * @param max Maximum distance
     * @param pitchRange Limit for the pitch of the racket
     * @param angleRange Limit for the difference from the angle of the racket
     */
    BOOL IsInArea(const nw4r::math::VEC3* pBallPos,
                  const nw4r::math::VEC3* pCenter, f32 angle, f32 min, f32 max,
                  f32 pitchRange, f32 angleRange) const;
    /**
     * @brief Tests whether the racket can hit a ball now
     */
    BOOL IsHit(const nw4r::math::VEC3* pBallPos) const;

    // These save the state and the angle, and go back to them
    void SaveState();
    void RestoreState();

    /**
     * @brief Tests whether a swing would hit the ball
     *
     * @param type Swing to test, EState
     * @param[out] pAngle Angle of the racket at the hit, in degrees (optional)
     * @param[out] pHitPos Position of the ball at the hit (optional)
     * @param[out] pPitch Pitch of the racket at the hit (optional)
     * @param delay Ball steps before the swing starts
     * @return Ball that the swing would hit, or NULL
     */
    RPTnsBall* Simulate(int type, f32* pAngle, nw4r::math::VEC3* pHitPos,
                        f32* pPitch, int delay);
    /**
     * @brief Finds the hit of the current swing
     *
     * @return Ball that the swing will hit, or NULL
     */
    RPTnsBall* FindHit();

    /**
     * @brief Gets the pitch and the reach that put the racket on a position
     */
    void CalcReach(const nw4r::math::VEC3* pPos, f32* pPitch,
                   f32* pReach) const;
    /**
     * @brief Updates the position and the orientation of the racket
     */
    void CalcRacket();

    /**
     * @brief Stops the swing from hitting another ball
     */
    void DisableHit();

public:
    RPTnsPlayer* mpPlayer;       // at 0x4
    int mState;                  // at 0x8, EState
    f32 mAngle;                  // at 0xC
    f32 mHitAngle;               // at 0x10
    f32 mHitPitch;               // at 0x14
    f32 mHitReach;               // at 0x18
    f32 mPitch;                  // at 0x1C
    f32 mTargetPitch;            // at 0x20
    nw4r::math::VEC3 mRacketPos; // at 0x24
    RPUtlDir mRacketDir;         // at 0x30
    f32 mRemotePitch;            // at 0x54
    BOOL mIsMiss;                // at 0x58, the swing hits no ball
    int mSoundTime;              // at 0x5C
    f32 mHeightRate;             // at 0x60
    BOOL mIsHitEnable;           // at 0x64
    f32 mStartAngle;             // at 0x68
    f32 mEndAngle;               // at 0x6C
    int mSavedState;             // at 0x70
    f32 mSavedAngle;             // at 0x74
};

//! @}

#endif
