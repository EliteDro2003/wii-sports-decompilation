#ifndef RP_SPORTS_GOL_SEQUENCE_STROKE_H
#define RP_SPORTS_GOL_SEQUENCE_STROKE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolPhaseBase.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolBall;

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
    /**
     * @brief Gets the icon of the place where the ball lies
     * (RPGolLayoutArg::mLie)
     */
    static int GetLie(const RPGolBall* pBall);

    /**
     * @brief Shows the result of the hole and starts its fanfare
     */
    void ShowResult();
    /**
     * @brief Fills the scorecard, and saves new best scores
     */
    void SetupScorecard();
    /**
     * @brief Gets the skill points for a score, which halve every two strokes
     */
    static f32 GetSkillGain(f32 diff);
    /**
     * @brief Changes the skill levels after the game
     */
    void UpdateSkillLevel();
    /**
     * @brief Counts the holes in one of the game
     */
    void UpdateAceCount();
    /**
     * @brief Requests the sounds about the end of the shot
     */
    void RequestEndSe();
    /**
     * @brief Starts the sounds about the shot while the ball moves
     */
    void CalcMoveSe();
    /**
     * @brief Updates the explanation of the controls
     */
    void CalcExplain();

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
    int mExplainState;   // at 0xE0, 0 if there is no explanation
    int mExplainTimer;   // at 0xE4, frames since the window opened
    int mMessageTimer;   // at 0xE8, frames since the message changed
    int mCloseTimer;     // at 0xEC
    bool mIsNearEnd;     // at 0xF0, the ball will stop close to the cup
    bool mIsNearPass;    // at 0xF1, the ball will pass close to the cup
    bool mIsCupSide;     // at 0xF2, the ball has touched the rim of the cup
    int mPassTimer;      // at 0xF4, frames since the ball has left the rim
};

//! @}

#endif
