#ifndef RP_SPORTS_BOX_POSITION_H
#define RP_SPORTS_BOX_POSITION_H
#include <Pack/types_pack.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Decides where the boxers stand in the ring
 * @details RPBoxObjManager owns it. RPBoxMain calls the function for its
 * current state, then Calc makes the matrix of each boxer. RPBoxBoxer follows
 * that matrix, or jumps to it after EFlag_Set.
 *
 * In a match the boxers are a pair that faces each other. The pair turns when
 * they lean to the side, and its center moves when one pushes the other back.
 * In a training and for the winner and the loser, each boxer has a fixed place.
 */
class RPBoxPosition {
public:
    //! Boxers in the ring
    static const int BOXER_MAX = 2;

    /**
     * @brief Things that happened in a frame
     */
    enum {
        EFlag_IntroEnd = 1 << 0,   //!< The walk to the center is over
        EFlag_IntroLate = 1 << 1,  //!< Last tenth of the walk
        EFlag_IntroStart = 1 << 2, //!< The boxers start to walk
        EFlag_Set = 1 << 3,        //!< The boxers jump to a new place
    };

    /**
     * @brief Fixed place of a boxer
     */
    struct Place {
        nw4r::math::_VEC3 pos; // at 0x0
        f32 angle;             // at 0xC, in half turns
    };

    /**
     * @brief Place of the pair of boxers
     */
    struct State {
        nw4r::math::VEC3 pos;  // at 0x0, center
        f32 dist;              // at 0xC, from the center to a boxer
        f32 angle;             // at 0x10, in half turns
        f32 angles[BOXER_MAX]; // at 0x14, of each boxer, in half turns
    };

    /**
     * @brief One boxer
     */
    struct Boxer {
        nw4r::math::MTX34 mtx; // at 0x0
        RPBoxBoxer* pBoxer;    // at 0x30
        Place place;           // at 0x34, for the trainings
        bool isWin;            // at 0x44, won the match
    };

private:
    Boxer mBoxers[BOXER_MAX]; // at 0x0

    f32 mLeanAngle; // at 0x90, angle of the pair for a lean of 1
    f32 mAngleRate; // at 0x94, blend to that angle in each frame
    f32 mMoveSpeed; // at 0x98, speed of the center for a push of 1
    f32 mMoveRate;  // at 0x9C, blend to that speed in each frame
    f32 mRadius;    // at 0xA0, farthest place of the center

    f32 mAngleRatioStep; // at 0xA4, change of mAngleRatio in each frame
    f32 mMoveRatioStep;  // at 0xA8, the same for mMoveRatio
    f32 mDistRatioStep;  // at 0xAC, the same for mDistRatio

    State mFightState; // at 0xB0
    State mIntroState; // at 0xCC, before the boxers walk to the center
    State mEndState;   // at 0xE8, for the judges and after a draw

    Place mWinPlace;  // at 0x104, for boxer 1, mirrored for boxer 0
    Place mLosePlace; // at 0x114, for boxer 1, mirrored for boxer 0
    //! For each boxer: mitts, balls, sandbags
    Place mTrainingPlaces[2][3]; // at 0x124

    u16 mIntroWait; // at 0x184, frames before the boxers walk
    u16 mIntroWalk; // at 0x186, frames of the walk

    State mState;          // at 0x188
    nw4r::math::VEC3 mDir; // at 0x1A4, from the center to boxer 0
    f32 mSpeed;            // at 0x1B0, of the center, along mDir
    // Each one goes from 0 to 1 and fades a part of the motion in
    f32 mAngleRatio; // at 0x1B4
    f32 mMoveRatio;  // at 0x1B8
    f32 mDistRatio;  // at 0x1BC
    f32 mCondition;  // at 0x1C0, how well both boxers can move, 0 to 1
    u32 mFlags;      // at 0x1C4, of this frame
    u32 mLastFlags;  // at 0x1C8

public:
    RPBoxPosition();
    virtual ~RPBoxPosition(); // at 0x8

    // RPBoxMain calls these in the trainings. They do nothing
    void Stub_802E7B88();
    void Stub_802E7B8C();
    void Stub_802E7B90();

    void SetTraining();

private:
    void CalcMove();

public:
    void SetResult(s8 winner);
    void SetJudge();
    void SetRoundStart();
    void Stub_802E8098(); // Called after the time of a round is over
    void CalcFight();
    void CalcIntro();
    void SetIntro();

    void Reset();
    void Calc();

    /**
     * @brief Gets the matrix of the place of a boxer
     */
    const nw4r::math::MTX34* GetMtx(int i) const {
        return &mBoxers[i].mtx;
    }
    /**
     * @brief Gets what happened in the last frame
     */
    u32 GetLastFlags() const {
        return mLastFlags;
    }
    /**
     * @brief Tests for something that happened in the last frame
     */
    bool IsLastFlag(u32 flag) const {
        return mLastFlags & flag;
    }

private:
    /**
     * @brief Moves the pair to a place at once
     */
    void SetState(const State& rState) {
        mState = rState;
        ClearRatio();
    }
    void ClearRatio() {
        mAngleRatio = 0.0f;
        mMoveRatio = 0.0f;
        mDistRatio = 0.0f;
    }
};

//! @}

#endif
