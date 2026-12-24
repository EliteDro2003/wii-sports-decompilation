#ifndef RP_SPORTS_BOW_SEQUENCE_EDITOR_H
#define RP_SPORTS_BOW_SEQUENCE_EDITOR_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/IRPBowSequence.h>

struct CameraProjection;
class RPBowCamera;
class RPBowCameraData;
class RPBowLane;
class RPBowObjManager;
class RPBowPlayer;

//! @addtogroup rp_bow
//! @{

/**
 * @brief Plays the camera animations of the bowling scene, to check them
 * @details RPBowScene owns it. Only the debug menu starts it. It moves the
 * camera along the animation that RPBowCameraData plays, over the pins of Power
 * Throws, or over the alley if rackSize is 0. It never ends.
 */
class RPBowSequenceEditor : public IRPBowSequence, public IRPSysHostIOSocket {
public:
    virtual ~RPBowSequenceEditor();

    RPBowObjManager* pObjMgr;      // offset 0x8, size 0x4
    RPBowCameraData* pCameraData;  // offset 0xC, size 0x4
    CameraProjection* pProjection; // offset 0x10, size 0x4
    RPBowCamera* pCamera;          // offset 0x14, size 0x4
    RPBowPlayer* pPlayer;          // offset 0x18, size 0x4
    RPBowLane* pLane;              // offset 0x1C, the lane of Power Throws
    //! Rows of pins to draw, less 3. With 0 the alley shows instead. Only Init
    //! sets it, to 1
    int rackSize; // offset 0x20, size 0x4

    void Init(RPBowObjManager* pObjMgr, RPBowCameraData* pCameraData,
              RPBowCamera* pCamera, CameraProjection* pProjection,
              RPBowPlayer* pPlayer, RPBowLane* pLane);
    virtual void StartGame(int playerNum, u8 debugStop, u8* pIsRightHanded,
                           u8 allStrike, int stage, int limit,
                           bool training);
    virtual BOOL Update();
    virtual void DebugAction(u32 state, int action);
    virtual void EndGame();
};

//! @}

#endif
