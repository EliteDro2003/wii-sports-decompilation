#ifndef RP_SPORTS_TNS_CAMERA_DEMO_H
#define RP_SPORTS_TNS_CAMERA_DEMO_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera on an arc around the court, moved by RPTnsDemoCameraCtrl
 *
 * @details RPTnsDemoCameraCtrl turns the D-pad into the two angles of the arc,
 * and CalcPos turns them into a position. OnCalcView then turns the camera to
 * the ball or to a player. It does so slowly, and only when the target is far
 * from the center of the picture. All the time, the camera also drifts back a
 * little to the center of the court.
 */
class RPTnsCameraDemo : public RPTnsCameraBase {
public:
    RPTnsCameraDemo();

    virtual void OnReset();    // at 0xC
    virtual void OnEnter();    // at 0x14
    virtual void OnCalcView(); // at 0x1C

private:
    void CalcPos();
    void LookAtBall();

public:
    f32 mArcYaw;   // at 0x60, in degrees, 0 is the near end of the court
    f32 mArcPitch; // at 0x64, in degrees, 0 is the lowest position

private:
    RPUtlDir mBaseDir;  // at 0x68, level, towards the center of the court
    f32 mPitch;         // at 0x8C, in degrees, from mBaseDir
    f32 mYaw;           // at 0x90, in degrees, from mBaseDir
    f32 mFollowRate;    // at 0x94, speed of the turn, grows while it turns
    f32 mBallVelocityZ; // at 0x98, in the last frame

    // OnReset sets these, and nothing reads them. The types and values are like
    // the ones for the shake in RPTnsCameraReplay (guess).
    BOOL unk9C;             // at 0x9C
    nw4r::math::VEC3 unkA0; // at 0xA0
    nw4r::math::VEC3 unkAC; // at 0xAC
    f32 unkB8;              // at 0xB8
};

//! @}

#endif
