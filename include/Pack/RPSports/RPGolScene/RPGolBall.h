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
 *
 * The balls of the players follow a simulated ball, which runs ahead of them.
 */
class RPGolBall : public RPGolModel {
public:
    /**
     * @brief What happened to the ball
     */
    enum EState {
        EState_Normal,
        EState_Water,
        EState_OB,
        EState_3,
    };

    //! Number of simulation steps in one frame
    enum { STEP_NUM = 4 };
    //! Steps after which the ball stops (30 seconds)
    enum { MAX_STEP = 1800 * STEP_NUM };

    /**
     * @brief Ground contact of one step
     */
    struct Contact {
        u16 attr;         // at 0x0, ground attribute (0 in the air)
        RPGolVec3 normal; // at 0x4

        Contact();
        Contact(u16 a, const RPGolVec3& rNormal) : attr(a), normal(rNormal) {}
        ~Contact() {}
    };

public:
    /**
     * @brief Constructor
     *
     * @param simulated Whether the ball has no effects and sounds
     */
    RPGolBall(bool simulated = false);
    virtual ~RPGolBall() {} // at 0x8

    // Sets the bounce and friction of each ground attribute
    static void InitTables();
    // Creates the simulated balls
    static void CreateSimBalls();

    void LoadResource(int player);
    void Reset();
    /**
     * @brief Prepares the ball for the next shot
     */
    void SetupShot();

    void CopyPrediction(const RPGolBall* pBall, const RPGolBall* pFlags);
    void CopyState(const RPGolBall* pBall, BOOL flags);

    /**
     * @brief Draws the model, or only the marker
     */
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

    /**
     * @brief Runs the simulation
     *
     * @param frame Last frame to simulate, or negative for no limit
     * @param sound Whether to play sounds and copy the final state
     */
    void Predict(int frame, BOOL copy);
    void PredictAll();
    void CalcPredict();
    void CalcSwing();
    /**
     * @brief Moves the ball by one step
     *
     * @param last Whether to start sounds and effects
     */
    void Step(BOOL last);

    void fn_80299528();
    void fn_80298E70(BOOL last);
    void fn_80298C98(BOOL last);
    void fn_80298A44(RPGolVec3 normal, BOOL flat, f32 depth, f32 bounce,
                     f32 friction);
    void fn_802988E0(BOOL last);
    BOOL fn_802985B8(BOOL last);
    void fn_80297A00(BOOL target, BOOL last);

    void DrawShadow();

    // NOTE: These two only return a constant.
    static f32 fn_80297924();
    static f32 fn_8029792C();

    /**
     * @brief Tests whether the ball does not touch the ground
     */
    BOOL IsFlying() const;

    void ShootSwing(f32 power, RPGolSwing* pSwing);
    /**
     * @brief Stops the ball, unless a swing is still active
     */
    void Stop();
    BOOL fn_802974B0(RPGolVec3* pPos, u16* pAttr) const;
    void CalcEffect();
    void fn_802973DC();
    BOOL IsTimeUp() const;
    void CalcSound();
    void PlayBound(u16 attr, BOOL last, f32 speed);
    BOOL IsInCup() const;
    BOOL IsEndInCup() const;
    /**
     * @brief Tests whether the ball is on the green
     */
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

    // NOTE: Names are guesses. They have no symbols, but some code only matches
    // with them.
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
    /**
     * @brief Moves the ball out of a target
     */
    BOOL HitTarget(BOOL last);

public:
    bool mIsSimulated;       // at 0x50
    int mStep;               // at 0x54
    int mFrame;              // at 0x58
    bool mIsMoving;          // at 0x5C
    bool mIsReady;           // at 0x5D
    bool mIsHitPin;          // at 0x5E
    RPGolVec3 mPrevPos;      // at 0x60
    RPGolVec3 mNormal;       // at 0x6C, sum of the contacts
    RPGolVec3 mVelocity;     // at 0x78
    f32 mSpeed;              // at 0x84
    f32 mSpin;               // at 0x88
    f32 mSideSpin;           // at 0x8C
    u16 mAttr;               // at 0x90, ground attribute
    u16 mGroundAttr;         // at 0x92, last ground attribute
    int mRestCount;          // at 0x94
    int mState;              // at 0x98
    int mStateCount;         // at 0x9C
    RPGolRing<Contact> mContacts; // at 0xA0
    RPGolVec3 mGroundPos;    // at 0xAC, last position on the ground
    bool unkB8;              // at 0xB8
    int unkBC;               // at 0xBC
    RPGolVec3 unkC0;         // at 0xC0

    /**
     * @name Results of the simulation
     */
    /**@{*/
    RPGolVec3 mSimPos;     // at 0xCC
    RPGolVec3 mLandPos;    // at 0xD8
    RPGolVec3 mEndPos;     // at 0xE4
    RPGolVec3 mNearestPos; // at 0xF0
    RPGolVec3 mHighestPos; // at 0xFC
    int mSimFrame;         // at 0x108
    int mLandFrame;        // at 0x10C
    int mCupInFrame;       // at 0x110
    int mEndFrame;         // at 0x114
    int mNearestFrame;     // at 0x118
    int mHighestFrame;     // at 0x11C
    u16 mEndAttr;          // at 0x120
    int mEndState;         // at 0x124
    bool mIsSimHitPin;     // at 0x128
    bool unk129;           // at 0x129
    RPGolVec3 unk12C;      // at 0x12C
    /**@}*/

    RPGolSwing* mpSwing;     // at 0x138
    RPSysEffect* mpTail;     // at 0x13C
    RPSysEffect* mpTeeSet;   // at 0x140
    RPGolSound* mpSound;     // at 0x144
    bool unk148;             // at 0x148
    bool unk149;             // at 0x149, set once the cup sound is played
    bool unk14A;             // at 0x14A
    bool unk14B;             // at 0x14B
    RPGolRumble* mpRumble;   // at 0x14C
    RPGolModel mMarker;      // at 0x150
    RPGolVec3 mRollAxis;     // at 0x1A0

private:
    static f32 sFriction[17];
    static f32 sBounce[17];

    static RPGolBall* spSimBall;
    static RPGolBall* spSwingBall;
    static RPGolRing<RPGolVec3>* spPosRing;
    static RPGolRing<bool>* spFlagRing;
    static RPGolRing<u16>* spAttrRing;
};

//! @}

#endif
