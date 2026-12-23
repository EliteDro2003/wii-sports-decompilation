#ifndef RP_SPORTS_GOL_SKY_H
#define RP_SPORTS_GOL_SKY_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolModel.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Sky model
 */
class RPGolSky : public RPGolModel {
public:
    // NOTE: An implicit destructor changes the order in RPGolFieldManager
    virtual ~RPGolSky() {} // at 0x8

    void Create(Placement* pPlacement, int unused);
};

//! @}

#endif
