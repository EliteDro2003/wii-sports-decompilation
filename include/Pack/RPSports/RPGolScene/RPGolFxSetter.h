#ifndef RP_SPORTS_GOL_FX_SETTER_H
#define RP_SPORTS_GOL_FX_SETTER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsFxSetter.h>

//! @addtogroup rp_gol
//! @{

// NOTE: No official symbols exist for this class. All names are guesses.

/**
 * @brief 3D sound range and audio effects of the golf course
 */
class RPGolFxSetter : public RPSportsFxSetter {
public:
    virtual ~RPGolFxSetter() {}   // at 0x8
    virtual void Apply(int type); // at 0xC
};

//! @}

#endif
