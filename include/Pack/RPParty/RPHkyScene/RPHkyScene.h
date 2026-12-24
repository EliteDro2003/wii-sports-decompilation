#ifndef RP_PARTY_HKY_SCENE_H
#define RP_PARTY_HKY_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem.h>

//! @addtogroup rp_hky
//! @{

/**
 * @brief Party Pack Laser Hockey scene
 *
 * Part of Wii Play, not of Wii Sports. Only the declaration exists here, so
 * that RPSysSceneCreator can create the scene in a Party Pack build.
 */
class RPHkyScene : public RPSysScene {
    //! Unknown members, which make the class 0x4C bytes large
    char unk44[0x4C - 0x44]; // at 0x44
};

//! @}

#endif
