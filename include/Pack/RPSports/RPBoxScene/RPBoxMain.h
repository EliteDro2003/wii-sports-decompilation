#ifndef RP_SPORTS_BOX_MAIN_H
#define RP_SPORTS_BOX_MAIN_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_3.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Runs the rules of the match and of the training modes
 */
class RPBoxMain {
public:
    /**
     * @brief Mode
     */
    enum EMode {
        EMode_Single,  //!< One player against the CPU
        EMode_Versus,  //!< Two players
        EMode_Mitt,    //!< Training with the mitts
        EMode_Ball,    //!< Training with thrown balls
        EMode_Sandbag, //!< Training with sandbags
        EMode_None,    //!< Before the mode is known
        EMode_6,       //!< One boxer alone, looks unused
        EMode_Demo,    //!< CPU against CPU (guess)
        EMode_8,       //!< Only RPBoxCameraChanger knows it
    };

    /**
     * @brief States of a match, see mState
     */
    enum EMatchState {
        EMatchState_Intro,      //!< Shows the names of the players
        EMatchState_RoundStart, //!< The boxers walk to the center
        EMatchState_Ready,      //!< Waits for the start of the round
        EMatchState_Explain,    //!< Explains the controls before round one
        EMatchState_Fight,
        EMatchState_RoundEnd,
        EMatchState_Down,      //!< Counts, and shows the replay of a knockout
        EMatchState_NextRound, //!< Lasts one frame
        EMatchState_Judge,     //!< Shows who won each round
        EMatchState_Result,
    };

    /**
     * @brief Phases of EMatchState_Down, see mPhase
     */
    enum EDownPhase {
        EDownPhase_Wait,
        EDownPhase_Text,
        EDownPhase_Count,
        EDownPhase_NextCount,
        EDownPhase_GetUp,
        EDownPhase_Ko,
        EDownPhase_Replay,
        EDownPhase_7, //!< Not used
        EDownPhase_End,
    };

    /**
     * @brief States of the training modes, see mState
     */
    enum ETrainingState {
        ETrainingState_Ready,
        ETrainingState_Play,
        ETrainingState_End,
    };

    /**
     * @brief Result of the match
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

    //! Entries of the score tables
    static const int SCORE_MAX = 12;

public:
    EMode mMode;                // at 0x0
    RP_DEBUG_STUB_3 mState;     // at 0x4
    RP_DEBUG_STUB_3 mPhase;     // at 0x18, step inside of mState
    f32 mTime;                  // at 0x2C
    f32 mTimeRatio;             // at 0x30, mTime over the length of the mode
    u16 unk34;                  // at 0x34
    u16 mTrainingScore;         // at 0x36
    EResult mResult;            // at 0x38
    int mScores[SCORE_MAX];     // at 0x3C, winner of each round, see EResult
    //! Damage of each boxer in each round
    f32 mDamages[2][SCORE_MAX]; // at 0x6C
    u8 mRound;                  // at 0xCC
    s8 mDownCount;              // at 0xCD
    f32 mDownFrame;             // at 0xD0, count with a fraction
    char mLastRound;            // at 0xD4, round that decides the match
    u8 mReplayIndex;            // at 0xD5
    s16 mReplayFrame;           // at 0xD6
    u16 unkD8;                  // at 0xD8
    u16 unkDA;                  // at 0xDA
    u16 unkDC;                  // at 0xDC
    int unkE0;                  // at 0xE0
    u8 mHintBoxer;              // at 0xE4, other boxer than the one with a hint
    u32 mFlags;                 // at 0xE8

public:
    RPBoxMain();
    virtual ~RPBoxMain() {} // at 0x8

    virtual void Configure();    // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x14
    virtual void Calc();         // at 0x18
    virtual void VF_0x1C();      // at 0x1C
    virtual void CalcLayout();   // at 0x20
    virtual void Exit();         // at 0x24
    virtual void UserDraw();     // at 0x28

    /**
     * @brief Always false
     */
    BOOL Stub_802CB9C4() const;
    /**
     * @brief Tests whether a player has beaten the champion
     */
    bool IsDefeatChampion(int player) const;

    /**
     * @brief Tests whether a match shows a replay
     */
    BOOL IsReplay() const;
    /**
     * @brief Tests whether the boxers are being introduced (guess)
     */
    BOOL IsIntro() const;

    EMode GetMode() const {
        return mMode;
    }

private:
    inline f32 GetTimeMax() const;
    inline BOOL IsSingle() const;
    inline BOOL IsExplain() const;
    inline BOOL IsLose() const;
    inline BOOL IsFadeBlack() const;
    inline int GetLayoutType() const;
    inline BOOL IsSkipAny() const;
    inline void SetFade(f32 ratio) const;

    /**
     * @brief Updates the numbers of the training modes
     *
     * @param score Hits
     * @param miss Misses, or -1 to hide them
     */
    void CalcFTest(int score, int miss);
    /**
     * @brief Shows or hides the gauge of the match
     */
    void ShowGauge(BOOL show);
    /**
     * @brief Shows or hides a hint for a player
     *
     * @param kind Which hint (guess)
     * @param boxer Boxer of the player
     * @param show Whether to show the hint
     */
    void ShowHint(int kind, u8 boxer, BOOL show);
    /**
     * @brief Tests whether a player skips the replay
     */
    bool IsSkipReplay() const;
    /**
     * @brief Gives the player the new skill level after a match
     */
    void CalcSkillLevel();
    /**
     * @brief Decides who won each round and the match
     */
    void Judge();
    /**
     * @brief Forgets the scores of the last match
     */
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
