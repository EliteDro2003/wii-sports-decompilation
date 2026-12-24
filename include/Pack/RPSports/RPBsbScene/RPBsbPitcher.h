#ifndef RP_SPORTS_BSB_PITCHER_H
#define RP_SPORTS_BSB_PITCHER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPBsbScene/RPBsbFielder.h>
#include <Pack/RPUtility/RPUtlBaseSequence.h>

//! @addtogroup rp_bsb
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Pitcher who throws the ball to the batter
 * @details The sequence owns one, or one for each team in a match. A pitch goes
 * through these states:
 * 1. Wait: he stands until RPBsbCtrl calls StartPitch.
 * 2. Pitch: he throws. The ball leaves the hand at a fixed animation frame.
 * 3. Follow: he looks at the ball for mFollowTime, then he waits again.
 *
 * He does not catch or run. In a match a normal fielder has the same position,
 * and RPBsbSequenceVs::ShowPitcher chooses which of the two is visible.
 */
class RPBsbPitcher : public RPBsbFielder {
public:
    RPBsbPitcher();
    virtual ~RPBsbPitcher(); // at 0x8

    virtual void CalcInit(); // at 0x14

    virtual void LoadResource(); // at 0x24
    virtual void Create();       // at 0x28
    virtual void Reset();        // at 0x2C
    virtual void Move(f32 step); // at 0x30
    virtual void CalcFace();     // at 0x34
    virtual void CalcLookPos();  // at 0x3C
    virtual void CalcParts();    // at 0x40

    virtual void StartReady(); // at 0x44
    //! Empty, RPBsbField draws the shadow
    virtual void DrawShadow(); // at 0x48
    virtual bool IsWaiting();  // at 0x4C

    // The pitcher has none of these states, so they return false
    virtual bool HasCaught();       // at 0x50
    virtual bool IsJumping();       // at 0x54
    virtual bool IsDiving();        // at 0x58
    virtual bool IsDropping();      // at 0x5C
    virtual bool IsDropping2();     // at 0x60

    virtual void CalcGloveMtx(f32); // at 0x64
    virtual void CalcHeldBall(f32); // at 0x68

    virtual void EnterWait();   // at 0x6C
    virtual void CalcWait();    // at 0x70
    virtual void EnterPitch();  // at 0x74
    virtual void CalcPitch();   // at 0x78
    virtual void EnterFollow(); // at 0x7C
    virtual void CalcFollow();  // at 0x80

    void StartWait();
    void ResetSweat();
    void StartPitch(bool isSideThrow);

    void SetSweatVisible(bool visible) {
        if (mIsCpuTeam) {
            if (visible) {
                mpSweatEffect->setDisableDraw(false);
            } else {
                mpSweatEffect->setDisableDraw(true);
            }
        }
    }

public:
    RPUtlSequenceState<RPBsbPitcher> mWaitState;   // at 0x414
    RPUtlSequenceState<RPBsbPitcher> mPitchState;  // at 0x434
    RPUtlSequenceState<RPBsbPitcher> mFollowState; // at 0x454
    bool mIsPitching;  // at 0x474, always true, see Move
    bool mIsSideThrow; // at 0x475, throws from the side, not overhand
    f32 unk478;        // at 0x478, set to sPitchTime and never read
    char UNK_0x47C[0x484 - 0x47C];
    bool mIsPitchStarted; // at 0x484, true for one frame, at the start of Pitch
    bool mIsReleased;     // at 0x485, true for one frame, when he lets go
    f32 mStartFrame;      // at 0x488, first frame of the pitch animation
    f32 mFollowTime;      // at 0x48C, length of the Follow state in frames
    RPSysEffect* mpSweatEffect; // at 0x490, only used for a CPU team
    f32 unk494;                 // at 0x494, set to -1 and never read
};

//! @}

#endif
