#ifndef RP_SPORTS_BOW_AUDIENCE_H
#define RP_SPORTS_BOW_AUDIENCE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>
#include <Pack/RPKernel/RPSysKokeshi.h>
#include <nw4r/math.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugObject.h>
#include <Pack/RPSports/RPBowScene/RPBowNpcIdleState.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief Where a spectator is and what it does
 */
struct BackgroundNpcMovement {
    // total size: 0x30
    nw4r::math::VEC3 position;  // offset 0x0, size 0xC
    nw4r::math::VEC3 rotation;  // offset 0xC, size 0xC
    nw4r::math::VEC3 velocity;  // offset 0x18, size 0xC
    int behaviorState;          // offset 0x24, size 0x4, EBehavior
    int stateTimer;             // offset 0x28, size 0x4, frames in this state
    int animationState;         // offset 0x2C, size 0x4, index of the animation
};

/**
 * @brief A Mii that walks up and down behind the lanes
 * @details RPBowObjManager owns four, one for each row. Each has two Miis with
 * their reflections, and picks one of the Miis at random whenever it appears.
 * It walks in from one side, sometimes stands and watches near the middle, and
 * is gone once it has walked out. RPBowSequenceStandard resets them and turns
 * them on and off.
 */
class RPBowAudience : public RPBowDebugObject, public IRPSysHostIOSocket {
public:
    enum EBehavior {
        EBehavior_Away, // Out of view, comes back after a random time
        EBehavior_Walk,
        EBehavior_Idle  // Stands and moves like the waiting players
    };

    // total size: 0x9C
    virtual ~RPBowAudience();  // offset 0x0, size 0x4
    BackgroundNpcMovement mMovement;       // offset 0x8, size 0x30
    // [Mii][0: the Mii, 1: its reflection]
    RPSysKokeshi* mModelGroups[2][2];      // offset 0x38, size 0x10
    int mRow;                              // offset 0x48, size 0x4
    NpcIdleState mIdleState;               // offset 0x4C, size 0x48
    bool isVisible;                        // offset 0x94, size 0x1
    u8 pad_0x95[3];                        // offset 0x95, size 0x3
    s32 mActiveMii;                        // offset 0x98, size 0x4

    void initializeConfig(int row);
    void setModelGroups(int mii, RPSysKokeshi* realKokeshi,
                        RPSysKokeshi* reflectionKokeshi);
    /**
     * @brief Gets one of the Miis (name is a guess)
     *
     * @param group Which of the two Miis
     * @param kind 0 for the Mii, 1 for its reflection
     */
    RPSysKokeshi* GetKokeshi(int group, int kind) const {
        return mModelGroups[group][kind];
    }
    virtual void Reset();
    void reset();
    void updateMovement(nw4r::math::VEC3* pOutPosition, bool* pOutIsPresent);
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();

private:
    inline void setAnimation(int anim);
};

/**
 * @brief Tuning values that all spectators share
 * @details A "chance" is the N of a chance of 1 in N per frame.
 */
struct BackgroundNpcConfig {
    // total size: 0x44
    float rowPosZ[4];                // offset 0x0, size 0x10
    float basePosY;                  // offset 0x10, size 0x4
    float resultPosY;                // offset 0x14, size 0x4
    float reflectionOffsetY;         // offset 0x18, size 0x4
    float minX;                      // offset 0x1C, size 0x4
    float maxX;                      // offset 0x20, size 0x4
    float minWalkSpeed;              // offset 0x24, size 0x4
    float maxWalkSpeed;              // offset 0x28, size 0x4
    u32 awayToWalkChance;            // offset 0x2C, size 0x4
    u32 walkToIdleChance;            // offset 0x30, size 0x4
    u32 idleToWalkChance;            // offset 0x34, size 0x4
    float turnLerpRate;              // offset 0x38, size 0x4
    float idleMaxX;                  // offset 0x3C, size 0x4
    u32 minStateDuration;            // offset 0x40, size 0x4, in frames
};

extern BackgroundNpcConfig gBackgroundNpcParams;

//! @}

#endif
