#ifndef RP_SPORTS_BSB_JUDGE_SEQUENCE_H
#define RP_SPORTS_BSB_JUDGE_SEQUENCE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>
#include <Pack/RPUtility/RPUtlObject.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbField;
class RPBsbFielderManager;
class RPBsbSequenceVs;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Plays of a match, from the first pitch to the last out
 * @details RPBsbSequenceVs owns it and calls Calc once per frame, after
 * RPBsbJudge::Update. The judge decides what happened, and this class shows it:
 * texts, voices, cameras, runners, and the change of batters and sides.
 *
 * The states of a play:
 * - Setup, PitchWait and Pitch, until the ball is hit or the pitch is over
 * - Hit, until the judge has a result
 * - Count for a strike, a ball or a foul, then EndPlay
 * - Result for a hit or a walk. The runners go.
 * - Out, then ChangeSide or NextBatter
 * - Next, then Setup again. After the match, End.
 */
class RPBsbJudgeSequence : public RPUtlBaseSequence {
public:
    RPBsbJudgeSequence();
    virtual ~RPBsbJudgeSequence(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void Configure(RPBsbSequenceVs* pSequence); // at 0x18
    virtual void Reset();                               // at 0x1C

    virtual void EnterStart();      // at 0x20
    virtual void CalcStart();       // at 0x24
    virtual void EnterSetup();      // at 0x28
    virtual void CalcSetup();       // at 0x2C
    virtual void EnterPitchWait();  // at 0x30
    virtual void CalcPitchWait();   // at 0x34
    virtual void EnterPitch();      // at 0x38
    virtual void CalcPitch();       // at 0x3C
    virtual void EnterHit();        // at 0x40
    virtual void CalcHit();         // at 0x44
    virtual void EnterCount();      // at 0x48
    virtual void CalcCount();       // at 0x4C
    virtual void EnterResult();     // at 0x50
    virtual void CalcResult();      // at 0x54
    virtual void EnterOut();        // at 0x58
    virtual void CalcOut();         // at 0x5C
    virtual void EnterChangeSide(); // at 0x60
    virtual void CalcChangeSide();  // at 0x64
    virtual void EnterEndPlay();    // at 0x68
    virtual void CalcEndPlay();     // at 0x6C
    virtual void EnterNext();       // at 0x70
    virtual void CalcNext();        // at 0x74
    virtual void EnterEnd();        // at 0x78
    virtual void CalcEnd();         // at 0x7C
    virtual void EnterNextBatter(); // at 0x80
    virtual void CalcNextBatter();  // at 0x84

    BOOL IsEnd() const;

private:
    typedef RPUtlSequenceState<RPBsbJudgeSequence> State;

    State mStartState;      // at 0x2C
    State mSetupState;      // at 0x4C
    State mPitchWaitState;  // at 0x6C
    State mPitchState;      // at 0x8C
    State mHitState;        // at 0xAC
    State mCountState;      // at 0xCC
    State mResultState;     // at 0xEC
    State mOutState;        // at 0x10C
    State mChangeSideState; // at 0x12C
    State mEndPlayState;    // at 0x14C
    State mNextState;       // at 0x16C
    State mEndState;        // at 0x18C
    State mNextBatterState; // at 0x1AC

    // Nested after the states, because the vtables come out in this order

    /**
     * @brief Waits for a moment of the play and starts a sound of the crowd
     */
    class Sound : public RPUtlObject {
    public:
        enum EType {
            cType_Fly,      // The ball does not go to the side or back
            cType_Outfield, // The ball reaches the outfield
            cType_Landing,  // The ball lands on the grass of the outfield
            cType_Drop,     // A fielder drops the ball
            cType_Catch,    // A fielder gets the ball with a jump or a dive
            cTypeNum
        };

    public:
        Sound(int type)
            : mStep(0),
              mType(type),
              mTimer(0.0f),
              mpSequence(NULL),
              mpFielderManager(NULL),
              mpField(NULL),
              mpBall(NULL) {}
        virtual ~Sound(); // at 0x8

        virtual BOOL OnCalculate(); // at 0x18

        void Start();

    private:
        int mStep;     // at 0x14, only some types have steps
        int mType;     // at 0x18, EType
        f32 mTimer;    // at 0x1C, in frames
        int mPosition; // at 0x20, position number of the fielder

    public:
        RPBsbSequenceVs* mpSequence;           // at 0x24
        RPBsbFielderManager* mpFielderManager; // at 0x28
        RPBsbField* mpField;                   // at 0x2C
        RPBsbBall* mpBall;                     // at 0x30
    };

    RPBsbSequenceVs* mpSequence; // at 0x1CC
    int mStep;                   // at 0x1D0, step in the current state
    f32 mTimer;                  // at 0x1D4, in frames
    f32 mEndDelay;               // at 0x1D8, wait of the state EndPlay

public:
    f32 mFrameStep; // at 0x1DC, frames per update

private:
    Sound* mpSounds[Sound::cTypeNum]; // at 0x1E0
};

//! @}

#endif
