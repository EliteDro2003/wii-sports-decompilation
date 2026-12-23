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

    void SetPlacement(Placement* pPlacement);
    void Calc();

    // NOTE: Names are guesses (RPGolFieldManager)
    int GetLevel() const {
        return mLevel;
    }
    void SetLevel(int level) {
        mLevel = level;
    }

private:
    int mLevel; // at 0x50, difficulty in the training modes
};

//! @}

#endif
