#ifndef RP_SPORTS_BOW_I_SEQUENCE_H
#define RP_SPORTS_BOW_I_SEQUENCE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief Interface of the Bowling sequences
 * @details The names are placeholders. Its vtable (__vt__14IRPBowSequence) has four pure
 * virtual slots and no destructor.
 */
class IRPBowSequence {
public:
    /**
     * @brief Starts a game
     *
     * @param playerNum Number of players
     * @param debugStop Keeps the throw results on screen
     * @param pPositions Throwing hand of each player
     * @param allStrike Counts every throw as a strike
     * @param stage Stage to play, or a negative number to play them in order
     * @param limit Last frame or stage, or a negative number for the default
     * @param training Whether the game is a training game
     */
    virtual void StartGame(int playerNum, u8 debugStop, u8* pPositions,
                           u8 allStrike, int stage, int limit,
                           bool training) = 0; // at 0x8

    /**
     * @brief Runs one frame
     *
     * @return Whether the game has ended
     */
    virtual BOOL Update() = 0; // at 0xC

    /**
     * @brief Runs debug actions for the scene
     */
    virtual void DebugAction(u32 state, int action) = 0; // at 0x10

    virtual void VF_0x14() = 0; // at 0x14
};

//! @}

#endif
