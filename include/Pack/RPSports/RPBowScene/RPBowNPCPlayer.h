#ifndef RP_SPORTS_BOW_NPCPLAYER_H
#define RP_SPORTS_BOW_NPCPLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPUtility.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>
#include <Pack/RPSports/RPBowScene/RPBowNpcIdleState.h>

class RPBowNPCMove;

//! @addtogroup rp_bow
//! @{

enum NpcStates {
    NPC_STATE_IDLE = 0,                   // Idle state
    NPC_STATE_WALK_TO_APPROACH_AREA = 1,  // Walking to approach area
    NPC_STATE_UNUSED_2 = 2,               // Unused
    NPC_STATE_BOWL = 3,                   // Bowling action
    NPC_STATE_WALK_TO_BALL_RETURN = 4,    // Walking to ball return
    NPC_STATE_WALK_BACK_TO_SEAT = 5,      // Walking back to seat
};

struct NpcActionState {
    // total size: 0x14
    NpcStates npcState;     // offset 0x0, size 0x4
    int stateFrameCounter;  // offset 0x4, size 0x4
    u8 triggerThrow;        // offset 0x8, size 0x1
    u8 triggerTransition;   // offset 0x9, size 0x1
    u8 pad_0x3A[0x2];       // offset 0xA, size 0x2
    s32 field_0x3A;         // offset 0xC, size 0x4
    float targetZPos;       // offset 0x10, size 0x4
};

class RPBowNPCPlayer : public RPBowDebugObject {
public:
    // total size: 0xA8
    virtual ~RPBowNPCPlayer();

    RPSysKokeshi* mpKokeshi[2];            // offset 0x4, size 0x8
    RPGrpModel* mpShadowModel;             // offset 0xC, size 0x4
    nw4r::math::VEC3 pos_0x10;             // offset 0x10, size 0xC
    nw4r::math::VEC3 rot_0x1C;             // offset 0x1C, size 0xC
    float field_0x28;                      // offset 0x28, size 0x4
    u8 pad_0x2C[0x4];                      // offset 0x2C, size 0x4
    NpcActionState actionState;            // offset 0x30, size 0x14
    u8 field_0x44;                         // offset 0x44, size 0x1
    u8 pad_0x45[3];                        // offset 0x45, size 0x3
    RPBowNPCMove* movementState;  // offset 0x48, size 0x4
    int field_0x4C;                        // offset 0x4C, size 0x4, 0 = Walk to approach area, 1 = Idle at approach area, 2 = Bowl, 3 = Watch ball, 4 = Turn around, 5 = Walk to ball return or seat from approach area, 6 = Idle, 7 = Walk to ball return from seat
    bool isHoldingBall;                    // offset 0x50, size 0x1
    u8 flag_51;                            // offset 0x51, size 0x1
    u8 flag_52;                            // offset 0x52, size 0x1
    u8 flag_53;                            // offset 0x53, size 0x1
    int laneIdx;                           // offset 0x54, size 0x4
    int npcIdx;                            // offset 0x58, size 0x4
    NpcIdleState subStruct;                // offset 0x5C, size 0x48
    bool isRightHanded;                    // offset 0xA4, size 0x1
    bool flag_A5;                           // offset 0xA5, size 0x1
    u8 pad_0xA6[0x2];                      // offset 0xA6, size 0x2

    void initNpcInstance(RPSysKokeshi* realKokeshi, RPSysKokeshi* reflectionKokeshi);
    /**
     * @brief Gets one of the Miis (name is a guess)
     *
     * @param kind 0 for the Mii, 1 for its reflection
     */
    RPSysKokeshi* GetKokeshi(int kind) const {
        return mpKokeshi[kind];
    }
    void initNpcContext(int laneIdx, int npcIdx);
    void initNpcBoundingBoxes(void* pShadowModel);
    virtual void Reset();
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    void fn_80334270();
    virtual void SetVisible(bool visible);
    virtual void SetDrawGroup(u8 group);
    virtual void Update();

    /**
     * @brief Starts an animation on both models, unless it already plays
     *
     * @param id Animation index
     * @param blend Blend time in frames (0 starts it without blending)
     * @param isRandom Whether to start at a random frame
     */
    void StartAnm(int id, f32 blend, bool isRandom = false) {
        if (field_0x4C != id) {
            field_0x4C = id;

            f32 frame = 0.0f;
            if (isRandom) {
                frame = RPUtlRandom::getF32() *
                        mpKokeshi[0]->GetBodyModel()->GetModelAnm()->GetNumFrame(
                            RPGrpModelAnm::Anm_Chr, id);
            }

            for (int i = 0; i < 2; i++) {
                if (blend > 0.0f) {
                    mpKokeshi[i]->GetBodyModel()->GetModelAnm()->StartBlend(
                        RPGrpModelAnm::Anm_Chr, id, blend, frame);
                } else {
                    mpKokeshi[i]->GetBodyModel()->GetModelAnm()->Start(
                        RPGrpModelAnm::Anm_Chr, id, frame);
                }
            }
        }
    }
};

//! @}

#endif
