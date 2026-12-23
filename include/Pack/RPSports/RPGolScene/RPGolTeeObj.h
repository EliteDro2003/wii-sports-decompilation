#ifndef RP_SPORTS_GOL_TEE_OBJ_H
#define RP_SPORTS_GOL_TEE_OBJ_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolModel.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tee marker model
 */
class RPGolTeeObj : public RPGolModel {
public:
    // NOTE: An implicit destructor changes the order in RPGolFieldManager
    virtual ~RPGolTeeObj() {} // at 0x8

    void Create(Placement* pPlacement, int unused);
};

//! @}

#endif
