#ifndef RP_SPORTS_BOX_WEAVE_H
#define RP_SPORTS_BOX_WEAVE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlAccAnalyzer.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Moves of the upper body away from the punches
 */
class RPBoxWeave {
public:
    /**
     * @brief Which strengths to use, picked from what the boxer is doing
     */
    enum EMode {
        EMode_Normal,
        EMode_NoLean,
        EMode_Still, //!< No movement
        EMode_Mitt,
        EMode_Half,

        EMode_Max
    };

    /**
     * @brief Strengths of the movement in one mode
     */
    struct Param {
        nw4r::math::_VEC3 lean;  // at 0x0
        nw4r::math::_VEC3 angle; // at 0xC
    };

private:
    static const int SIDE_MAX = 2;

public:
    nw4r::math::VEC3 mTilts[SIDE_MAX];    // at 0x0, tilt of each hand
    nw4r::math::VEC3 mRawTilts[SIDE_MAX]; // at 0x18
    f32 mOldTiltRates[SIDE_MAX];                 // at 0x30
    nw4r::math::VEC3 mLean;       // at 0x38, how far the boxer leans
    nw4r::math::VEC3 mAngle;      // at 0x44, turn of the upper body (RPBoxBoxer)
    nw4r::math::VEC3 mLeanBase;   // at 0x50, before mLeanRate
    nw4r::math::VEC3 mAngleBase;  // at 0x5C, before mAngleRate
    nw4r::math::VEC3 mLeanRate;   // at 0x68, moves to Param::lean
    nw4r::math::VEC3 mAngleRate;  // at 0x74, moves to Param::angle
    nw4r::math::VEC3 mMove;       // at 0x80, recent change of mLean, -1 to 1
    f32 mOldTiltSide;                    // at 0x8C
    f32 unk90;                    // at 0x90
    f32 mMoveLength;              // at 0x94, from 0 to 1
    RPUtlRingBuffer<nw4r::math::VEC3>* mpHistory; // at 0x98, of mLean
    f32 mDownX;                 // at 0x9C, moves down when it leans in X
    f32 mDownFront;             // at 0xA0, moves down when it leans in +Z
    f32 mDownBack;              // at 0xA4, moves down when it leans in -Z
    nw4r::math::VEC3 mAngleMax; // at 0xA8, difference of the hands for no turn
    nw4r::math::VEC3 mLeanMax;  // at 0xB4, difference of the hands for no lean
    f32 mParamRate;             // at 0xC0, speed of a change of mode
    Param mParams[EMode_Max];   // at 0xC4
    u16 mMoveFrame;             // at 0x13C, how old the lean in mMove is
    nw4r::math::VEC3 mMoveMin;  // at 0x140
    nw4r::math::VEC3 mMoveMax;  // at 0x14C
    char unk158[0x15C - 0x158];

    // The vtable pointer follows the data members, at 0x15C

public:
    RPBoxWeave();
    virtual ~RPBoxWeave() {} // at 0x8

    void Reset();

    /**
     * @brief Sets how one hand is tilted
     *
     * @param side Hand
     * @param pTilt Tilt after the correction
     * @param pRawTilt Tilt from the controller
     * @param rate Strength (guess)
     */
    void SetTilt(u8 side, const nw4r::math::VEC3* pTilt,
                 const nw4r::math::VEC3* pRawTilt, f32 rate);

    /**
     * @brief Calculates the lean from the tilt of the hands
     *
     * @param mode Strengths to use
     * @param rate Speed of the lean, from 0 to 1
     */
    void Calc(EMode mode, f32 rate);

    /**
     * @brief Gets how far the boxer leans
     */
    const nw4r::math::VEC3& GetLean() const {
        return mLean;
    }
};

//! @}

#endif
