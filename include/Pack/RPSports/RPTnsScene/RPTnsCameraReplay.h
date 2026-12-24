#ifndef RP_SPORTS_TNS_CAMERA_REPLAY_H
#define RP_SPORTS_TNS_CAMERA_REPLAY_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBall;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera around the court that follows the ball in a replay
 *
 * @details It stands in one of cPlaceNum places, picked at random for each
 * replay. It turns, zooms and shakes like a camera that a person holds.
 */
class RPTnsCameraReplay : public RPTnsCameraBase {
public:
    enum { cPlaceNum = 5 };

public:
    RPTnsCameraReplay();

    virtual void OnReset();    // at 0xC
    virtual void OnEnter();    // at 0x14
    virtual void OnLeave();    // at 0x18
    virtual void OnCalcView(); // at 0x1C

private:
    void SetPlace();

public:
    //! Ball to follow. RPTnsSequenceVs sets it when it changes to this camera
    const RPTnsBall* mpBall; // at 0x60

private:
    RPUtlDir mBaseDir; // at 0x64, level orientation the angles are based on
    f32 mPitch;        // at 0x88, angles now, in degrees
    f32 mYaw;          // at 0x8C
    nw4r::math::VEC2 mAngleSpeed;    // at 0x90, pitch and yaw, per frame
    nw4r::math::VEC3 mShake;         // at 0x98, offset of the direction
    nw4r::math::VEC3 mShakeVelocity; // at 0xA4
    f32 mShakeTimer;                 // at 0xB0, frames until the next push
    BOOL mIsPlaceChange;             // at 0xB4, OnCalcView has to call SetPlace
};

//! @}

#endif
