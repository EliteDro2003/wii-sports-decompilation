#ifndef RP_SPORTS_GOL_BALL_H
#define RP_SPORTS_GOL_BALL_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>
#include <Pack/RPSports/RPGolScene/RPGolUtlVec.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolRumble;
class RPGolSound;
class RPGolSwing;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Buffer that keeps the last few values
 */
template <typename T> class RPGolRing {
public:
    RPGolRing(int size);

    /**
     * @brief Sets every value
     */
    void Fill(const T& rValue) {
        for (int i = 0; i < mSize; i++) {
            mpBuffer[i] = rValue;
        }
        mIndex = 0;
    }

    void Copy(const RPGolRing& rOther) {
        for (int i = 0; i < mSize; i++) {
            mpBuffer[i] = rOther.mpBuffer[i];
        }
        mIndex = rOther.mIndex;
    }

    /**
     * @brief Replaces the oldest value
     */
    void Push(const T& rValue) {
        mpBuffer[mIndex] = rValue;
        mIndex++;
        if (mIndex >= mSize) {
            mIndex = 0;
        }
    }

    /**
     * @brief Gets an earlier value
     *
     * @param n Age of the value (0 for the newest)
     */
    T& GetLast(int n) const {
        return mpBuffer[(mSize + (mIndex - (n + 1))) % mSize];
    }

    T& operator[](int i) const {
        return mpBuffer[i];
    }

public:
    T* mpBuffer; // at 0x0
    int mSize;   // at 0x4
    int mIndex;  // at 0x8, next value to replace
};

template <typename T> RPGolRing<T>::RPGolRing(int size) {
    if (size > 0) {
        mpBuffer = new T[size];
    }
    mSize = size;
    mIndex = 0;
}

/**
 * @brief Golf ball
 * @details RPGolBallManager owns the ball of each player. RPGolClubManager has
 * one more to look for the best power.
 *
 * Lengths are in units of the course (ten per meter). Speeds are in units per
 * step. A frame has STEP_NUM steps.
 *
 * Each step (Step) moves the ball, and then tests it against the trees, the
 * pin, the targets and the ground. These functions correct the position and the
 * velocity. Many of them take a parameter "last": a simulated ball only has
 * sounds and effects in a step with last = TRUE.
 *
 * Two static balls simulate the shot ahead of the drawn ball:
 * - While the swing still changes the shot (mpSwing), CalcSwing launches the
 *   shot again in each frame, and copies the result into the ball.
 * - After that the ball moves on its own. CalcPredict simulates the rest of the
 *   shot, 60 frames in each frame. The cameras and the sequences use the
 *   results (mLandPos, mEndPos, ...).
 */
class RPGolBall : public RPGolModel {
public:
    /**
     * @brief What happened to the ball
     */
    enum EState {
        EState_Normal,
        EState_Water,
        EState_OB,     //!< Over ground with the attribute OB2
        EState_Valley, //!< Touched ground with the attribute Valley
    };

    //! Number of simulation steps in one frame
    enum { STEP_NUM = 4 };
    //! Steps after which the ball stops (30 seconds)
    enum { MAX_STEP = 1800 * STEP_NUM };

    /**
     * @brief Ground contact of one step
     */
    struct Contact {
        u16 attr;         // at 0x0, RPGolKColManager::EAttribute, 0 in the air
        RPGolVec3 normal; // at 0x4

        Contact();
        Contact(u16 a, const RPGolVec3& rNormal) : attr(a), normal(rNormal) {}
        ~Contact() {}
    };

public:
    RPGolBall(bool simulated = false);
    virtual ~RPGolBall() {} // at 0x8

    static void InitTables();
    static void CreateSimBalls();

    void LoadResource(int player);
    void Reset();
    void SetupShot();

    void CopyPrediction(const RPGolBall* pBall, const RPGolBall* pFlags);
    void CopyState(const RPGolBall* pBall, BOOL flags);

    void CalcModel(BOOL marker);

    /**
     * @name Shot
     */
    /**@{*/
    void Shoot(const RPGolVec3& rVel, RPGolSwing* pSwing, f32 spin,
               f32 sideSpin);
    void ShootDirect(const RPGolVec3& rVel, f32 spin, f32 sideSpin);
    void StartMove(const RPGolVec3& rVel, f32 spin, f32 sideSpin);
    /**@}*/

    void Predict(int frame, BOOL copy);
    void PredictAll();
    void CalcPredict();
    void CalcSwing();
    void Step(BOOL last);

    void UpdateContact();
    void Move(BOOL last);
    void HitTree(BOOL last);
    void Reflect(RPGolVec3 normal, BOOL flat, f32 depth, f32 bounce,
                 f32 friction);
    void HitPole(BOOL last);
    BOOL HitFlag(BOOL last);
    void HitGround(BOOL target, BOOL last);

    void DrawShadow();

    static f32 GetScaleDepth();
    static f32 GetRadius();

    BOOL IsFlying() const;

    void ShootSwing(f32 power, RPGolSwing* pSwing);
    void Stop();
    BOOL FindDropPos(RPGolVec3* pPos, u16* pAttr) const;
    void CalcEffect();
    void FollowTarget();
    BOOL IsTimeUp() const;
    void CalcSound();
    void PlayBound(u16 attr, BOOL last, f32 speed);
    BOOL IsInCup() const;
    BOOL IsEndInCup() const;
    bool IsOnGreen() const;
    BOOL IsOnTee() const;
    BOOL IsHitPin() const {
        return mIsHitPin;
    }
    f32 GetCupDistance() const;
    void HideTee();

    /**
     * @brief Tests whether the simulation has reached the end of the shot
     */
    BOOL IsPredicted() const {
        return mpSwing == NULL && mEndFrame >= 0;
    }

    void StopImpl(BOOL last);
    BOOL IsFlyingImpl() const;
    bool IsMoving() const {
        return mIsMoving;
    }

    // MATCH: These have no symbols and their names are guesses, but some code
    // only matches with them.
    int GetFrame() const {
        return mFrame;
    }
    int GetLandFrame() const {
        return mLandFrame;
    }
    int GetEndFrame() const {
        return mEndFrame;
    }
    int GetNearestFrame() const {
        return mNearestFrame;
    }
    BOOL HitTarget(BOOL last);

public:
    bool mIsSimulated;       // at 0x50, sounds and effects only on request
    int mStep;               // at 0x54, steps since the shot
    int mFrame;              // at 0x58, frames since the shot
    bool mIsMoving;          // at 0x5C
    bool mIsReady;           // at 0x5D, not shot yet
    bool mIsHitPin;          // at 0x5E, hit the flag (not the pole)
    RPGolVec3 mPrevPos;      // at 0x60, position after the last Move
    RPGolVec3 mNormal;       // at 0x6C, mean of the contacts, length 1
    RPGolVec3 mVelocity;     // at 0x78
    f32 mSpeed;              // at 0x84, length of mVelocity
    f32 mSpin;               // at 0x88, lifts the ball
    f32 mSideSpin;           // at 0x8C, positive curves to the left
    u16 mAttr;               // at 0x90, RPGolKColManager::EAttribute, 0 in air
    u16 mGroundAttr;         // at 0x92, last mAttr while not flying (IsFlying)
    int mRestCount;          // at 0x94, steps in which it hardly moved
    int mState;              // at 0x98, see EState
    int mStateCount;         // at 0x9C, steps in this state, see PlayBound
    RPGolRing<Contact> mContacts; // at 0xA0, contacts of the last four steps
    RPGolVec3 mGroundPos;    // at 0xAC, last ground below, no water or cliff
    bool mIsOnTarget;        // at 0xB8, stopped on a target
    int mTarget;             // at 0xBC, index of the last target it touched
    RPGolVec3 mTargetPos;    // at 0xC0, position relative to a moving target

    /**
     * @name Results of the simulation
     * @details The frames count from the shot. -1 means not reached yet.
     */
    /**@{*/
    RPGolVec3 mSimPos;     // at 0xCC, position of the simulated ball
    RPGolVec3 mLandPos;    // at 0xD8, first contact with the ground or water
    RPGolVec3 mEndPos;     // at 0xE4
    RPGolVec3 mNearestPos; // at 0xF0, nearest to the pin, seen from above
    RPGolVec3 mHighestPos; // at 0xFC, before it lands
    int mSimFrame;         // at 0x108, last simulated frame
    int mLandFrame;        // at 0x10C
    int mCupInFrame;       // at 0x110
    int mEndFrame;         // at 0x114
    int mNearestFrame;     // at 0x118
    int mHighestFrame;     // at 0x11C
    u16 mEndAttr;          // at 0x120, RPGolKColManager::EAttribute
    int mEndState;         // at 0x124, see EState
    bool mIsSimHitPin;     // at 0x128, mIsHitPin of the simulated ball
    bool mIsSimStarted;    // at 0x129, never read
    RPGolVec3 mNearestTargetPos; // at 0x12C, target near mLandPos, only copied
    /**@}*/

    RPGolSwing* mpSwing;     // at 0x138, swing that still changes the shot
    RPSysEffect* mpTail;     // at 0x13C
    RPSysEffect* mpTeeSet;   // at 0x140
    RPGolSound* mpSound;     // at 0x144
    bool mIsLeafReady;       // at 0x148, no sound of leaves yet in this shot
    bool mIsCupSoundPlayed;  // at 0x149
    bool mIsFlagSoundPlayed; // at 0x14A
    bool mIsBounced;         // at 0x14B, touched the ground since the shot
    RPGolRumble* mpRumble;   // at 0x14C
    RPGolModel mMarker;      // at 0x150
    RPGolVec3 mRollAxis;     // at 0x1A0, radians per step, only for the model

private:
    static f32 sFriction[17]; // By RPGolKColManager::EAttribute
    static f32 sBounce[17];   // By RPGolKColManager::EAttribute

    static RPGolBall* spSimBall;   // Runs ahead of the current ball
    static RPGolBall* spSwingBall; // Keeps the start of the shot in the swing

    // Last three points of the search in FindDropPos
    static RPGolRing<RPGolVec3>* spPosRing;
    static RPGolRing<bool>* spFlagRing;
    static RPGolRing<u16>* spAttrRing;
};

//! @}

#endif
