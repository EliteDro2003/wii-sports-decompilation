#ifndef RP_SPORTS_BOW_NPCMANAGER_H
#define RP_SPORTS_BOW_NPCMANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

class RPBowLaneManager;
class RPBowNPC;
class RPBowObjManager;

//! @addtogroup rp_bow
//! @{

class RPBowNPCManager : public IRPSysHostIOSocket {
public:
    // total size: 0x24
    virtual ~RPBowNPCManager();
    RPBowNPC* mpManagers[6];  // offset 0x4, size 0x18
    int field_0x1C;                  // offset 0x1C, size 0x4
    u8 mIsEnabled;                   // offset 0x20, size 0x1

    void initialize();
    void linkNpcLanes(RPBowLaneManager* laneManager, RPBowObjManager* sceneObjectManager);
    void setNpcStateFlags(u8 flag);
    void updateNpcs();
    void debugPrintStates();
};

//! @}

#endif
