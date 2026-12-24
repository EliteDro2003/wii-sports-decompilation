#ifndef RP_SPORTS_BOW_NPCPLAYER_H
#define RP_SPORTS_BOW_NPCPLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPUtility.h>
#include <Pack/RPSports/RPBowScene/RPBowSceneObject.h>
#include <Pack/RPSports/RPBowScene/RPBowNpcIdleState.h>

class RPBowNPCMove;

//! @addtogroup rp_bow
//! @{

enum NpcStates {
    NPC_STATE_IDLE = 0,                   // Waits at the seats
    NPC_STATE_WALK_TO_APPROACH_AREA = 1,  // Gets a ball, then goes to the lane
    NPC_STATE_UNUSED_2 = 2,
    NPC_STATE_BOWL = 3,
    NPC_STATE_WALK_TO_BALL_RETURN = 4,    // Gets a ball for the second throw
    NPC_STATE_WALK_BACK_TO_SEAT = 5,
};

/**
 * @brief The body animations of an NPC, as RPBowObjManager registers them
 */
enum NpcAnimations {
    NPC_ANM_NONE = -1,
    NPC_ANM_WALK = 0,         // With a ball
    NPC_ANM_WAIT = 1,         // Ready to throw, with a ball
    NPC_ANM_THROW = 2,
    NPC_ANM_WATCH = 3,        // After the throw
    NPC_ANM_TURN = 4,         // U-turn
    NPC_ANM_RETURN = 5,       // First steps after the turn
    NPC_ANM_IDLE = 6,
    NPC_ANM_WALK_NO_BALL = 7,
    NPC_ANM_HAPPY = 8,
};

/**
 * @brief The state of an NPC, and its signals to RPBowNPC
 */
struct NpcActionState {
    // total size: 0x14
    NpcStates npcState;     // offset 0x0, size 0x4
    int stateFrameCounter;  // offset 0x4, size 0x4, -1 starts a new state
    u8 triggerThrow;        // offset 0x8, size 0x1, RPBowNPC clears it
    u8 triggerTransition;   // offset 0x9, size 0x1, the state has finished
    u8 pad_0xA[0x2];        // offset 0xA, size 0x2
    s32 throwFrame;         // offset 0xC, size 0x4, when it lets go of the ball
    float targetZPos;       // offset 0x10, size 0x4, of the ball it takes
};

/**
 * @brief One of the bowlers on the other lanes
 * @details RPBowObjManager makes 18: three for each of the six lanes. They take
 * turns, which RPBowNPC controls: it sets the state and waits for
 * triggerTransition and triggerThrow. RPBowNPCMove has the paths. Draw runs the
 * state, and draws the Mii, its reflection and its shadow.
 */
class RPBowNPCPlayer : public RPBowSceneObject {
public:
    // total size: 0xA8
    virtual ~RPBowNPCPlayer();

    RPSysKokeshi* mpKokeshi[2];            // offset 0x4, size 0x8
    RPGrpModel* mpShadowModel;             // offset 0xC, size 0x4
    nw4r::math::VEC3 pos;                  // offset 0x10, size 0xC
    nw4r::math::VEC3 rot;                  // offset 0x1C, size 0xC, in degrees
    float field_0x28;                      // offset 0x28, size 0x4, 0, not read
    u8 pad_0x2C[0x4];                      // offset 0x2C, size 0x4
    NpcActionState actionState;            // offset 0x30, size 0x14
    u8 isActive;                           // offset 0x44, size 0x1
    u8 pad_0x45[3];                        // offset 0x45, size 0x3
    RPBowNPCMove* pMove;                   // offset 0x48, size 0x4
    int currentAnm;                        // offset 0x4C, size 0x4, NPC_ANM_
    bool isHoldingBall;                    // offset 0x50, size 0x1
    u8 flag_51;                            // offset 0x51, size 0x1, not read
    u8 pad_0x52[0x2];                      // offset 0x52, size 0x2
    int laneIdx;                           // offset 0x54, size 0x4
    int npcIdx;                            // offset 0x58, size 0x4
    NpcIdleState idleState;                // offset 0x5C, size 0x48
    bool isRightHanded;                    // offset 0xA4, size 0x1
    bool isHappy;                          // offset 0xA5, size 0x1, after a
                                           // strike or a spare
    u8 pad_0xA6[0x2];                      // offset 0xA6, size 0x2

    void initNpcInstance(RPSysKokeshi* realKokeshi,
                         RPSysKokeshi* reflectionKokeshi);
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
    void Activate();
    virtual void SetVisible(bool visible);
    virtual void SetDrawGroup(u8 group);
    virtual void Update();

    /**
     * @brief Starts an animation on both models, unless it already plays
     *
     * @param id Animation (NpcAnimations)
     * @param blend Blend time in frames (0 starts it without blending)
     * @param isRandom Whether to start at a random frame
     */
    void StartAnm(int id, f32 blend, bool isRandom = false) {
        if (currentAnm != id) {
            currentAnm = id;

            f32 frame = 0.0f;
            if (isRandom) {
                frame = RPUtlRandom::getF32() *
                        mpKokeshi[0]
                            ->GetBodyModel()
                            ->GetModelAnm()
                            ->GetNumFrame(RPGrpModelAnm::Anm_Chr, id);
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
