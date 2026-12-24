#ifndef RP_SPORTS_BOW_SEQUENCE_CHALLENGE_H
#define RP_SPORTS_BOW_SEQUENCE_CHALLENGE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/IRPBowSequence.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>

struct RPBowLaneStatusView;
struct RPBowObstacleMgr;
struct RPBowSequenceAim;
class RPBowSequenceActor;
struct RPBowSequenceControllers;
struct RPBowSequenceUi;
class RPBowCamera;
class RPBowLaneChallenge;
class RPBowObjManager;
class RPBowPlayer;
class RPSportsBaseScene;

//! @addtogroup rp_bow
//! @{

/**
 * @brief Saved pin and obstacle poses for one lane
 */
struct RPBowLaneSnapshot {
    nw4r::math::MTX34 pinMtx[10];           // at 0x0
    PhysicsBody pinBodies[10];              // at 0x1E0
    u8 _BB8[0x30];
    s32 pinCount;                           // at 0xBE8
    nw4r::math::MTX34 obstacleMtx[16];      // at 0xBEC
    f32 obstacleScale[16];                  // at 0xEEC
    s32 obstacleCount;                      // at 0xF2C
};

/**
 * @brief The Spin Control game flow
 */
class RPBowSequenceChallenge : public IRPBowSequence {
public:
    virtual void StartGame(int playerNum, u8 debugStop, u8* pPositions,
                           u8 allStrike, int stage, int limit,
                           bool training);              // at 0x8
    virtual BOOL Update();                              // at 0xC
    virtual void DebugAction(u32 state, int action);    // at 0x10
    virtual void EndGame();                             // at 0x14

    RPBowSequenceUi* pUi;              // at 0x4
    RPBowObjManager* pObjMgr;          // at 0x8
    RPBowPlayer* pHolder;         // at 0xC
    RPBowCamera* pCamTransform; // at 0x10
    RPBowLaneStatusView* pStatus;      // at 0x14
    RPBowSequenceAim* pModeOwner;         // at 0x18
    RPBowLaneChallenge* pLane;       // at 0x1C
    void* pModeHolder;                 // at 0x20
    RPBowObstacleMgr* pObstacleMgr;    // at 0x24
    RPBowSequenceControllers* pControllers; // at 0x28
    RPSportsBaseScene* pModeVal;       // at 0x2C
    RPBowLaneSnapshot snapshots[30];   // at 0x30
    RPBowSequenceActor* pActor;        // at 0x1C7D0
    s32 mode;      // at 0x1C7D4
    s32 step;      // at 0x1C7D8
    u8 option;     // at 0x1C7DC
    u8 _1C7DD[0x3];
    u8* pPositions; // at 0x1C7E0
    u8 started;    // at 0x1C7E4
    u8 _1C7E5[0x3];
    f32 angle;     // at 0x1C7E8
    bool special;  // at 0x1C7EC
    u8 flag1C7ED;  // at 0x1C7ED
    u8 keepPose;   // at 0x1C7EE
    u8 _1C7EF;
    f32 value1C7F0; // at 0x1C7F0
    f32 value1C7F4; // at 0x1C7F4
    s32 value1C7F8; // at 0x1C7F8
    u8 restart;    // at 0x1C7FC
    u8 _1C7FD[0x3];
    s32 idleCount; // at 0x1C800
    int skipCount; // at 0x1C804
    u8 wasBlocked; // at 0x1C808
    u8 streamStopped; // at 0x1C809

    void ChangeMode(int next) {
        mode = next;
        step = -1;
    }
    // total size: 0x1C80C
};

//! @}

#endif
