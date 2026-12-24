#ifndef RP_SPORTS_GOL_RUMBLE_H
#define RP_SPORTS_GOL_RUMBLE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

#include <egg/core.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Rumble pattern of 32 frames
 *
 * RPGolBall owns the one for the ball in the cup, and RPGolClubManager those of
 * the clubs.
 */
class RPGolRumble : public RPGolDebugObject {
public:
    RPGolRumble() {}
    virtual ~RPGolRumble() {} // at 0x8

    void Start(EGG::CoreController* pController);
    void Setup(const char* pPattern, int frame, RP_DEBUG_STUB_1* pParent,
               const char* pName, int unused);

private:
    //! Characters of a pattern
    static const int PATTERN_LEN = 32;

    u16 mBits[2]; // at 0x4, pattern, first character in the lowest bit
    //! Pattern from mBits. The first byte of mFrameNum, a zero, ends the string
    char mPattern[PATTERN_LEN]; // at 0x8
    int mFrameNum;              // at 0x28
};

//! @}

#endif
