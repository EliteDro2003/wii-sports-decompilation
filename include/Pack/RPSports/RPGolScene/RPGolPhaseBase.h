#ifndef RP_SPORTS_GOL_PHASE_BASE_H
#define RP_SPORTS_GOL_PHASE_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief One phase of a golf sequence
 */
class RPGolPhaseBase : public RPGolDebugObject {
public:
    RPGolPhaseBase() {
        // TODO: check against the sequences
    }
    virtual ~RPGolPhaseBase(); // at 0x8

    virtual void Calc() = 0; // at 0xC

    /**
     * @brief Goes back to the first step
     */
    void Reset();

protected:
    /**
     * @name Steps
     * @details Calc calls these once per step, in order. Each call compares
     * its place in the frame with the current step.
     */
    /**@{*/
    /**
     * @brief Starts the frame at the first step
     */
    void BeginStep();
    /**
     * @brief Tests whether the next step is active, without taking it
     */
    BOOL IsStep() const;
    /**
     * @brief Tests whether the next step is active
     */
    BOOL Step();
    /**
     * @brief Ends the active step
     */
    BOOL NextStep();
    /**
     * @brief Tests whether the next step is active, for a number of frames
     *
     * @param frame Length of the step
     * @param end Whether to end the step on the next frame
     */
    BOOL StepFrame(int frame, bool end);
    /**
     * @brief Tests whether the next step is active, while a condition holds
     *
     * @param active Whether the step goes on
     * @param end Whether to end the step on the next frame
     */
    BOOL StepWhile(bool active, bool end);
    /**@}*/

    /**
     * @name Shared scene layouts
     */
    /**@{*/
    static void StartWipe();
    static BOOL IsWipeEnd();
    static void OpenPlayerIntro();
    static bool IsPlayerIntroClosed();
    static void StartGameStart(u32 type);
    static bool IsGameStartEnd();
    static void EndGameStart();
    static bool IsGameStartEnd2();
    /**@}*/

    /**
     * @brief Tests whether the current player pressed the A Button
     */
    static bool IsPressA();

    /**
     * @brief Ends a training or fitness event
     *
     * @param physicalScore Score of the fitness test
     * @param score0 First training score
     * @param score1 Second training score
     */
    void EndTraining(int physicalScore, int score0, int score1);

    int mStepIndex; // at 0x4, place of the next step in this frame
    int mStep;      // at 0x8, active step
    bool mStepInit; // at 0xC, set on the first frame of a step
    int mStepTimer; // at 0x10
};

//! @}

#endif
