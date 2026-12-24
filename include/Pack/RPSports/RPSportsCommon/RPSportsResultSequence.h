#ifndef RP_SPORTS_COMMON_RESULT_SEQUENCE_H
#define RP_SPORTS_COMMON_RESULT_SEQUENCE_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The other names
// are guesses.

/**
 * @brief Runs the steps that follow the end of a game
 * @details RPSportsBaseScene owns it. The scene of the sport starts the result
 * with StartNormal or StartTraining. The fitness test has no sequence here for
 * its result.
 *
 * The current sequence is a member function that runs every frame. Each step in
 * it has an ID (the original IDs look like source line numbers). A step is
 * entered in the step list when it is first reached. So the function passes
 * over the finished steps and stops at a waiting one. Only the step that waits
 * for a long stream lets the function go on.
 */
class RPSportsResultSequence {
public:
    RPSportsResultSequence();

    void Reset();
    void Calc();
    void Draw();

    void StartNormal();
    void StartTraining();

private:
    //! Sequence function
    typedef void (RPSportsResultSequence::*SequenceFunc)();

    //! Maximum number of steps in a sequence
    static const int STEP_MAX = 30;

    /**
     * @brief Sequence type
     */
    enum EType {
        EType_Play,     //!< Game in progress
        EType_Normal,   //!< Result of a normal game
        EType_Training, //!< Result of a training game
        EType_Ranking,  //!< Ranking after the last player's training game
    };

    /**
     * @brief Sequence step
     */
    struct Step {
        s32 id;        // at 0x0
        s32 isWaiting; // at 0x4, not set for a one-time step
    };

private:
    void SequencePlay();
    void SequenceNormal();
    void SequenceTraining();
    void SequenceRanking();

    /**
     * @brief Changes the sequence. The new one starts in the next Calc
     */
    void SetSequence(SequenceFunc pFunc, EType type) {
        mType = type;
        mpFunc = pFunc;
        mIsStart = TRUE;
    }

    /**
     * @brief Tests whether a one-time step has to run now
     * @details This is true only once for each ID in a sequence.
     */
    bool IsFirst(s32 id) {
        for (Step* it = mpStepTop; --it >= mSteps;) {
            if (it->id == id) {
                return false;
            }
        }

        Step& rStep = *mpStepTop;
        mpStepTop++;
        rStep.id = id;
        return true;
    }

    /**
     * @brief Tests whether a waiting step has not ended yet
     * @details The first call for an ID starts the step. SetWait ends it.
     */
    bool IsWait(s32 id) {
        for (Step* it = mpStepTop; --it >= mSteps;) {
            if (it->id == id) {
                return it->isWaiting > 0;
            }
        }

        Step& rStep = *mpStepTop;
        mpStepTop++;
        rStep.id = id;
        rStep.isWaiting = TRUE;
        return true;
    }

    /**
     * @brief Sets whether a step is still waiting
     */
    void SetWait(s32 id, s32 isWaiting) {
        for (Step* it = mpStepTop; --it >= mSteps;) {
            if (it->id == id) {
                it->isWaiting = isWaiting;
                break;
            }
        }
    }

private:
    //! Current sequence function
    SequenceFunc mpFunc; // at 0x0
    //! Current sequence type
    s32 mType; // at 0xC
    //! Steps reached so far
    Step mSteps[STEP_MAX]; // at 0x10
    //! End of the reached steps
    Step* mpStepTop; // at 0x100
    //! Whether the sequence has just changed
    BOOL mIsStart; // at 0x104
    //! Number of players in a training game
    s32 mPlayerNum; // at 0x108
    //! Current player in a training game
    s32 mPlayer; // at 0x10C
    //! Player of the next training game
    s32 mNextPlayer; // at 0x110
};

//! @}

#endif
