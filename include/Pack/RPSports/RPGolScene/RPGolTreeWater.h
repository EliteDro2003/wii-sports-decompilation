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
 * @details RPGolFieldManager owns them. They are only for looks: there is no
 * hit test, and they do not change with the camera like RPGolTree.
 */
class RPGolTreeWater : public RPGolModel {
public:
    // MATCH: An implicit destructor changes the order in RPGolFieldManager
    virtual ~RPGolTreeWater() {} // at 0x8

    void Create(Placement* pPlacement, int unused, int no);
    void Calc();
};

//! @}

#endif
