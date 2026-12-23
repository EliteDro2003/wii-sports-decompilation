#ifndef RP_SPORTS_GOL_SEQUENCE_STROKE_H
#define RP_SPORTS_GOL_SEQUENCE_STROKE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolPhaseBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Sequence of the normal game
 */
class RPGolSequenceStroke : public RPGolDebugObject {
public:
    /**
     * @brief Sets up the hole
     */
    class HoleStart : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the hole
     */
    class HoleDemo : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the next player
     */
    class PlayerChange : public RPGolPhaseBase {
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
     * @brief Shows the result of the hole for a player
     */
    class CupIn : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the distance of the shot, or where the ball was lost
     */
    class ShotResult : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows that a player has no strokes left
     */
    class GiveUp : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Selects the next player
     */
    class NextShot : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Changes to the next hole
     */
    class NextHole : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Shows the scorecard
     */
    class Scorecard : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

    /**
     * @brief Starts the result of the game
     */
    class FinalResult : public RPGolPhaseBase {
    public:
        virtual void Calc() override; // at 0xC
    };

public:
public:
    HoleStart mHoleStart;       // at 0x4
    HoleDemo mHoleDemo;         // at 0x18
    PlayerChange mPlayerChange; // at 0x2C
    Shot mShot;                 // at 0x40
    CupIn mCupIn;               // at 0x54
    ShotResult mShotResult;     // at 0x68
    GiveUp mGiveUp;             // at 0x7C
    NextShot mNextShot;         // at 0x90
    NextHole mNextHole;         // at 0xA4
    Scorecard mScorecard;       // at 0xB8
    FinalResult mFinalResult;   // at 0xCC
    int mExplainState; // at 0xE0
    int mExplainTimer; // at 0xE4
    int unkE8;         // at 0xE8
    int unkEC;         // at 0xEC
    bool unkF0;        // at 0xF0
    bool unkF1;        // at 0xF1
    bool unkF2;        // at 0xF2
    int unkF4;         // at 0xF4
};

//! @}

#endif
