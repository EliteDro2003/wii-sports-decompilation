#ifndef RP_SPORTS_BSB_REMOTE_H
#define RP_SPORTS_BSB_REMOTE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlVec.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbAccAnalyzer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Wii Remote of one team
 * @details RPBsbSequenceManager creates one for each team and updates them.
 * RPBsbPlayerCtrl reads the buttons and the motion from it.
 */
class RPBsbRemote {
public:
    RPBsbRemote();
    virtual ~RPBsbRemote(); // at 0x8

    void Reset();
    void Calc();

    u32 GetHold();
    u32 GetTrigger();

    RPUtlVec3 GetAcc(int age);

    void StartRumble(int frame);

public:
    int mChannel;                    // at 0x4, controller of the player
    RPBsbAccAnalyzer* mpAccAnalyzer; // at 0x8, records the motion
    int mReadLength;                 // at 0xC, samples read in this frame
};

//! @}

#endif
