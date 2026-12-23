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
 * @brief Sequence of the training to hit the green
 */
class RPGolSequenceNearpin : public RPGolDebugObject {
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
     * @brief Shows the result of the event
     */
    class End : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

public:
    enum { SHOT_NUM = 10 };

public:
    /**
     * @brief Shows the result of the shot
     */
    void ShowResult();
    /**
     * @brief Gets the total distance of all shots
     *
     * @param cm Whether to return centimeters instead of meters
     */
    f32 GetTotal(BOOL cm) const;
    /**
     * @brief Starts the sound for the result of the shot
     *
     * @note The original does not inline it into Result::Calc
     */
    void PlayResultSe() const DECOMP_DONT_INLINE;

public:
    Start mStart;               // at 0x4
    Intro mIntro;               // at 0x18
    FitnessStart mFitnessStart; // at 0x2C
    GameStart mGameStart;       // at 0x40
    NextShot mNextShot;         // at 0x54
    Shot mShot;                 // at 0x68
    Result mResult;             // at 0x7C
    End mEnd;                   // at 0x90
    f32 mDistances[SHOT_NUM]; // at 0xA4
    int mShotIndex;           // at 0xCC
    int unkD0;                // at 0xD0
    int mTotal;               // at 0xD4, in tenths of a foot
    int mPins[SHOT_NUM];      // at 0xD8
    int mTees[SHOT_NUM];      // at 0x100
};

//! @}

#endif
