#ifndef RP_SPORTS_BOX_CTRL_H
#define RP_SPORTS_BOX_CTRL_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxTraining.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPBoxAccAnalyzer;
class RPBoxBoxer;
class RPBoxCtrlCpu;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Turns the controllers or the CPU into moves for a boxer
 */
class RPBoxCtrl : public RPBoxTraining {
public:
    RPBoxCtrl(RPBoxBoxer* pBoxer);
    // Implicit destructor, at 0x8

    virtual void Start();    // at 0xC
    virtual void Finish();   // at 0x10
    virtual BOOL IsFinish(); // at 0x14

    void Reset();

    /**
     * @brief Gets the controller of the player
     * @return Channel, or -1 for the CPU
     */
    s8 GetChannel();
    /**
     * @brief Gets the player that controls the boxer
     * @return Player, or -1 for the CPU
     */
    int GetPlayer();

public:
    RPBoxBoxer* mpBoxer;           // at 0x10
    int unk14;                     // at 0x14
    RPBoxAccAnalyzer* mpAccAnalyzers[2]; // at 0x18
    char unk20[0xB0 - 0x20];
    RPBoxCtrlCpu* mpCtrlCpu;       // at 0xB0
    char unkB4[0xBC - 0xB4];
};

//! @}

#endif
