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
 * @details RPGolFieldManager owns it. The wind stays the same until the next
 * Set. It moves the ball (GetVelocity), the flags and an effect in front of the
 * camera, and it has a sound. On the green it does not move the ball, and the
 * arrow and the effect are off.
 *
 * Angles are the direction that the wind blows to, from +Z towards +X.
 */
class RPGolWind : public RPGolDebugObject {
public:
    RPGolWind();
    virtual ~RPGolWind(); // at 0x8

    void LoadResource();
    void CalcModel();
    void Calc();

    void Set(int dir, int speed);
    void GetVelocity(RPGolVec3* pOut, f32 height);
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
    f32 mBaseAngle;            // at 0x4, in radians, same as mAngle, not used
    f32 mAngle;                // at 0x8, in radians
    f32 mSpeedF;               // at 0xC, same as mSpeed
    int mSpeed;                // at 0x10, 0-15
    RPGolModel mGround;        // at 0x14, base of the arrow
    RPGolModel mArrow;         // at 0x64
    RPSysEffect* mpEffect;     // at 0xB4
    RPGolSystemSound* mpSound; // at 0xB8
};

//! @}

#endif
