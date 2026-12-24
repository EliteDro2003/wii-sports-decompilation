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
 * @brief Sequence of the normal game, for one to four players
 * @details RPGolSequenceManager owns it, and runs one phase at a time. The
 * scene is loaded again for each hole:
 * - Start of a hole: HoleStart, HoleDemo
 * - Each stroke: PlayerChange, Shot, then CupIn or ShotResult, NextShot. GiveUp
 *   follows ShotResult when the player has no strokes left
 * - All players are done: NextHole
 * - After the last hole: Scorecard, FinalResult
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
     * @brief Shows the hole before the first stroke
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

    //! Steps of the explanation (CalcExplain)
    enum EExplain {
        EExplain_None,
        EExplain_Start,        //!< Opens the window: how to swing
        EExplain_Swing,        //!< Waits for a swing
        EExplain_Gauge,        //!< Shows the message about the power gauge
        EExplain_GaugeWait,    //!< Waits 300 frames
        EExplain_Power,        //!< Shows the message about too much power
        EExplain_PowerWait,    //!< Waits 450 frames
        EExplain_Practice,     //!< Shows the message about practice swings
        EExplain_PracticeWait, //!< Waits 450 frames, and closes the window
        EExplain_Shot,         //!< Opens the window again: how to hit the ball
        EExplain_ShotWait,     //!< Waits for the A Button
        EExplain_Close,        //!< Waits until the window is closed
    };

public:
    static int GetLie(const RPGolBall* pBall);

    void ShowResult();
    void SetupScorecard();
    static f32 GetSkillGain(f32 diff);
    void UpdateSkillLevel();
    void UpdateAceCount();
    void RequestEndSe();
    void CalcMoveSe();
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
    int mExplainState;          // at 0xE0, EExplain
    int mExplainTimer;          // at 0xE4, frames in EExplain_Swing
    int mMessageTimer;          // at 0xE8, frames since the message changed
    int mCloseTimer;            // at 0xEC, frames left in EExplain_Close
    bool mIsNearEnd;            // at 0xF0, the ball will stop near the cup
    bool mIsNearPass;           // at 0xF1, the ball will pass near the cup
    bool mHasTouchedRim;        // at 0xF2, the ball has touched the cup's rim
    int mPassTimer;             // at 0xF4, frames away from the cup after that
};

//! @}

#endif
