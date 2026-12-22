#ifndef RP_SPORTS_BOX_SCENE_H
#define RP_SPORTS_BOX_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon.h>

//! @addtogroup rp_box
//! @{

/**
 * @brief Sports Pack Boxing scene
 */
class RPBoxScene : public RPSportsBaseScene {
public:
    /**
     * @brief Destructor
     */
    virtual ~RPBoxScene(); // at 0x8

private:
    char unk9C[0x10C - 0x9C];
};

//! @}

#endif
