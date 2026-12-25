#ifndef RP_SPORTS_GOL_TEE_H
#define RP_SPORTS_GOL_TEE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolModel.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Tee: a place on the course from which a shot starts
 * @details RPGolFieldManager has one for each tee in the map data, and selects
 * the current one (RPGolConfig). It only has a position and a direction, no
 * model. The position is raised by the radius of the ball.
 */
class RPGolTee : public RPGolModel {
public:
    RPGolTee();
    virtual ~RPGolTee() {} // at 0x8

    void SetPlacement(Placement* pPlacement);
    void Calc();

    int GetLevel() const {
        return mLevel;
    }
    void SetLevel(int level) {
        mLevel = level;
    }

private:
    int mLevel; // at 0x50, level in the training games, or 0
};

//! @}

#endif
