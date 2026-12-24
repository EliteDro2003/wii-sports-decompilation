#ifndef RP_SPORTS_BOW_NPCMANAGER_H
#define RP_SPORTS_BOW_NPCMANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

class RPBowLaneManager;
class RPBowNPC;
class RPBowObjManager;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The players on the six lanes beside the player's lane
 * @details RPBowScene owns it, and RPBowSequenceStandard updates it. Now and
 * then it lets the next player of a lane take a turn.
 */
class RPBowNPCManager : public IRPSysHostIOSocket {
public:
    // total size: 0x24

    //! Number of lanes. Lane i is lane i + 1 of RPBowLaneManager. The first
    //! ones are the nearest, and they are on the left and right side in turn.
    static const int LANE_NUM = 6;

    RPBowNPC* mpLanes[LANE_NUM]; // offset 0x4, size 0x18
    int field_0x1C;              // offset 0x1C, size 0x4 (not used)
    //! Whether debugPrintStates prints anything. Nothing sets it.
    u8 mIsDebugPrint;            // offset 0x20, size 0x1

    void initialize();
    void linkNpcLanes(RPBowLaneManager* pLaneManager,
                      RPBowObjManager* pObjManager);
    void setResultSfxDisabled(u8 disabled);
    void updateNpcs();
    void debugPrintStates();
};

//! @}

#endif
