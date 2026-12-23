#ifndef RP_SPORTS_BOX_LEG_H
#define RP_SPORTS_BOX_LEG_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBoxScene/RPBoxBodyPart.h>

//! @addtogroup rp_box
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses. This header has what RPBoxBoxer needs, the virtual functions that
// it overrides are missing.

/**
 * @brief Leg
 */
class RPBoxLeg : public RPBoxBodyPart {
public:
    RPBoxLeg(RPBoxBoxer* pBoxer, int side);

    /**
     * @brief Sets the blend ratio when the boxer gets up (guess)
     */
    void SetGetUpRatio(f32 ratio);

public:
    char unk148[0x17C - 0x148];
    RPUtlRigidCollider* mpRigid; // at 0x17C
    char unk180[0x190 - 0x180];
    f32 unk190; // at 0x190
    char unk194[0x398 - 0x194];
};

//! @}

#endif
