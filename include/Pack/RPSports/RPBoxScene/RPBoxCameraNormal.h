#ifndef RP_SPORTS_BOX_CAMERA_NORMAL_H
#define RP_SPORTS_BOX_CAMERA_NORMAL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxCameraBase.h>
#include <Pack/RPUtility/RPUtlStableValue.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxBoxer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera behind a boxer
 * @details Each RPBoxBoxer owns one and calculates it in VF_0x20. The camera
 * follows the body and the lean of the boxer. It moves back when a boxer is
 * down and at the end of a round. It also decides how transparent the boxer is,
 * so that the player can see the opponent.
 */
class RPBoxCameraNormal : public RPBoxCameraBase {
private:
    /**
     * @brief How the camera follows the weaving of the boxer, for each axis
     */
    struct WeaveParam {
        nw4r::math::_VEC3 rate;      // at 0x0
        nw4r::math::_VEC3 threshold; // at 0xC, slower when closer than this
        nw4r::math::_VEC3 dead;      // at 0x18, weaving below this is ignored
    };

    /**
     * @brief Value that depends on how far the boxer leans
     */
    struct LeanParam {
        f32 base;  // at 0x0, without a lean
        f32 front; // at 0x4, added for a full lean to the front
        f32 back;  // at 0x8, added for a full lean to the back
        f32 rate;  // at 0xC, how fast the value follows
    };

    /**
     * @brief How far the camera turns with the weaving to the side
     */
    struct TurnParam {
        f32 rate; // at 0x0, half turns for a full lean
    };

    /**
     * @brief Settings for one mode
     */
    struct ModeParam {
        TurnParam turn;         // at 0x0
        nw4r::math::_VEC3 move; // at 0x4, for a full lean
        LeanParam height;       // at 0x10
        LeanParam pitch;        // at 0x20, in half turns
        LeanParam distance;     // at 0x30
        LeanParam alpha;        // at 0x40, how opaque the boxer is
    };

    /**
     * @brief Place of the camera
     */
    struct View {
        nw4r::math::VEC3 target; // at 0x0
        nw4r::math::VEC3 up;     // at 0xC
        nw4r::math::VEC3 pos;    // at 0x18
    };

public:
    RPBoxCameraNormal(RPBoxBoxer* pBoxer);
    virtual ~RPBoxCameraNormal() {} // at 0x8

    virtual void Reset(); // at 0x10
    virtual void Calc();  // at 0x14

    void GetBoxerAlpha(u8* pAlpha);

    /**
     * @brief Sets how fast the camera follows the weaving to the side
     */
    void SetFollow(f32 follow) {
        mFollowGoal = follow;
    }

private:
    RPGrpCamera* GetRenderCamera();

    void CalcEvent();
    void CalcFollow();

    /**
     * @brief Makes the view of CalcFollow the start of the next event
     */
    void SaveView() {
        mEventFrom.up = mView.up;
        mEventFrom.pos = mView.pos;
        mEventFrom.target = mView.target;
    }

private:
    RPBoxBoxer* mpBoxer;         // at 0x220
    int mMode;                   // at 0x224, always 0, 1 stops the camera
    f32 unk228;                  // at 0x228, never read
    f32 unk22C;                  // at 0x22C, never read
    f32 unk230;                  // at 0x230, never read
    nw4r::math::VEC3 mPitch;     // at 0x234, only X is used, in half turns
    nw4r::math::MTX34 mBodyMtx;  // at 0x240, follows the posture, with a roll
    nw4r::math::VEC3 mTiltMove;  // at 0x270, see TILT_MOVE
    f32 mPunchDistance;          // at 0x27C, stays 0, see CalcFollow
    f32 mBaseDistance;           // at 0x280
    f32 mHeight;                 // at 0x284
    f32 mFollowSpeed;            // at 0x288
    WeaveParam mWeaveParam;      // at 0x28C
    ModeParam mNormalParam;      // at 0x2B0
    ModeParam mMittParam;        // at 0x300
    ModeParam mBallParam;        // at 0x350
    ModeParam mSandbagParam;     // at 0x3A0
    f32 mFadeStart;              // at 0x3F0, distance from the camera
    f32 mFadeEnd;                // at 0x3F4, from here on the boxer is opaque
    const ModeParam* mpParam;    // at 0x3F8
    f32 mFollow;                 // at 0x3FC
    f32 mFollowGoal;             // at 0x400
    f32 mAlpha;                  // at 0x404, see LeanParam
    f32 mCloseRatio;             // at 0x408, hides the boxer and moves closer
    f32 mCloseGoal;              // at 0x40C, stays 0 in this game
    f32 mAwayRatio;              // at 0x410, moves away
    f32 mAwayGoal;               // at 0x414, stays 0 in this game
    f32 mOpaque;                 // at 0x418, 1 while the boxer is hit or down
    f32 mBackRatio;              // at 0x41C, from the usual distance to 50
    f32 mBackPitch;              // at 0x420, in half turns
    View mView;                  // at 0x424, from CalcFollow
    f32 mEventRatio;             // at 0x448, never read
    f32 mEventSide;              // at 0x44C, never read
    f32 mEventLength;            // at 0x450
    nw4r::math::VEC3 mEventAxis; // at 0x454
    View mEventTo;               // at 0x460
    View mEventFrom;             // at 0x484
    RPUtlStableValue mWeaveX;    // at 0x4A8
    RPUtlStableValue mWeaveY;    // at 0x4B4
    RPUtlStableValue mWeaveZ;    // at 0x4C0, result not used
};

//! @}

#endif
