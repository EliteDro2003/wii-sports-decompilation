#ifndef RP_PARTY_PNP_SCENE_H
#define RP_PARTY_PNP_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem.h>

//! @addtogroup rp_pnp
//! @{

/**
 * @brief Party Pack Table Tennis scene
 *
 * Part of Wii Play, not of Wii Sports. Only the declaration exists here, so that
 * RPSysSceneCreator can create the scene in a Party Pack build.
 */
class RPPnpScene : public RPSysScene {
    //! Unknown members, which make the class 0x4C bytes large
    char unk44[0x4C - 0x44]; // at 0x44
};

//! @}

#endif
