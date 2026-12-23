#ifndef RP_SPORTS_BSB_FIELDER_SEQUENCE_H
#define RP_SPORTS_BSB_FIELDER_SEQUENCE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlVec.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbFielder;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief States of a fielder, and of a runner of the batting team
 */
class RPBsbFielderSequence : public RPUtlBaseSequence {
public:
    RPBsbFielderSequence();
    virtual ~RPBsbFielderSequence(); // at 0x8

    virtual void CalcInit();                        // at 0x14
    virtual void Configure(RPBsbFielder* pFielder); // at 0x18
    virtual void Reset();                           // at 0x1C

    virtual void EnterWait();         // at 0x20
    virtual void CalcWait();          // at 0x24
    virtual void EnterReturn();       // at 0x28
    virtual void CalcReturn();        // at 0x2C
    virtual void EnterArrive();       // at 0x30
    virtual void CalcArrive();        // at 0x34
    virtual void EnterReady();        // at 0x38
    virtual void CalcReady();         // at 0x3C
    virtual void EnterChase();        // at 0x40
    virtual void CalcChase();         // at 0x44
    virtual void EnterJump();         // at 0x48
    virtual void CalcJump();          // at 0x4C
    virtual void EnterDive();         // at 0x50
    virtual void CalcDive();          // at 0x54
    virtual void EnterGiveUp();       // at 0x58
    virtual void CalcGiveUp();        // at 0x5C
    virtual void EnterCatch();        // at 0x60
    virtual void CalcCatch();         // at 0x64
    virtual void EnterDiveCatch();    // at 0x68
    virtual void CalcDiveCatch();     // at 0x6C
    virtual void EnterHold();         // at 0x70
    virtual void CalcHold();          // at 0x74
    virtual void EnterThrow();        // at 0x78
    virtual void CalcThrow();         // at 0x7C
    virtual void EnterBaseRun();      // at 0x80
    virtual void CalcBaseRun();       // at 0x84
    virtual void EnterBaseStop();     // at 0x88
    virtual void CalcBaseStop();      // at 0x8C
    virtual void EnterBaseWait();     // at 0x90
    virtual void CalcBaseWait();      // at 0x94
    virtual void EnterCatcherWait();  // at 0x98
    virtual void CalcCatcherWait();   // at 0x9C
    virtual void EnterCatcherCatch(); // at 0xA0
    virtual void CalcCatcherCatch();  // at 0xA4

    bool IsWaiting() const;
    /**
     * @brief Gets ready for the pitch
     */
    void StartReady();
    /**
     * @brief Puts the fielder on the home position
     */
    void ResetToHome();
    /**
     * @brief Ends the play, the fielder walks home
     */
    void ReturnHome();
    void StartBaseRun();
    bool IsThrowing() const;
    bool IsJumping() const;
    bool IsDiving() const;
    /**
     * @brief Tests whether the fielder missed the ball, first part
     */
    bool IsMissed() const;
    /**
     * @brief Tests whether the fielder missed the ball, second part
     */
    bool IsMissed2() const;
    bool IsCatcherCatch() const;
    bool IsBaseRun() const;
    bool IsBaseStop() const;
    bool IsBaseWait() const;

    /**
     * @brief Sets the velocity that leads to the target position
     */
    void CalcVel(f32 step);
    /**
     * @brief Runs to a position
     *
     * @param turn Whether to face the position
     */
    void StartReturn(const RPUtlVec3& rPos, bool turn);
    /**
     * @brief Gets where the glove is
     */
    RPUtlVec3 GetGlovePos();
    /**
     * @brief Gets the direction of the glove in a dive
     */
    RPUtlVec3 GetDiveGloveDir();

private:
    RPUtlSequenceState<RPBsbFielderSequence> mWaitState;         // at 0x2C
    RPUtlSequenceState<RPBsbFielderSequence> mReadyState;        // at 0x4C
    RPUtlSequenceState<RPBsbFielderSequence> mChaseState;        // at 0x6C
    RPUtlSequenceState<RPBsbFielderSequence> mJumpState;         // at 0x8C
    RPUtlSequenceState<RPBsbFielderSequence> mDiveState;         // at 0xAC
    RPUtlSequenceState<RPBsbFielderSequence> mReturnState;       // at 0xCC
    RPUtlSequenceState<RPBsbFielderSequence> mGiveUpState;       // at 0xEC
    RPUtlSequenceState<RPBsbFielderSequence> mArriveState;       // at 0x10C
    RPUtlSequenceState<RPBsbFielderSequence> mCatchState;        // at 0x12C
    RPUtlSequenceState<RPBsbFielderSequence> mDiveCatchState;    // at 0x14C
    RPUtlSequenceState<RPBsbFielderSequence> mHoldState;         // at 0x16C
    RPUtlSequenceState<RPBsbFielderSequence> mThrowState;        // at 0x18C
    RPUtlSequenceState<RPBsbFielderSequence> mBaseRunState;      // at 0x1AC
    RPUtlSequenceState<RPBsbFielderSequence> mBaseStopState;     // at 0x1CC
    RPUtlSequenceState<RPBsbFielderSequence> mBaseWaitState;     // at 0x1EC
    RPUtlSequenceState<RPBsbFielderSequence> mCatcherWaitState;  // at 0x20C
    RPUtlSequenceState<RPBsbFielderSequence> mCatcherCatchState; // at 0x22C
    RPBsbFielder* mpFielder; // at 0x24C
    int mStep;               // at 0x250
    f32 mTimer;              // at 0x254
    bool mIsGloveSet;        // at 0x258, the catcher reaches for the ball
};

//! @}

#endif
