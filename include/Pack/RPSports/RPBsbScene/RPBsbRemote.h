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
 * @brief Wii Remote of one side
 */
class RPBsbRemote {
public:
    RPBsbRemote();
    virtual ~RPBsbRemote(); // at 0x8

    void Reset();
    void Calc();

    u32 GetHold();
    u32 GetTrigger();

    /**
     * @brief Gets the acceleration of a sample
     *
     * @param age How many samples ago (0 = newest)
     */
    RPUtlVec3 GetAcc(int age);

    /**
     * @brief Rumbles at full power
     *
     * @param frame Length in frames
     */
    void StartRumble(int frame);

public:
    int mChannel;                   // at 0x4
    RPBsbAccAnalyzer* mpAccAnalyzer; // at 0x8
    int mReadLength;                // at 0xC, samples read this frame
};

//! @}

#endif
