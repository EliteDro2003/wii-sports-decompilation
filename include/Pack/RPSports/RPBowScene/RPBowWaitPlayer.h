#ifndef RP_SPORTS_BOW_WAIT_PLAYER_H
#define RP_SPORTS_BOW_WAIT_PLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>
#include <Pack/RPSports/RPBowScene/RPBowNpcIdleState.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief The Mii of a player who waits behind the lane for the next turn
 * @details RPBowObjManager owns one for each of the four players. Places
 * without a player have another Mii. While the camera looks away from the
 * pins, RPBowSequenceStandard shows them all except the current player, who has
 * another Mii on the lane (RPBowPlayer).
 *
 * RPBowIdleAnm lets them turn around and jump while they wait.
 */
class RPBowWaitPlayer : public RPBowDebugObject, public IRPSysHostIOSocket {
public:
    // total size: 0x78
    virtual ~RPBowWaitPlayer();  // offset 0x0, size 0x4
    RPSysKokeshi* mKokeshis[2];     // offset 0x8, size 0x8 (Mii, reflection)
    u32 index;                      // offset 0x10, size 0x4, player number
    nw4r::math::VEC3 pos;           // offset 0x14, size 0xC
    nw4r::math::VEC3 rot;           // offset 0x20, size 0xC, in degrees
    u8 isVisible;                   // offset 0x2C, size 0x1
    u8 pad_0x2D[0x3];               // offset 0x2D, size 0x3
    NpcIdleState npcIdleState;      // offset 0x30, size 0x48

    void Init(RPSysKokeshi* realKokeshi, RPSysKokeshi* reflectionKokeshi,
              int index);
    /**
     * @brief Gets one of the Miis (name is a guess)
     *
     * @param kind 0 for the Mii, 1 for its reflection
     */
    RPSysKokeshi* GetKokeshi(int kind) const {
        return mKokeshis[kind];
    }
    virtual void Reset();
    void ResetIdle();
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();
};

//! @}

#endif
