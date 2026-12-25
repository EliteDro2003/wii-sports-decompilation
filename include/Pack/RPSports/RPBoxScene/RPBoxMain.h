#ifndef RP_SPORTS_BOX_MAIN_H
#define RP_SPORTS_BOX_MAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDohStateMgr.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Runs the rules of the match and of the training modes
 * @details RPBoxScene owns it. It is a state machine in two levels: mState is
 * the part of the match or of the training (EMatchState or ETrainingState), and
 * mPhase is the step inside of that part. Both count frames from 0. A change of
 * a state takes effect in the next frame.
 *
 * Each state tells the other managers what to do: RPBoxPosition moves the
 * boxers, RPBoxCameraChanger picks the camera, RPBoxLayoutManager shows the 2D
 * layouts, and RPBoxReplay records the fight or plays it back.
 */
class RPBoxMain {
public:
    /**
     * @brief Mode
     * @details Calc picks one of the first five and keeps it. The game never
     * sets the ones after EMode_None.
     */
    enum EMode {
        EMode_Single,  //!< One player against the CPU
        EMode_Versus,  //!< Two players
        EMode_Mitt,    //!< Training with the mitts
        EMode_Ball,    //!< Training with thrown balls
        EMode_Sandbag, //!< Training with sandbags
        EMode_None,    //!< Before the mode is known
        EMode_6,       //!< One boxer alone
        EMode_Demo,    //!< Has the boxers of EMode_Single, purpose unknown
        EMode_8,       //!< Only RPBoxCameraChanger knows it
    };

    /**
     * @brief States of a match, see mState
     */
    enum EMatchState {
        EMatchState_Intro,      //!< Shows the names of the players
        EMatchState_RoundStart, //!< The boxers walk to the center
        EMatchState_Ready,      //!< "Fight", also after a knockdown
        EMatchState_Explain,    //!< Explains the controls before round one
        EMatchState_Fight,      //!< The time runs
        EMatchState_RoundEnd,   //!< The time is over
        EMatchState_Down,       //!< Counts, and shows the replay of a knockout
        EMatchState_NextRound,  //!< Lasts one frame
        EMatchState_Judge,      //!< Shows who won each round
        EMatchState_Result,     //!< Shows the winner, then the result screen
    };

    /**
     * @brief Phases of EMatchState_Down, see mPhase
     */
    enum EDownPhase {
        EDownPhase_Wait,      //!< Until a boxer lies on the floor
        EDownPhase_Text,      //!< Shows "Down"
        EDownPhase_Count,     //!< Shows one number of the count
        EDownPhase_NextCount, //!< Goes to the next number, or to the knockout
        EDownPhase_GetUp,     //!< Everybody stands again, back to the fight
        EDownPhase_Ko,        //!< Picks the winner, shows "KO"
        EDownPhase_Replay,    //!< Shows the two replays
        EDownPhase_7,         //!< Not used
        EDownPhase_End,       //!< Fades out
    };

    /**
     * @brief States of the training modes, see mState
     */
    enum ETrainingState {
        ETrainingState_Ready, //!< Introduction and "Start"
        ETrainingState_Play,  //!< The time runs
        ETrainingState_End,   //!< "Finish", then the result screen
    };

    /**
     * @brief Result of the match or of one round
     */
    enum EResult {
        EResult_None,
        EResult_Win0,
        EResult_Win1,
        EResult_Draw,
    };

    /**
     * @brief Flags
     */
    enum {
        EFlag_Gauge = 1 << 0, //!< The gauge is shown
    };

    //! Entries of the score tables, a match uses only the first three
    static const int SCORE_MAX = 12;

public:
    EMode mMode;                // at 0x0
    RPUtlDohStateMgr mState;    // at 0x4
    RPUtlDohStateMgr mPhase;    // at 0x18, step inside of mState
    f32 mTime;                  // at 0x2C, remaining game frames
    f32 mTimeRatio;             // at 0x30, mTime over its start value, not read
    u16 unk34;                  // at 0x34, never used
    u16 mTrainingScore;         // at 0x36, not read
    EResult mResult;            // at 0x38
    int mScores[SCORE_MAX];     // at 0x3C, winner of each round, see EResult
    //! Damage that each boxer took in each round
    f32 mDamages[2][SCORE_MAX]; // at 0x6C
    u8 mRound;                  // at 0xCC, 0 to 2
    s8 mDownCount;              // at 0xCD, numbers counted so far, or -1
    f32 mDownFrame;             // at 0xD0, mDownCount with its fraction, or -1
    char mLastRound;            // at 0xD4, gets the big cheer, see Judge
    u8 mReplayIndex;            // at 0xD5, number of the replay, 0 or 1
    s16 mReplayFrame;           // at 0xD6, frames of both replays, not read
    u16 unkD8;                  // at 0xD8, never used
    u16 unkDA;                  // at 0xDA, set to 0, never read
    u16 unkDC;                  // at 0xDC, set to 0, never read
    int unkE0;                  // at 0xE0, set to 0, never read
    u8 mHintBoxer;              // at 0xE4, boxer that dodged, see ShowHint
    u32 mFlags;                 // at 0xE8, only EFlag_Gauge

public:
    RPBoxMain();
    virtual ~RPBoxMain() {} // at 0x8

    virtual void Configure();    // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x14
    virtual void Calc();         // at 0x18
    //! Empty, its purpose is unknown. Runs between Calc and CalcPhysics of the
    //! objects
    virtual void VF_0x1C();      // at 0x1C
    virtual void CalcLayout();   // at 0x20
    virtual void Exit();         // at 0x24
    virtual void UserDraw();     // at 0x28

    BOOL Stub_802CB9C4() const;
    bool IsDefeatChampion(int player) const;

    BOOL IsReplay() const;
    BOOL IsExplaining() const;

    EMode GetMode() const {
        return mMode;
    }

private:
    inline f32 GetTimeMax() const;
    inline BOOL IsSingle() const;
    inline BOOL IsExplainRound() const;
    inline BOOL IsSkipAny() const;
    inline BOOL IsMatch() const;

    void CalcFTest(int points, int penalty);
    void ShowGauge(BOOL show);
    void ShowHint(int kind, u8 boxer, BOOL show) const;
    bool IsSkipReplay() const;
    void CalcSkillLevel();
    void Judge();
    void ClearScore();

    void CalcTrainingEnd();
    void CalcTrainingPlay();
    void CalcTrainingReady();
    void CalcResult();
    void CalcJudge();
    void CalcDown();
    void CalcFight();
    void CalcExplain();
    void CalcMatch();
};

//! @}

#endif
