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
 * @brief Posture of the whole body
 * @details The body stands on one rigid body, which hits push around.
 */
class RPBoxPosture {
public:
    class Sway;

    /**
     * @brief State of the balance
     */
    enum EState {
        EState_Stand,
        EState_Fall,
        EState_Down,
        EState_GetUp,
        EState_Up,
    };

    /**
     * @brief Parts of the body that no longer hold it up
     */
    enum {
        EFlag_0 = 1 << 0,
        EFlag_1 = 1 << 1,
        EFlag_2 = 1 << 2,
        EFlag_3 = 1 << 3,
    };

    /**
     * @brief Movements after a hit
     */
    enum EHit { EHit_Push, EHit_Stagger, EHit_Max };

public:
    RPBoxBoxer* mpBoxer;                // at 0x0
    nw4r::math::MTX34 unk4;             // at 0x4, from the boxer to the feet
    nw4r::math::MTX34 unk34;            // at 0x34, base of the upper body
    nw4r::math::MTX34 mMoveMtx;         // at 0x64
    nw4r::math::MTX34 unk94;            // at 0x94
    nw4r::math::VEC3 mLean;             // at 0xC4
    RPBoxMtxComplementer mComplementer; // at 0xD0
    Sway* mpSway;                       // at 0x16C
    RPBoxStateMgr<EState> mStateMgr;    // at 0x170
    nw4r::math::MTX34 mLeanMtx;         // at 0x190
    RPUtlRigid* mpRigid;                // at 0x1C0
    char unk1C4[0x1C8 - 0x1C4];
    f32 unk1C8;                         // at 0x1C8
    f32 mHeight;                        // at 0x1CC
    f32 mNextHeight;                    // at 0x1D0
    nw4r::math::VEC3 mSwayPos;          // at 0x1D4
    nw4r::math::VEC3 mStepPos;          // at 0x1E0
    f32 mStepFrame;                     // at 0x1EC, negative without a step
    f32 mStepLength;                    // at 0x1F0
    nw4r::math::VEC3 mStepStart;        // at 0x1F4
    nw4r::math::VEC3 mStepEnd;          // at 0x200
    nw4r::math::VEC3 unk20C;            // at 0x20C, offset of the shoulders
    nw4r::math::VEC3 mShoulderStart;    // at 0x218
    nw4r::math::VEC3 mShoulderEnd;      // at 0x224
    nw4r::math::VEC3 mPush;             // at 0x230
    f32 mHitFrames[EHit_Max];           // at 0x23C, negative at the end
    f32 mHitLengths[EHit_Max];          // at 0x244
    f32 mLegRatio;                      // at 0x24C
    nw4r::math::VEC3 unk250;            // at 0x250
    f32 mBalance;                       // at 0x25C
    f32 mStandRatio;                    // at 0x260
    f32 mFallSpeed;                     // at 0x264
    u32 mFlags;                         // at 0x268
    f32 mGetUpSpeed;                    // at 0x26C
    f32 mTurn;                          // at 0x270, in half turns

public:
    /**
     * @brief Movement up and down while the boxer stands
     * @details The order of the virtual tables needs this class inside RPBoxPosture,
     * after the state manager.
     */
    class Sway {
    public:
        nw4r::math::VEC3 mPos; // at 0x0
        f32 mPhase;            // at 0xC, in half turns
        f32 unk10;             // at 0x10
        f32 mSpeed;            // at 0x14
        f32 mSpeedTired;       // at 0x18
        f32 mSplit;            // at 0x1C, phase where the first half ends
        f32 mSplitTired;       // at 0x20
        f32 mUp;               // at 0x24
        f32 mDown;             // at 0x28
        f32 mUpTired;          // at 0x2C
        f32 mDownTired;        // at 0x30
        f32 mRandom;           // at 0x34
        f32 unk38;             // at 0x38
        f32 unk3C;             // at 0x3C
        f32 unk40;             // at 0x40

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
    /**
     * @brief Resets, and calculates the matrix
     */
    void Restart();
    void Calc();
    /**
     * @brief Calculates the matrix again, without a new frame
     */
    void CalcMtx();

    /**
     * @brief Falls down
     */
    void Fall(f32 speed) {
        mFallSpeed = speed;
        mStateMgr.ChangeState(EState_Fall);
    }
    /**
     * @brief Starts to get up
     */
    void GetUp(f32 speed) {
        mGetUpSpeed = speed;
        mStateMgr.ChangeState(EState_GetUp);
    }
    /**
     * @brief Stands again, with all of the balance
     */
    bool IsUp() const {
        return mStateMgr.GetState() == EState_Up;
    }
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
    /**
     * @brief Moves the boxer to where the rigid body is
     */
    void CalcFeet();
    /**
     * @brief Advances the rigid body
     */
    void CalcRigid();

    /**
     * @brief Takes a hit
     *
     * @param power Strength
     * @param linRate Scale of the push
     * @param angRate Scale of the turn
     * @param pPos Position
     * @param pForce Direction
     */
    void Hit(f32 power, f32 linRate, f32 angRate, const nw4r::math::VEC3* pPos,
             const nw4r::math::VEC3* pForce);
    /**
     * @brief Moves the body out of something else
     *
     * @param pBoxer Boxer
     * @param pPush Offset in world space
     */
    void Push(const RPBoxBoxer* pBoxer, const nw4r::math::VEC3* pPush);

    /**
     * @brief Gets the matrix of the rigid body
     */
    void GetRigidMtx(nw4r::math::MTX34* pMtx) const;
    /**
     * @brief Gets the height of the rigid body
     */
    f32 GetRigidHeight() const;

    void SetBlendRatio(f32 ratio) {
        mComplementer.mRatio = ratio;
    }
    f32 GetBlendRatio() const {
        return mComplementer.mRatio;
    }

private:
    /**
     * @brief Moves the body along with the lean of the upper body
     *
     * @param pLean Lean
     */
    void CalcLean(const nw4r::math::VEC3* pLean);
    /**
     * @brief Takes a small step when the lean changes fast (guess)
     *
     * @param pMove Movement of the lean
     */
    void CalcStep(const nw4r::math::VEC3* pMove);
    void UpdateMtx();

    bool IsHitEnd(int hit) const {
        return mHitFrames[hit] < 0.0f;
    }
};

//! @}

#endif
