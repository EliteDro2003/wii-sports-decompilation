#ifndef RP_SPORTS_GOL_SEQUENCE_TARGET_H
#define RP_SPORTS_GOL_SEQUENCE_TARGET_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolPhaseBase.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Sequence of the target practice
 */
class RPGolSequenceTarget : public RPGolDebugObject {
public:
    /**
     * @brief Sets up the event
     */
    class Start : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the targets and the player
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
     * @brief Waits for the shot and its end
     */
    class Shot : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the points of the shot
     */
    class Result : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Moves to the next shot
     */
    class NextShot : public RPGolPhaseBase {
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

    //! No score yet
    enum { SCORE_NONE = -9999 };

    /**
     * @brief Selects random winds for all shots
     */
    void SetupWinds();
    /**
     * @brief Gets the score of the training, up to 1000
     */
    int GetScore() const;
    /**
     * @brief Gets the sum of the points of all shots
     */
    int GetTotal() const;
    /**
     * @brief Shows the shot layout with the results so far
     */
    void ShowShotInfo();
    /**
     * @brief Sets the points of the shot, and moves the pin to the ball
     */
    void SetScore(int score, const RPGolVec3& rPos, int target);
    /**
     * @brief Tests whether the shot has its points
     */
    BOOL IsScored() const;
    /**
     * @brief Plays the sound of the hit, by the points
     */
    void PlayHitSe() DECOMP_DONT_INLINE;
    /**
     * @brief Plays the fanfare of the result, by the points
     */
    void PlayScoreFanfare() DECOMP_DONT_INLINE;
    /**
     * @brief Flashes the wind and plays its sound while the player waits
     */
    void CalcWind();

public:
    Start mStart;               // at 0x4
    Intro mIntro;               // at 0x18
    FitnessStart mFitnessStart; // at 0x2C
    GameStart mGameStart;       // at 0x40
    Shot mShot;                 // at 0x54
    Result mResult;             // at 0x68
    NextShot mNextShot;         // at 0x7C
    End mEnd;                   // at 0x90
    int mScores[SHOT_NUM];     // at 0xA4
    int mShotIndex;            // at 0xCC
    int unkD0;                 // at 0xD0
    bool mIsHit;               // at 0xD4
    int mWindDirs[SHOT_NUM];   // at 0xD8
    int mWindSpeeds[SHOT_NUM]; // at 0x100
    int mWindTimer;            // at 0x128
    bool unk12C;               // at 0x12C
};

//! @}

#endif
