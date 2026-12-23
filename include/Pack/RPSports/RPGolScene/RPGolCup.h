#ifndef RP_SPORTS_GOL_CUP_H
#define RP_SPORTS_GOL_CUP_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolModel.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Cup in the green
 */
class RPGolCup : public RPGolModel {
public:
    // NOTE: An implicit destructor changes the order in RPGolFieldManager
    virtual ~RPGolCup() {} // at 0x8

    void LoadResource();
    /**
     * @brief Draws the models
     */
    void CalcModel();

    /**
     * @brief Moves the cup, and makes its hole in the green
     */
    void SetPos(const RPGolVec3& rPos);

    // NOTE: These two only return the radius of the cup.
    static f32 fn_802B7450();
    static f32 fn_802B7448();

private:
    /**
     * @brief Puts the cup on the green
     */
    void UpdateGround();

    RPGolModel mSide; // at 0x50, inside of the cup
    bool mIsOnGreen;  // at 0xA0
};

//! @}

#endif
