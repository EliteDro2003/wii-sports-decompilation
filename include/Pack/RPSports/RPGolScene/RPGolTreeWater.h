#ifndef RP_SPORTS_GOL_TREE_WATER_H
#define RP_SPORTS_GOL_TREE_WATER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolModel.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Group of trees next to the water
 */
class RPGolTreeWater : public RPGolModel {
public:
    // NOTE: An implicit destructor changes the order in RPGolFieldManager
    virtual ~RPGolTreeWater() {} // at 0x8

    /**
     * @brief Creates the model
     *
     * @param no Tree model number
     */
    void Create(Placement* pPlacement, int unused, int no);
    void Calc();
};

//! @}

#endif
