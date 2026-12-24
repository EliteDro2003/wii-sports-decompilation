#ifndef RP_SPORTS_BOW_SEQUENCE_NAGITAOSHI_H
#define RP_SPORTS_BOW_SEQUENCE_NAGITAOSHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/IRPBowSequence.h>

struct RPBowSequenceAim;
class RPBowSequenceActor;
struct RPBowSequenceControllers;
struct RPBowSequenceUi;
class RPBowCamera;
class RPBowLaneNagitaoshi;
class RPBowObjManager;
class RPBowPlayer;
class RPBowStageScore;
class RPSportsBaseScene;

//! @addtogroup rp_bow
//! @{

/**
 * @brief The Power Throws game flow
 */
class RPBowSequenceNagitaoshi : public IRPBowSequence {
public:
    virtual void StartGame(int playerNum, u8 debugStop, u8* pPositions,
                           u8 allStrike, int stage, int limit,
                           bool training);              // at 0x8
    virtual BOOL Update();                              // at 0xC
    virtual void DebugAction(u32 state, int action);    // at 0x10
    virtual void EndGame();                             // at 0x14

    RPBowSequenceUi* pUi;                    // at 0x4
    RPBowObjManager* pObjMgr;                // at 0x8
    RPBowPlayer* pPlayer;                    // at 0xC
    RPBowCamera* pCamera;                    // at 0x10
    RPBowStageScore* pScore;                 // at 0x14
    RPBowSequenceAim* pAim;                  // at 0x18
    RPBowLaneNagitaoshi* pLane;              // at 0x1C
    void* pSwing;                            // at 0x20
    RPBowSequenceControllers* pControllers;  // at 0x24
    RPSportsBaseScene* pScene;               // at 0x28
    RPBowSequenceActor* pActor;              // at 0x2C
    u8 streamStopped;                        // at 0x30
    int mode;                                // at 0x34
    int timer;                               // at 0x38
    u8 field_0x3C;                           // at 0x3C
    u8* pPositions;                          // at 0x40
    int field_0x44;                          // at 0x44
    int field_0x48;                          // at 0x48
    int field_0x4C;                          // at 0x4C
    u8 started;                              // at 0x50
    bool field_0x51;                         // at 0x51
    u8 isNormalGame;                         // at 0x52
    f32 aimPosition;                         // at 0x54
    f32 aimRotation;                         // at 0x58
    int idleCount;                           // at 0x5C
    bool field_0x60;                         // at 0x60
    bool field_0x61;                         // at 0x61
    int skipCount;                           // at 0x64
    int endCount;                            // at 0x68

    void ChangeMode(int next) {
        mode = next;
        timer = -1;
    }
    // total size: 0x6C
};

//! @}

#endif
