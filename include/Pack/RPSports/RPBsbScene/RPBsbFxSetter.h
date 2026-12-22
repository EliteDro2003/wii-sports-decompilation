#ifndef RP_SPORTS_BSB_FX_SETTER_H
#define RP_SPORTS_BSB_FX_SETTER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon/RPSportsFxSetter.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Name is a guess.

/**
 * @brief 3D sound range and audio effects
 * @details The functions are in RPBsbScene.cpp.
 */
class RPBsbFxSetter : public RPSportsFxSetter {
public:
    virtual ~RPBsbFxSetter() {}   // at 0x8
    virtual void Apply(int type); // at 0xC
};

//! @}

#endif
