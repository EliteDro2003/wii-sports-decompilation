#ifndef RP_SPORTS_BSB_SEQUENCE_RENZOKU_H
#define RP_SPORTS_BSB_SEQUENCE_RENZOKU_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBatting2D;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Batting Practice (training)
 * @details RPBsbSequenceManager creates it, also for the fitness test. The CPU
 * pitcher throws 30 balls, and the player tries to hit as many of them in a row
 * as possible. A hit counts when the ball flies roughly to the front. The more
 * hits, the faster the balls follow each other and the harder they are.
 *
 * A ball goes through the states PitchWait, Pitch and NextBall. The balls that
 * were hit keep flying during the next pitches and can bounce off each other,
 * so there are many ball objects.
 */
class RPBsbSequenceRenzoku : public RPBsbSequenceBase {
public:
    typedef RPUtlSequenceState<RPBsbSequenceRenzoku> RenzokuState;

    enum { cBallObjNum = 50 };

public:
    RPBsbSequenceRenzoku();
    virtual ~RPBsbSequenceRenzoku(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void Configure(RPBsbConfig* pConfig); // at 0x18
    virtual void LoadResource();                  // at 0x1C
    virtual void Reset();                         // at 0x20
    virtual BOOL Update(f32 step);                // at 0x24
    virtual void CalcView();                      // at 0x28
    virtual void DrawOpa();                       // at 0x34
    virtual void DrawShadow();                    // at 0x3C
    virtual void Exit();                          // at 0x48
    virtual u32 GetPhysicalScore();               // at 0x4C
    virtual void StoreResult();                   // at 0x50

    virtual void EnterMain();   // at 0x74
    virtual void CalcMain();    // at 0x78
    virtual void EnterFinish(); // at 0x7C
    virtual void CalcFinish();  // at 0x80

    virtual void CalcPlay(f32 step); // at 0x8C

    virtual void EnterSetup();     // at 0x94
    virtual void CalcSetup();      // at 0x98
    virtual void EnterPitchWait(); // at 0x9C
    virtual void CalcPitchWait();  // at 0xA0
    virtual void EnterPitch();     // at 0xA4
    virtual void CalcPitch();      // at 0xA8
    virtual void EnterNextBall();  // at 0xAC
    virtual void CalcNextBall();   // at 0xB0

private:
    void Setup();
    void CalcBalls(f32 step);
    void StartComboSound(int combo) DECOMP_DONT_INLINE;
    f32 GetMissRate() const;

private:
    RenzokuState mSetupState;     // at 0x144
    RenzokuState mPitchWaitState; // at 0x164, until the pitcher lets go
    RenzokuState mPitchState;     // at 0x184, until the ball is hit or missed
    RenzokuState mNextBallState;  // at 0x1A4, short delay

    int unk1C4;                // at 0x1C4, set to 0, never read
    RPBsbBatting2D* mpBatting; // at 0x1C8, the numbers on the screen
    RPBsbBall* mpBalls;        // at 0x1CC, array of cBallObjNum
    int mBallCount;            // at 0x1D0, balls thrown so far
    int mHitCount;             // at 0x1D4
    int mCombo;                // at 0x1D8, hits in a row
    int mMaxCombo;             // at 0x1DC, never used
    int mBallIdx;              // at 0x1E0, last pitched ball in mpBalls, or -1
    f32 mComboScore;           // at 0x1E4, each hit adds its mCombo
};

//! @}

#endif
