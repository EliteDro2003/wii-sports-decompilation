#ifndef RP_SPORTS_BOX_CTRL_CPU_H
#define RP_SPORTS_BOX_CTRL_CPU_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxMittPattern.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_3.h>

#include <nw4r/math.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxCtrl;
struct RPBoxArmInput;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Decides what a CPU boxer or the trainer does
 */
class RPBoxCtrlCpu {
public:
    enum EUnk10 {};
    enum EUnk30 {};

public:
    RPBoxCtrl* mpCtrl;               // at 0x0
    RPBoxArmInput* mpInputs;         // at 0x4
    RPBoxArmInput* mpLastInputs;     // at 0x8
    RPBoxMittPattern* mpMittPattern; // at 0xC, only for the trainer
    RPBoxStateMgr<EUnk10> unk10;     // at 0x10
    RPBoxStateMgr<EUnk30> unk30;     // at 0x30
    RP_DEBUG_STUB_3 unk50;           // at 0x50
    char unk64[0x7C - 0x64];
    f32 unk7C;                       // at 0x7C
    f32 unk80;                       // at 0x80
    f32 unk84;                       // at 0x84
    s16 mBoxId;                      // at 0x88, number of the CPU character
    f32 unk8C;                       // at 0x8C, from the Mii manager
    char unk90[0x148 - 0x90];

public:
    RPBoxCtrlCpu(RPBoxCtrl* pCtrl);
    virtual ~RPBoxCtrlCpu() {} // at 0x8

    void Reset();
    /**
     * @brief Resets what changes between rounds (guess)
     */
    void Restart();
    void Calc();

    void StartMitt();
    void FinishMitt();
    void CalcMitt();
};

//! @}

#endif
