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
 */
class RPBsbJudgeSequence : public RPUtlBaseSequence {
public:
    RPBsbJudgeSequence();
    virtual ~RPBsbJudgeSequence(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void Configure(RPBsbSequenceVs* pSequence); // at 0x18
    virtual void VF_0x1C();                             // at 0x1C

    // At the start of the match
    virtual void EnterStart(); // at 0x20
    virtual void CalcStart(); // at 0x24
    // Everybody takes their place
    virtual void EnterSetup(); // at 0x28
    virtual void CalcSetup(); // at 0x2C
    // Until the pitcher lets go
    virtual void EnterPitchWait(); // at 0x30
    virtual void CalcPitchWait(); // at 0x34
    // Until the ball is hit or caught
    virtual void EnterPitch(); // at 0x38
    virtual void CalcPitch(); // at 0x3C
    virtual void EnterHit(); // at 0x40
    virtual void CalcHit(); // at 0x44
    // Strike, ball or foul
    virtual void EnterCount(); // at 0x48
    virtual void CalcCount(); // at 0x4C
    // Hit or walk
    virtual void EnterResult(); // at 0x50
    virtual void CalcResult(); // at 0x54
    virtual void EnterOut(); // at 0x58
    virtual void CalcOut(); // at 0x5C
    virtual void EnterChangeSide(); // at 0x60
    virtual void CalcChangeSide(); // at 0x64
    virtual void EnterEndPlay(); // at 0x68
    virtual void CalcEndPlay(); // at 0x6C
    // Before the next pitch
    virtual void EnterNext(); // at 0x70
    virtual void CalcNext(); // at 0x74
    // The match is over
    virtual void EnterEnd(); // at 0x78
    virtual void CalcEnd(); // at 0x7C
    virtual void EnterNextBatter(); // at 0x80
    virtual void CalcNextBatter(); // at 0x84

    BOOL IsEnd() const;

private:
    typedef RPUtlSequenceState<RPBsbJudgeSequence> State;

    State mStartState; // at 0x2C
    State mSetupState; // at 0x4C
    State mPitchWaitState; // at 0x6C
    State mPitchState; // at 0x8C
    State mHitState; // at 0xAC
    State mCountState; // at 0xCC
    State mResultState; // at 0xEC
    State mOutState; // at 0x10C
    State mChangeSideState; // at 0x12C
    State mEndPlayState; // at 0x14C
    State mNextState; // at 0x16C
    State mEndState; // at 0x18C
    State mNextBatterState; // at 0x1AC

    // Nested after the states, because the vtables come out in this order

    /**
     * @brief Waits for a moment of the play and starts a sound of the crowd
     */
    class Sound : public RPUtlObject {
    public:
        enum EType {
            cType_Fly,      // The ball flies high through the middle
            cType_Outfield, // The ball reaches the outfield
            cType_Fence,    // The ball hits the fence
            cType_Drop,     // A fielder misses the ball
            cType_Catch,    // A fielder catches the ball after a jump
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

        virtual BOOL VF_0x18(); // at 0x18

        void Start() {
            mStep = 0;
            mTimer = 0.0f;

            if (!IsRegistered()) {
                Insert(0x4000, NULL);
            }
        }

    private:
        int mStep;     // at 0x14
        int mType;     // at 0x18
        f32 mTimer;    // at 0x1C
        int mPosition; // at 0x20, position number of the fielder

    public:
        RPBsbSequenceVs* mpSequence;           // at 0x24
        RPBsbFielderManager* mpFielderManager; // at 0x28
        RPBsbField* mpField;                   // at 0x2C
        RPBsbBall* mpBall;                     // at 0x30
    };

    RPBsbSequenceVs* mpSequence; // at 0x1CC
    int mStep;                   // at 0x1D0, step in the current state
    f32 mTimer;                  // at 0x1D4
    f32 mEndDelay;               // at 0x1D8

public:
    f32 mFrameStep; // at 0x1DC, frames per update

private:
    Sound* mpSounds[Sound::cTypeNum]; // at 0x1E0
};

//! @}

#endif
