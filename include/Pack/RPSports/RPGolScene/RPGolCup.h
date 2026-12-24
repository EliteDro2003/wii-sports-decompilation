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
 * @details RPGolFieldManager owns the only one, and moves it to the current
 * pin.
 * The collision (RPGolKColManager) makes the hole for the ball at its place.
 */
class RPGolCup : public RPGolModel {
public:
    // MATCH: An implicit destructor changes the order in RPGolFieldManager.
    virtual ~RPGolCup() {} // at 0x8

    void LoadResource();
    void CalcModel();

    void SetPos(const RPGolVec3& rPos);

    /**
     * @brief Gets the radius for the picture of the hole on the green
     */
    static f32 GetDrawRadius();
    /**
     * @brief Gets the radius for the tests whether the ball is at the cup
     */
    static f32 GetRadius();

private:
    void UpdateGround();

    RPGolModel mSide; // at 0x50, inside of the cup
    bool mIsOnGreen;  // at 0xA0, whether there is green below
};

//! @}

#endif
