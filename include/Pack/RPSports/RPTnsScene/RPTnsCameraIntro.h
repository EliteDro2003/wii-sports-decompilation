#ifndef RP_SPORTS_TNS_CAMERA_INTRO_H
#define RP_SPORTS_TNS_CAMERA_INTRO_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsPlayer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera that shows a player before the match
 */
class RPTnsCameraIntro : public RPTnsCameraBase {
public:
    RPTnsCameraIntro();

    virtual void OnReset();    // at 0xC
    virtual void OnEnter();    // at 0x14
    virtual void OnCalcView(); // at 0x1C

public:
    const RPTnsPlayer* mpPlayer; // at 0x60
    f32 mDistance;               // at 0x64
    f32 mPitch;                  // at 0x68, in degrees
    f32 mYaw;                    // at 0x6C, in degrees
};

//! @}

#endif
