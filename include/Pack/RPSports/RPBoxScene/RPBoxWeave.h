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
 * @brief Lean and turn of the upper body, from the tilt of both hands
 * @details Owned by RPBoxBoxer. The boxer leans when both hands tilt the same
 * way and turns when they tilt differently. The strengths depend on the mode
 * and change slowly. In X, + is the left side of the boxer. In Z, + is towards
 * the other boxer.
 */
class RPBoxWeave {
public:
    /**
     * @brief Which strengths to use, picked from what the boxer is doing
     */
    enum EMode {
        EMode_Normal,
        EMode_NoLean, //!< Only tilts and turns, never used
        EMode_Still,  //!< No movement
        EMode_Mitt,   //!< Trainer with the mitts, mostly turns
        EMode_Half,   //!< Half of the lean and of the tilts

        EMode_Max
    };

    /**
     * @brief Strengths of the movement in one mode
     */
    struct Param {
        nw4r::math::_VEC3 lean;  // at 0x0, for mLean
        nw4r::math::_VEC3 angle; // at 0xC, for mAngle
    };

private:
    static const int SIDE_MAX = 2;

public:
    nw4r::math::VEC3 mTilts[SIDE_MAX];    // at 0x0, tilt of each hand
    nw4r::math::VEC3 mRawTilts[SIDE_MAX]; // at 0x18, never read
    //! 1 for a hand whose tilt is old, 0 for a current one
    f32 mOldTiltRates[SIDE_MAX];  // at 0x30
    //! How far the boxer leans in X and Z, and how far that moves it down in Y.
    //! Y can be negative when it leans back, which also moves it down (see
    //! RPBoxPosture::CalcLean)
    nw4r::math::VEC3 mLean;       // at 0x38
    //! Tilt backwards (X), turn (Y) and tilt to the side (Z)
    nw4r::math::VEC3 mAngle;      // at 0x44
    nw4r::math::VEC3 mLeanBase;   // at 0x50, before mLeanRate
    nw4r::math::VEC3 mAngleBase;  // at 0x5C, before mAngleRate
    nw4r::math::VEC3 mLeanRate;   // at 0x68, moves to Param::lean
    nw4r::math::VEC3 mAngleRate;  // at 0x74, moves to Param::angle
    nw4r::math::VEC3 mMove;       // at 0x80, recent change of mLean, -1 to 1
    //! Hand whose tilt is old: 1 left, -1 right or both, 0 none
    f32 mOldTiltSide;             // at 0x8C
    f32 unk90;                    // at 0x90, always 0
    f32 mMoveLength;              // at 0x94, from 0, stays below 1
    RPUtlRingBuffer<nw4r::math::VEC3>* mpHistory; // at 0x98, of mLean
    f32 mDownX;                 // at 0x9C, moves down when it leans in X
    f32 mDownFront;             // at 0xA0, moves down when it leans in +Z
    f32 mDownBack;              // at 0xA4, moves down when it leans in -Z
    nw4r::math::VEC3 mAngleMax; // at 0xA8, difference of the hands for no tilt
    nw4r::math::VEC3 mLeanMax;  // at 0xB4, difference of the hands for no lean
    f32 mParamRate;             // at 0xC0, speed of a change of mode
    Param mParams[EMode_Max];   // at 0xC4
    u16 mMoveFrame;             // at 0x13C, how old the lean in mMove is
    nw4r::math::VEC3 mMoveMin;  // at 0x140, change of mLean for mMove = 0
    nw4r::math::VEC3 mMoveMax;  // at 0x14C, change of mLean for mMove = 1
    char unk158[0x15C - 0x158]; // at 0x158, unused

    // The vtable pointer follows the data members, at 0x15C

public:
    RPBoxWeave();
    virtual ~RPBoxWeave() {} // at 0x8

    void Reset();
    void SetTilt(u8 side, const nw4r::math::VEC3* pTilt,
                 const nw4r::math::VEC3* pRawTilt, f32 rate);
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
