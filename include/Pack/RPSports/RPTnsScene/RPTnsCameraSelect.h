#ifndef RP_SPORTS_TNS_CAMERA_SELECT_H
#define RP_SPORTS_TNS_CAMERA_SELECT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsCameraBase.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Fixed camera that looks straight down on the court, for the position
 * select before a match
 */
class RPTnsCameraSelect : public RPTnsCameraBase {
public:
    RPTnsCameraSelect();

    virtual void OnReset();    // at 0xC
    virtual void Calc();       // at 0x10
    virtual void OnEnter();    // at 0x14
    virtual void OnCalcView(); // at 0x1C
};

//! @}

#endif
