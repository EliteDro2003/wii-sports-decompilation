#ifndef RP_SPORTS_BSB_FIELDER_H
#define RP_SPORTS_BSB_FIELDER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBsbScene/RPBsbAvatar.h>

//! @addtogroup rp_bsb
//! @{

// Forward declarations
class RPBsbFielderManager;
class RPSysKokeshiGenInfo;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Fielder. The pitcher is a fielder too.
 */
class RPBsbFielder : public RPBsbAvatar {
public:
    RPBsbFielder();
    virtual ~RPBsbFielder(); // at 0x8

    // The functions from 0x44 on ask or change the state of the fielder
    virtual void VF_0x44(); // at 0x44
    virtual void VF_0x48(); // at 0x48

    void CreateKokeshi(const RPSysKokeshiGenInfo& rInfo);

    // TODO: The overrides, states and other members are not known yet.

public:
    char UNK_0x155[0x234 - 0x155];
    RPBsbFielderManager* mpManager; // at 0x234
    char UNK_0x238[0x414 - 0x238];
};

//! @}

#endif
