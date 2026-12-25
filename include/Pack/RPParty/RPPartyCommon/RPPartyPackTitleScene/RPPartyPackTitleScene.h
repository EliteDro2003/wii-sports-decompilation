#ifndef RP_PARTY_COMMON_PACK_TITLE_SCENE_H
#define RP_PARTY_COMMON_PACK_TITLE_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility.h>

//! @addtogroup rp_party
//! @{

/**
 * @brief Party Pack title screen scene
 *
 * Part of Wii Play, not of Wii Sports. Only the declaration exists here, so
 * that RPSysSceneCreator can create the scene in a Party Pack build.
 */
class RPPartyPackTitleScene : public RPUtlLoadSaveDataScene {
public:
    virtual void UserDraw();  // at 0x5C
    virtual void CalcReady(); // at 0xB4, updates state 4 of the base class

private:
    //! Unknown members, which make the class 0x68 bytes large
    char unk54[0x68 - 0x54]; // at 0x54
};

//! @}

#endif
