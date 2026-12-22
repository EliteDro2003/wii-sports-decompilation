#ifndef RP_SPORTS_TNS_AVATAR_H
#define RP_SPORTS_TNS_AVATAR_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsAvatarBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsFrameCtrl.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPSysKokeshi;
class RPSysKokeshiGenInfo;
class RPTnsPlayerData;
class RPUtlModel;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Body of a player, built from a Mii
 */
class RPTnsAvatar : public RPTnsAvatarBase {
public:
    RPTnsAvatar(const RPSysKokeshiGenInfo* pInfo, RPTnsPlayerData* pData);
    virtual ~RPTnsAvatar(); // at 0x8

    virtual void Reset();           // at 0xC
    virtual void Calc();            // at 0x18
    virtual void Entry();           // at 0x1C
    virtual void VF_0x20();         // at 0x20
    virtual void OnSwing(int type); // at 0x24
    virtual void OnSetPlayer();     // at 0x28

private:
    RPSysKokeshi* mpKokeshi; // at 0x48
    RPUtlModel* unk4C;       // at 0x4C
    RPUtlModel* unk50;       // at 0x50
    RPUtlModel* unk54;       // at 0x54
    char unk58[0xAC - 0x58];
    RPTnsPlayerData* mpData; // at 0xAC
    char unkB0[0x164 - 0xB0]; // from 0xD4: four 0x24 blocks, each with a
                              // RPTnsFrameCtrl at 0xC
};

//! @}

#endif
