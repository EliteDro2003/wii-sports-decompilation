#ifndef RP_SPORTS_BSB_SEQUENCE_BASE_H
#define RP_SPORTS_BSB_SEQUENCE_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlBaseSequence.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbBall;
class RPBsbCamera;
class RPBsbConfig;
class RPBsbCtrl;
class RPBsbGameText2D;
class RPBsbJudge;
class RPBsbRemote;
class RPBsbSoundActor;
class RPUtlObject;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.


/**
 * @brief Base class of the game sequences (match and training modes)
 * @details The states are pairs of an enter and a calc function. Derived
 * classes add their own from 0x144.
 */
class RPBsbSequenceBase : public RPUtlBaseSequence {
public:
    typedef RPUtlSequenceState<RPBsbSequenceBase> State;

    enum { cViewNum = 2, cTeamNum = 2 };

public:
    RPBsbSequenceBase();
    virtual ~RPBsbSequenceBase(); // at 0x8

    virtual void Configure(RPBsbConfig* pConfig); // at 0x18
    virtual void LoadResource();                  // at 0x1C
    virtual void Reset();                         // at 0x20
    /**
     * @brief Updates the game
     *
     * @return Whether the game is over
     */
    virtual BOOL Update(f32 step); // at 0x24
    virtual void CalcView();      // at 0x28
    virtual void SysDraw();       // at 0x2C
    virtual void DrawBefore();    // at 0x30
    virtual void DrawOpa();       // at 0x34
    virtual void DrawXlu();       // at 0x38
    virtual void DrawShadow();    // at 0x3C
    virtual void Draw2D();        // at 0x40
    virtual void DrawSubView();   // at 0x44
    virtual void Exit();          // at 0x48

    virtual u32 GetPhysicalScore() { // at 0x4C
        return 0;
    }
    virtual void StoreResult() {}    // at 0x50
    virtual void VF_0x54() {}        // at 0x54
    virtual BOOL VF_0x58() {         // at 0x58
        return FALSE;
    }

    // NOTE: What the six states do is not known yet
    virtual void EnterState0(); // at 0x5C
    virtual void CalcState0();  // at 0x60
    virtual void EnterState1(); // at 0x64
    virtual void CalcState1();  // at 0x68
    virtual void EnterState2(); // at 0x6C
    virtual void CalcState2();  // at 0x70
    virtual void EnterState3(); // at 0x74
    virtual void CalcState3();  // at 0x78
    virtual void EnterState4(); // at 0x7C
    virtual void CalcState4();  // at 0x80
    virtual void EnterState5(); // at 0x84
    virtual void CalcState5();  // at 0x88

    virtual void VF_0x8C(); // at 0x8C
    virtual void VF_0x90(); // at 0x90

    void SetOwner(void* pOwner) {
        mpOwner = pOwner;
    }

protected:
    State mState0;                     // at 0x2C
    State mState1;                     // at 0x4C
    State mState2;                     // at 0x6C
    State mState3;                     // at 0x8C
    State mState4;                     // at 0xAC
    State mState5;                     // at 0xCC
    RPUtlObject* unkEC;                // at 0xEC, size 0x38
    f32 unkF0;                         // at 0xF0
    f32 unkF4;                         // at 0xF4
    f32 unkF8;                         // at 0xF8
    int unkFC;                         // at 0xFC
    RPBsbConfig* mpConfig;             // at 0x100
    RPBsbGameText2D* mpGameText;       // at 0x104
    RPBsbCamera* mpCameras[cViewNum];  // at 0x108
    RPBsbRemote* mpRemotes[cTeamNum];  // at 0x110
    RPBsbJudge* mpJudge;               // at 0x118
    void* unk11C;                      // at 0x11C
    void* unk120;                      // at 0x120
    void* unk124;                      // at 0x124
    RPBsbBall* mpBall;                 // at 0x128
    RPBsbCtrl* mpCtrls[cTeamNum];      // at 0x12C
    RPBsbSoundActor* mpSound;          // at 0x134
    RPUtlObject* mpGuide;              // at 0x138, size 0x34
    RPUtlObject* mpPitchGuide;         // at 0x13C, size 0x20
    void* mpOwner;                     // at 0x140
};

//! @}

#endif
