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
 * @brief Sequence of the training game and the fitness test "Putting"
 * @details RPGolSequenceManager owns it, and runs one phase at a time. The
 * player has five balls for ten holes, and must hole each putt with one stroke.
 * A miss costs a ball, and the player tries the same hole again:
 * - Start: Intro, or FitnessStart in the fitness test, then GameStart
 * - Each putt: Shot, Result, then NextHole or Retry
 * - After the last hole or ball: Cleared or Failed, then End
 */
class RPGolSequenceOnepat : public RPGolDebugObject {
public:
    /**
     * @brief Sets up the game
     */
    class Start : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Introduces the player
     */
    class Intro : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Takes the place of Intro in the fitness test, and shows nothing
     */
    class FitnessStart : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the "Start" caption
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

    int GetScore() const;
    /**
     * @brief Shows the result of the shot
     */
    class Result : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Follows the loss of the last ball
     */
    class Failed : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Follows the last hole
     */
    class Cleared : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Ends the game
     */
    class End : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC

    private:
        void Finish(RPGolSequenceOnepat* pSequence);
    };

public:
    enum { HOLE_NUM = 10, BALL_NUM = 5 };

public:
    void ShowResult();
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
    f32 mDistance;              // at 0xE0, to the pin, 0 if it is in the cup
    int mClearNum;              // at 0xE4, holes, also the current index
    int unkE8;                  // at 0xE8, set to 0, never read
    int mBallNum;               // at 0xEC, balls that are left
    int mPins[HOLE_NUM];        // at 0xF0, numbers in the course data
    int mTees[HOLE_NUM];        // at 0x118, numbers in the course data
};

//! @}

#endif
