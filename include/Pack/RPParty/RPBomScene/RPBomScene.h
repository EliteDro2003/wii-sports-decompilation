#ifndef RP_PARTY_BOM_SCENE_H
#define RP_PARTY_BOM_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem.h>

//! @addtogroup rp_bom
//! @{

/**
 * @brief Party Pack Pose Mii scene
 *
 * Part of Wii Play, not of Wii Sports. Only the declaration exists here, so
 * that RPSysSceneCreator can create the scene in a Party Pack build.
 */
class RPBomScene : public RPSysScene {
    //! Unknown members, which make the class 0x8C bytes large
    char unk44[0x8C - 0x44]; // at 0x44
};

//! @}

#endif
