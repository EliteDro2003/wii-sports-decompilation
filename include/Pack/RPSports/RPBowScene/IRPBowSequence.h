#ifndef RP_SPORTS_BOW_I_SEQUENCE_H
#define RP_SPORTS_BOW_I_SEQUENCE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief Interface of the Bowling game modes
 * @details RPBowScene creates one sequence for each mode and runs one of them
 * at a time. The names of the class and its functions are guesses. The class
 * has no virtual destructor.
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
     * @brief Does the work of one drawing pass: sets how the scene is drawn,
     * updates its objects and draws the debug text
     * @details RPBowScene calls it for every view and pass, not only for
     * debugging.
     *
     * @param state View that is drawn
     * @param action Drawing pass
     */
    virtual void DebugAction(u32 state, int action) = 0; // at 0x10

    /**
     * @brief Runs before RPBowScene replaces a running sequence
     * @details It is empty in every sequence, and never called: RPBowScene only
     * starts a sequence while none is running.
     */
    virtual void EndGame() = 0; // at 0x14
};

//! @}

#endif
