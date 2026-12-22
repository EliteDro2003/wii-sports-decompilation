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
 */
class RPTnsCameraDemo : public RPTnsCameraBase {
public:
    RPTnsCameraDemo();

    virtual void OnReset();    // at 0xC
    virtual void OnEnter();    // at 0x14
    virtual void OnCalcView(); // at 0x1C

private:
    /**
     * @brief Updates the position from the angles of the arc
     */
    void CalcPos();
    /**
     * @brief Turns to the ball, or to the server if there is none
     */
    void LookAtBall();

public:
    f32 mArcYaw;   // at 0x60, position on the arc
    f32 mArcPitch; // at 0x64

private:
    RPUtlDir mBaseDir;  // at 0x68, towards the center of the court
    f32 mPitch;         // at 0x8C
    f32 mYaw;           // at 0x90
    f32 mFollowRate;    // at 0x94
    f32 mBallVelocityZ; // at 0x98, in the last frame
    BOOL unk9C;         // at 0x9C
    nw4r::math::VEC3 unkA0; // at 0xA0
    nw4r::math::VEC3 unkAC; // at 0xAC
    f32 unkB8;              // at 0xB8
};

//! @}

#endif
