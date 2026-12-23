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
 * @brief Moves the boxers around the ring
 * @details In a match, both boxers turn around a common center, which follows
 * the one who pushes forwards. In the training modes and after the match,
 * every boxer has a fixed place.
 */
class RPBoxPosition {
public:
    //! Boxers in the ring
    static const int BOXER_MAX = 2;

    /**
     * @brief Things that happened in a frame
     */
    enum {
        EFlag_IntroEnd = 1 << 0,   //!< The boxers have reached the center
        EFlag_IntroLate = 1 << 1,  //!< The boxers are near the center
        EFlag_IntroStart = 1 << 2, //!< The boxers start to walk
        EFlag_Set = 1 << 3,        //!< The boxers were placed somewhere else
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
        Place place;           // at 0x34, for the training modes
        bool isWin;            // at 0x44
    };

private:
    Boxer mBoxers[BOXER_MAX]; // at 0x0

    f32 mAngleSpeed; // at 0x90
    f32 mAngleRate;  // at 0x94
    f32 mMoveSpeed;  // at 0x98
    f32 mMoveRate;   // at 0x9C
    f32 mRadius;     // at 0xA0, farthest place of the center

    f32 mAngleRatioStep; // at 0xA4
    f32 mMoveRatioStep;  // at 0xA8
    f32 mDistRatioStep;  // at 0xAC

    State mFightState; // at 0xB0
    State mIntroState; // at 0xCC, before the boxers walk to the center
    State mEndState;   // at 0xE8

    Place mWinPlace;               // at 0x104
    Place mLosePlace;              // at 0x114
    Place mTrainingPlaces[2][3];   // at 0x124, by boxer and training mode

    u16 mIntroWait; // at 0x184, frames before the boxers walk
    u16 mIntroWalk; // at 0x186, frames of the walk

    State mState;          // at 0x188
    nw4r::math::VEC3 mDir; // at 0x1A4, direction from the center
    f32 mSpeed;            // at 0x1B0
    f32 mAngleRatio;       // at 0x1B4
    f32 mMoveRatio;        // at 0x1B8
    f32 mDistRatio;        // at 0x1BC
    f32 mCondition;        // at 0x1C0, of both boxers
    u32 mFlags;            // at 0x1C4
    u32 mLastFlags;        // at 0x1C8

public:
    RPBoxPosition();
    virtual ~RPBoxPosition(); // at 0x8

    // The main class calls these in the training modes. They do nothing
    void Stub_802E7B88();
    void Stub_802E7B8C();
    void Stub_802E7B90();

    /**
     * @brief Places the boxers at the start of a training
     */
    void SetTraining();

private:
    /**
     * @brief Moves the center
     */
    void CalcMove();

public:
    /**
     * @brief Places the boxers for the result of the match
     *
     * @param winner Boxer who won, -1 for a draw
     */
    void SetResult(s8 winner);
    /**
     * @brief Places the boxers after a round
     */
    void SetRoundEnd();
    /**
     * @brief Places the boxers before a round
     */
    void SetRoundStart();
    void Stub_802E8098();
    /**
     * @brief Updates the place during a round
     */
    void CalcFight();
    /**
     * @brief Updates the place while the boxers walk to the center
     */
    void CalcIntro();
    /**
     * @brief Places the boxers before the first round
     */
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
     * @brief Moves the center without a blend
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
