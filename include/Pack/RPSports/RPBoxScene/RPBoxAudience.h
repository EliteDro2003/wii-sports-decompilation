#ifndef RP_SPORTS_BOX_AUDIENCE_H
#define RP_SPORTS_BOX_AUDIENCE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>
#include <Pack/RPSports/RPBoxScene/RPBoxStateMgr.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Spectators around the ring
 */
class RPBoxAudience : public RP_DEBUG_STUB_6 {
public:
    RPBoxAudience();
    // Implicit destructor, at 0x8

    virtual void VF_0xC();  // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void VF_0x18(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24

    /**
     * @brief Draws into the textures of the audience
     */
    void UserDraw();
    /**
     * @brief Draws the spectators when the scene has no match
     */
    void UserDrawDemo();

public:
    int unk10[(0x2CC - 0x10) / 4];
    RPBoxStateMgr<int> mStateMgr; // at 0x2CC
};

//! @}

#endif
