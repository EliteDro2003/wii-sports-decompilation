#ifndef RP_SPORTS_TNS_CAMERA_PLACE_H
#define RP_SPORTS_TNS_CAMERA_PLACE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBall;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera that stays in its place and turns and zooms to follow the ball
 *
 * @details It takes the place of the camera before it. Nothing in the game
 * changes to this camera.
 */
class RPTnsCameraPlace : public RPTnsCameraBase {
public:
    RPTnsCameraPlace();

    virtual void OnReset();    // at 0xC
    virtual void Calc();       // at 0x10
    virtual void OnEnter();    // at 0x14
    virtual void OnLeave();    // at 0x18
    virtual void OnCalcView(); // at 0x1C
    virtual void GetView(nw4r::math::VEC3* pPos, RPUtlDir* pDir,
                         f32* pFovy); // at 0x20

public:
    //! Ball to follow. OnEnter takes the first one when it is NULL
    const RPTnsBall* mpBall; // at 0x60

private:
    RPUtlDir mBaseDir;   // at 0x64, level orientation the angles are based on
    f32 mBasePitch;      // at 0x88, angles when the camera became current
    f32 mBaseYaw;        // at 0x8C
    f32 mPitch;          // at 0x90, angles now, in degrees
    f32 mYaw;            // at 0x94
    f32 mBlend;          // at 0x98, 0 for the previous camera, 1 for this one
    f32 mBlendSpeed;     // at 0x9C, set to 0 and never read
    f32 mBlendTarget;    // at 0xA0, mBlend follows it
};

//! @}

#endif
