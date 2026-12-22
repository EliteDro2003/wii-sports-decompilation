#ifndef RP_SPORTS_TNS_CAMERA_GAME_SET_H
#define RP_SPORTS_TNS_CAMERA_GAME_SET_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Fixed camera for the end of a game
 */
class RPTnsCameraGameSet : public RPTnsCameraBase {
public:
    enum { cPoseNum = 2 };

public:
    RPTnsCameraGameSet();

    virtual void OnReset();    // at 0xC
    virtual void OnEnter();    // at 0x14
    virtual void OnCalcView(); // at 0x1C

    /**
     * @brief Picks one of the fixed poses
     */
    void SetPose(int pose);

private:
    int mPose;        // at 0x60
    BOOL mIsMirrored; // at 0x64, shows the other end of the court
};

//! @}

#endif
