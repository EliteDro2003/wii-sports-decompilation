#ifndef RP_SPORTS_GOL_TEE_H
#define RP_SPORTS_GOL_TEE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolModel.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tee under the ball
 */
class RPGolTee : public RPGolModel {
public:
    RPGolTee();
    virtual ~RPGolTee() {} // at 0x8

    void SetPlacement(const Placement* pPlacement);
    void Calc();

private:
    int unk50; // at 0x50
};

//! @}

#endif
