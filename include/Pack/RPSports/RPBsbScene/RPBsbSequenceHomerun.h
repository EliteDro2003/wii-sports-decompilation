#ifndef RP_SPORTS_BSB_SEQUENCE_HOMERUN_H
#define RP_SPORTS_BSB_SEQUENCE_HOMERUN_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbSequenceBase.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbFeet2D;
class RPBsbHomerun2D;
class RPBsbLytCommon;
class RPBsbLytHomerun;
class RPBsbSpeed2D;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Hitting Home Runs (training)
 * @details RPBsbSequenceManager creates it, also for the fitness test. The
 * player gets ten balls from a random CPU pitcher. Each home run counts, and
 * the more there are, the faster the next pitches are.
 *
 * A ball goes through the states PitchWait, Pitch, Hit, Judge and NextBall. A
 * missed ball skips Hit.
 */
class RPBsbSequenceHomerun : public RPBsbSequenceBase {
public:
    typedef RPUtlSequenceState<RPBsbSequenceHomerun> HomerunState;

    enum EMode {
        EMode_Short, // Three slow balls, not used
        EMode_Normal // Ten balls that get faster
    };

public:
    RPBsbSequenceHomerun();
    virtual ~RPBsbSequenceHomerun(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void Configure(RPBsbConfig* pConfig); // at 0x18
    virtual void LoadResource();                  // at 0x1C
    virtual void Reset();                         // at 0x20
    virtual BOOL Update(f32 step);                // at 0x24
    virtual void CalcView();                      // at 0x28
    virtual void Exit();                          // at 0x48
    virtual u32 GetPhysicalScore();               // at 0x4C
    virtual void StoreResult();                   // at 0x50

    virtual void EnterMain();   // at 0x74
    virtual void CalcMain();    // at 0x78
    virtual void EnterFinish(); // at 0x7C
    virtual void CalcFinish();  // at 0x80

    virtual void EnterSetup();     // at 0x94
    virtual void CalcSetup();      // at 0x98
    virtual void EnterPitchWait(); // at 0x9C
    virtual void CalcPitchWait();  // at 0xA0
    virtual void EnterPitch();     // at 0xA4
    virtual void CalcPitch();      // at 0xA8
    virtual void EnterHit();       // at 0xAC
    virtual void CalcHit();        // at 0xB0
    virtual void EnterJudge();     // at 0xB4
    virtual void CalcJudge();      // at 0xB8
    virtual void EnterNextBall();  // at 0xBC
    virtual void CalcNextBall();   // at 0xC0

private:
    int GetBallNum() const;
    int GetBallsLeft() const;

    void AddDistance(const nw4r::math::VEC3& rPos, BOOL homerun);

private:
    HomerunState mSetupState;     // at 0x144
    HomerunState mPitchWaitState; // at 0x164, until the pitcher lets go
    HomerunState mPitchState;     // at 0x184, until the ball is hit or missed
    HomerunState mHitState;       // at 0x1A4, until the result is known
    HomerunState mJudgeState;     // at 0x1C4, shows the result
    HomerunState mNextBallState;  // at 0x1E4, short delay

    RPBsbFeet2D* mpFeet;           // at 0x204
    RPBsbSpeed2D* mpSpeed;         // at 0x208
    RPBsbHomerun2D* mpHomerun2D;   // at 0x20C, marks for the balls
    RPBsbLytCommon* mpLytCommon;   // at 0x210
    RPBsbLytHomerun* mpLytHomerun; // at 0x214

    int unk218;         // at 0x218, set to 0, never read
    int mMode;          // at 0x21C, EMode
    int mBallCount;     // at 0x220, balls thrown so far
    int mHomerunCount;  // at 0x224
    int mBestDistance;  // at 0x228, in meters, without fouls, never used
    int mTotalDistance; // at 0x22C, of the home runs, in the unit of the region
    f32 mScore;         // at 0x230, from 0 to 1000, for the fitness test
    f32 unk234;         // at 0x234, set to 0, never read
};

//! @}

#endif
