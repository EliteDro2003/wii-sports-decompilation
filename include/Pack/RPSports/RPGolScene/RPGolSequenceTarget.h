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
 * @brief Sequence of the training game and the fitness test "Target Practice"
 * @details RPGolSequenceManager owns it, and runs one phase at a time. The
 * player has ten shots from the same tee at targets with rings (RPGolTarget).
 * RPGolSequenceManager::HitTarget passes on the points of each shot:
 * - Start: Intro, or FitnessStart in the fitness test, then GameStart
 * - Each shot: Shot, Result, NextShot
 * - After the last shot: End
 */
class RPGolSequenceTarget : public RPGolDebugObject {
public:
    /**
     * @brief Sets up the game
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
     * @brief Waits for the shot and its points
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
     * @brief Ends the game
     */
    class End : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

public:
    enum { SHOT_NUM = 10 };

    //! No score yet
    enum { SCORE_NONE = -9999 };

    //! Frames from the start of a shot to the end of the wind announcement
    enum { WIND_FRAME = 110 };

    void SetupWinds();
    int GetScore() const;
    int GetTotal() const;
    void ShowShotInfo();
    void SetScore(int score, const RPGolVec3& rPos, int target);
    BOOL IsScored() const;
    // MATCH: The compiler would inline these two
    void PlayHitSe() DECOMP_DONT_INLINE;
    void PlayScoreFanfare() DECOMP_DONT_INLINE;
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
    int mScores[SHOT_NUM];      // at 0xA4, points, or SCORE_NONE
    int mShotIndex;             // at 0xCC
    int unkD0;                  // at 0xD0, set to 0, never read
    bool mHasScored;            // at 0xD4, the current shot has its points
    int mWindDirs[SHOT_NUM];    // at 0xD8, 0 to 7
    int mWindSpeeds[SHOT_NUM];  // at 0x100, 0 to 15
    int mWindTimer;             // at 0x128, frames left, see CalcWind
    bool mHasShownWind;         // at 0x12C, the text of the wind has pulsed
};

//! @}

#endif
