#ifndef RP_PARTY_COMMON_PACK_TITLE_SCENE_H
#define RP_PARTY_COMMON_PACK_TITLE_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility.h>

//! @addtogroup rp_party
//! @{

/**
 * @brief Party Pack title screen scene
 */
class RPPartyPackTitleScene : public RPUtlLoadSaveDataScene {
public:
    virtual void UserDraw(); // at 0x5C
    virtual void VF_0xB4(); // at 0xB4

private:
    char unk54[0x68 - 0x54];
};

//! @}

#endif
