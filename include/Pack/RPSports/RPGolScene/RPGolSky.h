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
 * @details RPGolFieldManager creates it for a sky object in the map data. The
 * file has two skies, and a few holes use the second one
 * (RPGolConfig::IsSky2Field).
 */
class RPGolSky : public RPGolModel {
public:
    // MATCH: An implicit destructor changes the order in RPGolFieldManager
    virtual ~RPGolSky() {} // at 0x8

    void Create(Placement* pPlacement, int unused);
};

//! @}

#endif
