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
 * @brief Rumble pattern
 */
class RPGolRumble : public RPGolDebugObject {
public:
    RPGolRumble() {}
    virtual ~RPGolRumble() {} // at 0x8

    /**
     * @brief Starts the pattern on a controller
     */
    void Start(EGG::CoreController* pController);
    /**
     * @brief Sets the pattern
     *
     * @param pPattern 32 characters, '*' for on and '-' for off
     * @param num Number of characters
     * @param pParent Parent in the debug menu
     * @param pName Name in the debug menu
     */
    void Setup(const char* pPattern, int num, RP_DEBUG_STUB_1* pParent,
               const char* pName, int unused);

private:
    u16 mBits[2];             // at 0x4
    char mPattern[0x28 - 8];  // at 0x8
    int mPatternLen;          // at 0x28
};

//! @}

#endif
