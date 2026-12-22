#ifndef RP_SPORTS_GOL_LAYOUT_ARG_H
#define RP_SPORTS_GOL_LAYOUT_ARG_H
#include <Pack/types_pack.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Values that the golf layouts show
 */
class RPGolLayoutArg {
public:
    /**
     * @brief Gets the wind speed, in the unit of the region
     */
    f32 GetWindSpeed() const;
    /**
     * @brief Gets the distance to the pin, in the unit of the region
     */
    f32 GetPinDistance() const;
    /**
     * @brief Gets the length of the shot, in the unit of the region
     */
    f32 GetShotDistance() const;
    /**
     * @brief Sets the length of the shot
     *
     * @return Ten times the length in feet, rounded, or -9999 if the region
     * does not use feet
     */
    int SetShotDistance(f32 dist);

private:
    // TODO: not mapped yet. The meaning of the four values is a guess.
    char unk0[0x4C];         // at 0x0
    f32 mWindSpeed;          // at 0x4C
    f32 mPinDistance;        // at 0x50
    f32 mShotDistance;       // at 0x54
    char unk58[0x68 - 0x58]; // at 0x58
    bool mIsFeet;            // at 0x68
    char unk69[0xD0 - 0x69]; // at 0x69
};

//! @}

#endif
