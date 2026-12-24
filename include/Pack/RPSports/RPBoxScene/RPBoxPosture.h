#ifndef RP_SPORTS_BOX_POSTURE_H
#define RP_SPORTS_BOX_POSTURE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxMtxComplementer.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;
class RPUtlRigid;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Balance of one boxer: where the body stands and how it sways, steps,
 * falls and gets up
 * @details RPBoxBoxer owns it. The body stands on one rigid body in the space
 * of the boxer. Hits push it away, then it comes back to the middle. mBaseMtx
 * is the result, the upper body and the arms start from it.
 */
class RPBoxPosture {
public:
    class Sway;

    /**
     * @brief State of the balance
     */
    enum EState {
        EState_Stand,
        EState_Fall,  //!< Loses the balance
        EState_Down,  //!< Lies on the floor
        EState_GetUp, //!< Gets the balance back
        EState_Up,    //!< Has it back, waits for Stand
    };

    /**
     * @brief Parts of the body that do not hold themselves up
     */
    enum {
        EFlag_Legs = 1 << 0,
        EFlag_Body = 1 << 1,
        EFlag_Head = 1 << 2,
        EFlag_Arms = 1 << 3,
    };

    /**
     * @brief Movements after a hit
     */
    enum EHit {
        EHit_Push,    //!< Flies away freely
        EHit_Stagger, //!< Then stays there for a moment

        EHit_Max
    };

public:
    RPBoxBoxer* mpBoxer;                // at 0x0
    nw4r::math::MTX34 mFeetMtx;         // at 0x4, moves the boxer to its feet
    nw4r::math::MTX34 mBaseMtx;         // at 0x34, base of the body in the ring
    nw4r::math::MTX34 mMoveMtx;         // at 0x64, sway, step and height
    nw4r::math::MTX34 unk94;            // at 0x94, always the identity
    nw4r::math::VEC3 mLean;             // at 0xC4, RPBoxWeave::mLean, smoothed
    RPBoxMtxComplementer mComplementer; // at 0xD0, from mMoveMtx to the motion
    Sway* mpSway;                       // at 0x16C
    RPBoxStateMgr<EState> mStateMgr;    // at 0x170
    nw4r::math::MTX34 mLeanMtx;         // at 0x190
    RPUtlRigid* mpRigid;                // at 0x1C0
    char unk1C4[0x1C8 - 0x1C4];         // at 0x1C4, never used
    f32 unk1C8;                         // at 0x1C8, set to 1, never read
    f32 mHeight;                        // at 0x1CC, how much the legs raise it
    f32 mNextHeight;                    // at 0x1D0, see RaiseHeight
    nw4r::math::VEC3 mSwayPos;          // at 0x1D4
    nw4r::math::VEC3 mStepPos;          // at 0x1E0
    f32 mStepFrame;                     // at 0x1EC, negative without a step
    f32 mStepLength;                    // at 0x1F0, in game frames
    nw4r::math::VEC3 mStepStart;        // at 0x1F4
    nw4r::math::VEC3 mStepEnd;          // at 0x200
    nw4r::math::VEC3 mShoulderOffset;   // at 0x20C, from the step
    nw4r::math::VEC3 mShoulderStart;    // at 0x218
    nw4r::math::VEC3 mShoulderEnd;      // at 0x224
    nw4r::math::VEC3 mPush;             // at 0x230, only used inside of Push
    // In simulation steps at normal speed, negative at the end
    f32 mHitFrames[EHit_Max];  // at 0x23C
    f32 mHitLengths[EHit_Max]; // at 0x244
    f32 mLegRatio;             // at 0x24C, never read
    nw4r::math::VEC3 unk250;   // at 0x250, set to 0, never read
    f32 mBalance;              // at 0x25C, 1 while it stands, 0 on the floor
    f32 mStandRatio;           // at 0x260, 1 while it stands, 0 while it falls
    f32 mFallSpeed;            // at 0x264, at least 0.1
    u32 mFlags;                // at 0x268
    f32 mGetUpSpeed;           // at 0x26C
    f32 mTurn;                 // at 0x270, in half turns, stays 0

public:
    /**
     * @brief Movement up and down while the boxer stands
     * @details Knockdowns make it change from the normal values to the ones
     * with "Tired" in the name.
     */
    // MATCH: The order of the virtual tables needs this class inside of
    // RPBoxPosture, after the state manager.
    class Sway {
    public:
        nw4r::math::VEC3 mPos; // at 0x0
        f32 mPhase;            // at 0xC, 0 to 2, for two cycles
        f32 unk10;             // at 0x10, set to 1, never read
        f32 mSpeed;            // at 0x14, of the phase, per game frame
        f32 mSpeedTired;       // at 0x18
        f32 mSplit;            // at 0x1C, part of a cycle above the middle
        f32 mSplitTired;       // at 0x20
        f32 mUp;               // at 0x24, height above the middle
        f32 mDown;             // at 0x28, depth below the middle
        f32 mUpTired;          // at 0x2C
        f32 mDownTired;        // at 0x30
        f32 mRandom;           // at 0x34, range of the changes of unk40
        f32 unk38;             // at 0x38, 0.3, never read
        f32 unk3C;             // at 0x3C, 0.2, never read
        f32 unk40;             // at 0x40, sum of random numbers, never used

    public:
        Sway();
        virtual ~Sway() {} // at 0x8

        void Calc(const RPBoxBoxer* pBoxer);
        void Reset();
    };

public:
    RPBoxPosture(RPBoxBoxer* pBoxer);
    virtual ~RPBoxPosture() {} // at 0x8

    void Reset();
    void Restart();
    void Calc();
    void CalcMtx();

    /**
     * @brief Starts to fall
     *
     * @param speed 1 to be down after 10 game frames
     */
    void Fall(f32 speed) {
        mFallSpeed = speed;
        mStateMgr.ChangeState(EState_Fall);
    }
    /**
     * @brief Starts to get up
     *
     * @param speed 1 to be up after 100 game frames
     */
    void GetUp(f32 speed) {
        mGetUpSpeed = speed;
        mStateMgr.ChangeState(EState_GetUp);
    }
    bool IsUp() const {
        return mStateMgr.GetState() == EState_Up;
    }
    /**
     * @brief Stands again, with all of the balance
     */
    void Stand() {
        mBalance = 1.0f;
        mStateMgr.ChangeState(EState_Stand);
    }

    /**
     * @brief Raises the height of the next frame, if it is lower
     */
    void RaiseHeight(f32 height) {
        mNextHeight = height > mNextHeight ? height : mNextHeight;
    }
    void CalcFeet();
    void CalcRigid();

    void Hit(f32 power, f32 linRate, f32 angRate, const nw4r::math::VEC3* pPos,
             const nw4r::math::VEC3* pForce);
    void Push(const RPBoxBoxer* pBoxer, const nw4r::math::VEC3* pPush);

    void GetRigidMtx(nw4r::math::MTX34* pMtx) const;
    f32 GetRigidHeight() const;

    /**
     * @brief Sets how much of the pose comes from the motion of the model
     */
    void SetBlendRatio(f32 ratio) {
        mComplementer.mRatio = ratio;
    }
    f32 GetBlendRatio() const {
        return mComplementer.mRatio;
    }

private:
    void CalcLean(const nw4r::math::VEC3* pLean);
    void CalcStep(const nw4r::math::VEC3* pMove);
    void UpdateMtx(); // Not defined

    bool IsHitEnd(int hit) const {
        return mHitFrames[hit] < 0.0f;
    }
};

//! @}

#endif
