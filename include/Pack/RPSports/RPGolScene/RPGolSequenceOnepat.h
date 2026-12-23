#ifndef RP_SPORTS_GOL_SEQUENCE_ONEPAT_H
#define RP_SPORTS_GOL_SEQUENCE_ONEPAT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolPhaseBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Sequence of the putting training
 */
class RPGolSequenceOnepat : public RPGolDebugObject {
public:
    /**
     * @brief Sets up the event
     */
    class Start : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the player
     */
    class Intro : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Skips the player in the fitness test
     */
    class FitnessStart : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the title of the event
     */
    class GameStart : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Moves to the next hole
     */
    class NextHole : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Repeats the hole after a miss
     */
    class Retry : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Waits for the shot and its end
     */
    class Shot : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Gets the score of the training, up to 1000
     */
    int GetScore() const;
    /**
     * @brief Shows the result of the shot
     */
    class Result : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Ends the event after the last ball
     */
    class Failed : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Ends the event after the last hole
     */
    class Cleared : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the result of the event
     */
    class End : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC

    private:
        /**
         * @brief Saves the score of the training
         * @note The original shows this function only through its registers
         */
        void Finish(RPGolSequenceOnepat* pSequence);
    };

public:
    enum { HOLE_NUM = 10, BALL_NUM = 5 };

public:
    /**
     * @brief Shows the result of the shot
     */
    void ShowResult();
    /**
     * @brief Shows the shot layout with the balls that are left
     */
    void ShowShotInfo();

public:
    Start mStart;               // at 0x4
    Intro mIntro;               // at 0x18
    FitnessStart mFitnessStart; // at 0x2C
    GameStart mGameStart;       // at 0x40
    NextHole mNextHole;         // at 0x54
    Retry mRetry;               // at 0x68
    Shot mShot;                 // at 0x7C
    Result mResult;             // at 0x90
    Failed mFailed;             // at 0xA4
    Cleared mCleared;           // at 0xB8
    End mEnd;                   // at 0xCC
    f32 mDistance;        // at 0xE0
    int mClearNum;        // at 0xE4
    int unkE8;            // at 0xE8
    int mBallNum;         // at 0xEC, balls that are left
    int mPins[HOLE_NUM];  // at 0xF0
    int mTees[HOLE_NUM];  // at 0x118
};

//! @}

#endif
