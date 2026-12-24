#ifndef RP_SPORTS_GOL_SEQUENCE_NEARPIN_H
#define RP_SPORTS_GOL_SEQUENCE_NEARPIN_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolPhaseBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Sequence of the training game and the fitness test "Hitting the Green"
 * @details RPGolSequenceManager owns it, and runs one phase at a time. The
 * player has ten shots with a new pin and tee each. The distances to the pin
 * add up, and the lowest total is the best:
 * - Start: Intro, or FitnessStart in the fitness test, then GameStart
 * - Each shot: Shot, Result, NextShot
 * - After the last shot: End
 */
class RPGolSequenceNearpin : public RPGolDebugObject {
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
     * @brief Moves to the next tee and pin
     */
    class NextShot : public RPGolPhaseBase {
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
     * @brief Shows the distance to the pin
     */
    class Result : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Ends the game
     */
    class End : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

public:
    enum { SHOT_NUM = 10 };

public:
    void ShowResult();
    f32 GetTotal(BOOL cm) const;
    // MATCH: The compiler would inline this into Result::Calc
    void PlayResultSe() DECOMP_DONT_INLINE;

public:
    Start mStart;               // at 0x4
    Intro mIntro;               // at 0x18
    FitnessStart mFitnessStart; // at 0x2C
    GameStart mGameStart;       // at 0x40
    NextShot mNextShot;         // at 0x54
    Shot mShot;                 // at 0x68
    Result mResult;             // at 0x7C
    End mEnd;                   // at 0x90
    //! Distances to the pin (ten per meter), or a DISTANCE_* value
    f32 mDistances[SHOT_NUM];   // at 0xA4
    int mShotIndex;             // at 0xCC
    int unkD0;                  // at 0xD0, set to 0, never read
    int mTotal;                 // at 0xD4, tenths of a foot, only US version
    int mPins[SHOT_NUM];        // at 0xD8, numbers in the course data
    int mTees[SHOT_NUM];        // at 0x100, numbers in the course data
};

//! @}

#endif
