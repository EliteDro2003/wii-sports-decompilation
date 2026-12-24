#ifndef RP_SPORTS_GOL_PHASE_BASE_H
#define RP_SPORTS_GOL_PHASE_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief One phase of a golf sequence, such as a shot or its result
 * @details The sequence classes own their phases. RPGolSequenceManager resets a
 * phase when it becomes the active one, and then calls Calc in every frame.
 *
 * Calc runs through a list of steps, and only one of them is active. A step can
 * be done at once:
 * @code
 * if (Step() && NextStep()) {
 *     // Runs one time
 * }
 * @endcode
 * or it can hold up the steps after it:
 * @code
 * if (StepFrame(30, false)) {
 *     return;
 * }
 * @endcode
 */
class RPGolPhaseBase : public RPGolDebugObject {
public:
    RPGolPhaseBase() {}
    virtual ~RPGolPhaseBase(); // at 0x8

    /**
     * @brief Updates the phase by one frame
     */
    virtual void Calc() = 0; // at 0xC

    void Reset();

protected:
    /**
     * @name Steps
     * @details Calc starts with BeginStep, and then calls the others in the
     * order of the steps. Each call except IsStep and NextStep stands for one
     * step: it compares its place in the list with the active step.
     */
    /**@{*/
    void BeginStep();
    BOOL IsStep() const;
    BOOL Step();
    BOOL NextStep();
    BOOL StepFrame(int frame, bool end);
    BOOL StepWhile(bool condition, bool end);
    /**@}*/

    /**
     * @name Fade, captions and layouts of the scene
     */
    /**@{*/
    void StartWipe();
    BOOL IsWipeEnd();
    void OpenPlayerIntro();
    bool IsPlayerIntroClosed();
    void StartGameStart(u32 bgmID);
    bool IsGameStartEnd();
    void StartFinish();
    bool IsFinishEnd();
    /**@}*/

    bool IsPressA();
    void EndTraining(int physicalScore, int score0, int score1);

    int mStepIndex; // at 0x4, place of the next step in the list
    int mStep;      // at 0x8, active step
    bool mStepInit; // at 0xC, set until StepFrame or StepWhile starts the step
    int mStepTimer; // at 0x10, for StepFrame and StepWhile
};

//! @}

#endif
