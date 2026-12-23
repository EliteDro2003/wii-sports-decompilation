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
 */
class RPBoxCameraNormal : public RPBoxCameraBase {
private:
    /**
     * @brief How the camera follows the weaving of the boxer
     */
    struct WeaveParam {
        nw4r::math::_VEC3 rate;      // at 0x0
        nw4r::math::_VEC3 threshold; // at 0xC
        nw4r::math::_VEC3 dead;      // at 0x18, weaving below this is ignored
    };

    /**
     * @brief Value that depends on how far the boxer leans
     */
    struct LeanParam {
        f32 base;  // at 0x0
        f32 front; // at 0x4
        f32 back;  // at 0x8
        f32 rate;  // at 0xC
    };

    /**
     * @brief How far the camera rolls with the weaving
     */
    struct RollParam {
        f32 rate; // at 0x0
    };

    /**
     * @brief Settings for one mode
     */
    struct ModeParam {
        RollParam roll;         // at 0x0
        nw4r::math::_VEC3 move; // at 0x4
        LeanParam height;       // at 0x10
        LeanParam pitch;        // at 0x20
        LeanParam distance;     // at 0x30
        LeanParam alpha;        // at 0x40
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

    /**
     * @brief Gets how opaque the boxer is in front of this camera
     */
    void GetBoxerAlpha(u8* pAlpha);

    /**
     * @brief Sets how much the camera follows the weaving
     */
    void SetFollow(f32 follow) {
        mFollowGoal = follow;
    }

private:
    RPGrpCamera* GetRenderCamera();

    /**
     * @brief Moves the camera for the events of the director
     */
    void CalcEvent();
    /**
     * @brief Moves the camera with the boxer
     */
    void CalcFollow();

    /**
     * @brief Makes the followed view the start of the next event
     */
    void SaveView() {
        mEventFrom.up = mView.up;
        mEventFrom.pos = mView.pos;
        mEventFrom.target = mView.target;
    }

private:
    RPBoxBoxer* mpBoxer;         // at 0x220
    int unk224;                  // at 0x224
    f32 unk228;                  // at 0x228
    f32 unk22C;                  // at 0x22C
    f32 unk230;                  // at 0x230
    nw4r::math::VEC3 mPitch;     // at 0x234, only X is used
    nw4r::math::MTX34 mHeadMtx;  // at 0x240
    nw4r::math::VEC3 mHeadMove;  // at 0x270
    f32 unk27C;                  // at 0x27C, always moves to zero
    f32 mBaseDistance;           // at 0x280
    f32 mHeight;                 // at 0x284
    f32 mFollowSpeed;            // at 0x288
    WeaveParam mWeaveParam;      // at 0x28C
    ModeParam mNormalParam;      // at 0x2B0
    ModeParam mMittParam;        // at 0x300
    ModeParam mBallParam;        // at 0x350
    ModeParam mSandbagParam;     // at 0x3A0
    f32 mFadeStart;              // at 0x3F0
    f32 mFadeEnd;                // at 0x3F4
    const ModeParam* mpParam;    // at 0x3F8
    f32 mFollow;                 // at 0x3FC
    f32 mFollowGoal;             // at 0x400
    f32 mAlpha;                  // at 0x404
    f32 unk408;                  // at 0x408, follows unk40C
    f32 unk40C;                  // at 0x40C
    f32 unk410;                  // at 0x410, follows unk414
    f32 unk414;                  // at 0x414
    f32 unk418;                  // at 0x418
    f32 unk41C;                  // at 0x41C
    f32 unk420;                  // at 0x420
    View mView;                  // at 0x424
    f32 unk448;                  // at 0x448
    f32 unk44C;                  // at 0x44C
    f32 mEventLength;            // at 0x450
    nw4r::math::VEC3 mEventAxis; // at 0x454
    View mEventTo;               // at 0x460
    View mEventFrom;             // at 0x484
    RPUtlStableValue mWeaveX;    // at 0x4A8
    RPUtlStableValue mWeaveY;    // at 0x4B4
    RPUtlStableValue mWeaveZ;    // at 0x4C0
};

//! @}

#endif
