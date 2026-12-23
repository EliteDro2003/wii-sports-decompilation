#ifndef RP_SPORTS_GOL_SWING_H
#define RP_SPORTS_GOL_SWING_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Swing of a player
 */
class RPGolSwing : public RPGolDebugObject {
public:
    /**
     * @brief Gets the power of the shot in the current phase
     *
     * @param assist Whether to always apply the assist of the club manager
     */
    f32 GetShotPower(BOOL assist) const;

public:
    // TODO: not mapped yet
    char unk4[0x1A4 - 0x4]; // at 0x4
    int mPhase;             // at 0x1A4, 3 at the end of the swing
    f32 unk1A8;             // at 0x1A8
    char unk1AC[0x1BC - 0x1AC];
    int unk1BC; // at 0x1BC
};

//! @}

#endif
