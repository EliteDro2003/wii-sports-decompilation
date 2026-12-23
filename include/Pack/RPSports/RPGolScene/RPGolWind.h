#ifndef RP_SPORTS_GOL_WIND_H
#define RP_SPORTS_GOL_WIND_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolModel.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolSystemSound;
class RPSysEffect;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Wind of the hole, with its arrow in the small view
 */
class RPGolWind : public RPGolDebugObject {
public:
    RPGolWind();
    virtual ~RPGolWind(); // at 0x8

    void LoadResource();
    /**
     * @brief Draws the models
     */
    void CalcModel();
    void Calc();

    /**
     * @brief Sets the wind of a hole
     *
     * @param dir Direction (0-7)
     * @param speed Speed (0-15)
     */
    void Set(int dir, int speed);
    /**
     * @brief Gets the velocity of the wind at a height
     */
    void GetVelocity(RPGolVec3* pOut, f32 height);
    /**
     * @brief Plays the sound of the wind for one frame
     */
    void PlaySound();

    /**
     * @name Random wind speeds
     */
    /**@{*/
    static int GetRandomLow();  //!< 1-5
    static int GetRandomMid();  //!< 6-10
    static int GetRandomHigh(); //!< 11-15
    /**@}*/

    int GetSpeed() const {
        return mSpeed;
    }

private:
    f32 mBaseAngle;     // at 0x4, in radians
    f32 mAngle;         // at 0x8, in radians
    f32 mSpeedF;        // at 0xC
    int mSpeed;         // at 0x10
    RPGolModel mGround; // at 0x14
    RPGolModel mArrow;  // at 0x64
    RPSysEffect* mpEffect;     // at 0xB4
    RPGolSystemSound* mpSound; // at 0xB8
};

//! @}

#endif
