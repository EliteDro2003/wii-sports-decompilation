#ifndef RP_SPORTS_TNS_CAMERA_GAME_SET_H
#define RP_SPORTS_TNS_CAMERA_GAME_SET_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Fixed camera that shows a team at the end of a match
 *
 * @details RPTnsSequenceVs::GameSet picks the pose for the winners or the
 * losers, and the end of the court. OnEnter applies both.
 */
class RPTnsCameraGameSet : public RPTnsCameraBase {
public:
    /**
     * @brief Fixed poses
     */
    enum EPose {
        EPose_Win,  //!< Looks up at the winners
        EPose_Lose, //!< Looks down at the losers

        cPoseNum
    };

public:
    RPTnsCameraGameSet();

    virtual void OnReset();    // at 0xC
    virtual void OnEnter();    // at 0x14
    virtual void OnCalcView(); // at 0x1C

    void SetPose(int pose);

public:
    int mPose;        // at 0x60, see EPose
    BOOL mIsMirrored; // at 0x64, shows the far end of the court
};

//! @}

#endif
