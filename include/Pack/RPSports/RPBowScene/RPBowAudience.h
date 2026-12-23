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

struct BackgroundNpcMovement {
    // total size: 0x30
    nw4r::math::VEC3 position;  // offset 0x0, size 0xC
    nw4r::math::VEC3 rotation;  // offset 0xC, size 0xC
    nw4r::math::VEC3 velocity;  // offset 0x18, size 0xC
    int behaviorState;          // offset 0x24, size 0x4
    int stateTimer;             // offset 0x28, size 0x4
    int animationState;         // offset 0x2C, size 0x4
};

class RPBowAudience : public RPBowDebugObject, public IRPSysHostIOSocket {
public:
    // total size: 0x9C
    virtual ~RPBowAudience();  // offset 0x0, size 0x4
    BackgroundNpcMovement mMovement;       // offset 0x8, size 0x30
    RPSysKokeshi* mModelGroups[2][2];      // offset 0x38, size 0x10
    int mConfigIndex;                      // offset 0x48, size 0x4
    NpcIdleState mIdleState;               // offset 0x4C, size 0x48
    bool isVisible;                        // offset 0x94, size 0x1
    u8 pad_0x95[3];                        // offset 0x95, size 0x3
    s32 mModelGroupSet;                    // offset 0x98, size 0x4

    void initializeConfig(int index);
    void setModelGroups(int managerIndex, RPSysKokeshi* realKokeshi, RPSysKokeshi* reflectionKokeshi);
    /**
     * @brief Gets one of the Miis (name is a guess)
     *
     * @param group Index of the pair
     * @param kind 0 for the Mii, 1 for its reflection
     */
    RPSysKokeshi* GetKokeshi(int group, int kind) const {
        return mModelGroups[group][kind];
    }
    virtual void Reset();
    void reset();
    void updateMovement(nw4r::math::VEC3* outPosition, bool* outStateFlag);
    virtual void Draw(nw4r::math::MTX34* pViewMtx);
    virtual void Update();

private:
    inline void setAnimation(int anim);
};

struct BackgroundNpcConfig {
    // total size: 0x44
    float laneZPositions[4];         // offset 0x0, size 0x10
    float basePosY;                  // offset 0x10, size 0x4
    float seatedPosY;                // offset 0x14, size 0x4
    float mirroredModelZOffset;      // offset 0x18, size 0x4
    float patrolMinX;                // offset 0x1C, size 0x4
    float patrolMaxX;                // offset 0x20, size 0x4
    float minWalkSpeed;              // offset 0x24, size 0x4
    float maxWalkSpeed;              // offset 0x28, size 0x4
    u32 dormantToPatrolChanceDenom;  // offset 0x2C, size 0x4
    u32 patrolToIdleChanceDenom;     // offset 0x30, size 0x4
    u32 idleToPatrolChanceDenom;     // offset 0x34, size 0x4
    float turnLerpRate;              // offset 0x38, size 0x4
    float idleCenterZoneX;           // offset 0x3C, size 0x4
    u32 minStateDuration;            // offset 0x40, size 0x4
};

extern BackgroundNpcConfig gBackgroundNpcParams;

//! @}

#endif
