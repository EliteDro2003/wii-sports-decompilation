#ifndef RP_SPORTS_TNS_SCENE_H
#define RP_SPORTS_TNS_SCENE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPSportsCommon.h>

//! @addtogroup rp_tns
//! @{

/**
 * @brief Sports Pack Tennis scene
 */
class RPTnsScene : public RPSportsBaseScene {
public:
    /**
     * @brief Destructor
     */
    virtual ~RPTnsScene(); // at 0x8

private:
    char unk9C[0xA0 - 0x9C];
};

//! @}

#endif
