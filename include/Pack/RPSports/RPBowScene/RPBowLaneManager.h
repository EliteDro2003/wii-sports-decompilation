#ifndef RP_SPORTS_BOW_LANE_MANAGER_H
#define RP_SPORTS_BOW_LANE_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

struct CameraProjection;
class RPBowCamera;
class RPBowLane;
class RPBowObjManager;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The seven lanes of the normal game
 * @details RPBowScene owns it, and creates it only when the game is not a
 * training. Lane 0 is the lane of the players. The other six are the side
 * lanes, on which RPBowNPCManager lets automatic players bowl.
 *
 * A lane (RPBowLane) holds only the physics. This class copies the poses of the
 * pins and balls to the models, which belong to RPBowObjManager.
 */
class RPBowLaneManager : public IRPSysHostIOSocket {
public:
    // total size: 0x24

    //! Number of lanes
    static const int LANE_NUM = 7;

    //! Lanes. Lane 0 is the lane of the players
    RPBowLane* pLanes[LANE_NUM];  // offset 0x4, size 0x1C
    //! The collision meshes are loaded
    u8 isInitialized;             // offset 0x20, size 0x1
    //! Lane 0 is not updated. Only ever cleared
    u8 isPlayerLaneStopped;       // offset 0x21, size 0x1
    u8 pad_22[0x2];               // offset 0x22, size 0x2

    void createLanes(RPBowObjManager* pObjectManager);
    void resetLanes();
    void loadCollision(void* pFieldCol, void* pField91Col);
    void resetLanePinsAndAnimations();
    void setRemoteFlag(int value);
    void updateLanes();
    void debugDrawLanes();
    void updatePinModels(RPBowCamera* pCamera, CameraProjection* pProjection,
                         RPBowObjManager* pObjectManager, bool isPlayerCamera);
    void updateBallsMdl(RPBowObjManager* pObjectManager);
};

//! @}

#endif
