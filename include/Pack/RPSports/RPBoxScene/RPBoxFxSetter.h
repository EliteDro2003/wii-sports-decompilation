#ifndef RP_SPORTS_BOX_FX_SETTER_H
#define RP_SPORTS_BOX_FX_SETTER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsFxSetter.h>

//! @addtogroup rp_box
//! @{

// NOTE: No official symbols exist for this class. All names are guesses. Its
// functions are in the unit of RPBoxSound.

/**
 * @brief 3D sound range and audio effects of the ring
 */
class RPBoxFxSetter : public RPSportsFxSetter {
public:
    virtual ~RPBoxFxSetter() {}   // at 0x8
    virtual void Apply(int type); // at 0xC
};

//! @}

#endif
