#ifndef RP_SPORTS_BSB_SCENE_H
#define RP_SPORTS_BSB_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon.h>

//! @addtogroup rp_bsb
//! @{

/**
 * @brief Sports Pack Baseball scene
 */
class RPBsbScene : public RPSportsBaseScene {
public:
    /**
     * @brief Destructor
     */
    virtual ~RPBsbScene(); // at 0x8

private:
    char unk9C[0xA8 - 0x9C];
};

//! @}

#endif
