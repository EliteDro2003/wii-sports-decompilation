#ifndef RP_PARTY_DUC_SCENE_H
#define RP_PARTY_DUC_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem.h>

//! @addtogroup rp_duc
//! @{

/**
 * @brief Party Pack Shooting Range scene
 *
 * Part of Wii Play, not of Wii Sports. Only the declaration exists here, so that
 * RPSysSceneCreator can create the scene in a Party Pack build.
 */
class RPDucScene : public RPSysScene {
    //! Unknown members, which make the class 0x80 bytes large
    char unk44[0x80 - 0x44]; // at 0x44
};

//! @}

#endif
