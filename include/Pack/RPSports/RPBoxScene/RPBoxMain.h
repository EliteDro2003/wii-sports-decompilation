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

    //! Entries of the score tables
    static const int SCORE_MAX = 12;

public:
    EMode mMode;                // at 0x0
    RP_DEBUG_STUB_3 mState;     // at 0x4
    RP_DEBUG_STUB_3 mPhase;     // at 0x18, step inside of mState
    f32 mTime;                  // at 0x2C
    f32 mTimeRatio;             // at 0x30, mTime over the length of the mode
    u16 unk34;                  // at 0x34
    u16 unk36;                  // at 0x36
    EResult mResult;            // at 0x38
    int mScores[SCORE_MAX];     // at 0x3C
    f32 unk6C[SCORE_MAX];       // at 0x6C, three per player (guess)
    f32 unk9C[SCORE_MAX];       // at 0x9C
    u8 mRound;                  // at 0xCC
    s8 mDownCount;              // at 0xCD
    f32 unkD0;                  // at 0xD0
    u8 unkD4;                   // at 0xD4
    u8 mReplayIndex;            // at 0xD5
    s16 unkD6;                  // at 0xD6
    u16 unkD8;                  // at 0xD8
    u16 unkDA;                  // at 0xDA
    u16 unkDC;                  // at 0xDC
    int unkE0;                  // at 0xE0
    u8 unkE4;                   // at 0xE4
    int unkE8;                  // at 0xE8

public:
    RPBoxMain();
    virtual ~RPBoxMain(); // at 0x8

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
};

//! @}

#endif
