#ifndef RP_SPORTS_BOW_NPC_IDLE_STATE_H
#define RP_SPORTS_BOW_NPC_IDLE_STATE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>
#include <nw4r/math.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief What RPBowIdleAnm works out for one idle character
 * @details The owner turns its model toward targetRotation and adds pos to its
 * place.
 */
struct NpcIdleStateSub {
    // total size: 0x3C
    int idleState;           // offset 0x0, size 0x4, see RPBowIdleAnm.cpp
    int frameCounter;        // offset 0x4, size 0x4, frames in this state
    int lastActionCount;     // offset 0x8, size 0x4, of the last action it saw
    float targetRotation;    // offset 0xC, size 0x4, in degrees
    float rotationSpeed;     // offset 0x10, size 0x4, part of the way per frame
    nw4r::math::VEC3 pos;    // offset 0x14, size 0xC, only y is used, for jumps
    s32 bouncesRemaining;    // offset 0x20, size 0x4
    float bounceVelocity;    // offset 0x24, size 0x4
    s32 lookFramesLeft;      // offset 0x28, size 0x4
    u8 isLookRequested;      // offset 0x2C, size 0x1, the owner sets it
    u8 pad_0x2D[3];          // offset 0x2D, size 0x3
    float jumpVelocity;      // offset 0x30, size 0x4
    float spinProgress;      // offset 0x34, size 0x4, from 0 to 1
    u8 isSpinReversed;       // offset 0x38, size 0x1
    u8 pad_0x39[3];          // offset 0x39, size 0x3
};

/**
 * @brief The idle behavior of a Mii that waits: it turns around, looks around
 * and jumps
 * @details The NPC bowlers, the spectators and the waiting players each have
 * one. RPBowIdleAnmReset starts it, and RPBowIdleAnmUpdate runs one frame.
 */
struct NpcIdleState : public IRPSysHostIOSocket {
    // total size: 0x48
    int group;            // offset 0x4, size 0x4, stored but not read
    int index;            // offset 0x8, size 0x4, stored but not read
    NpcIdleStateSub sub;  // offset 0xC, size 0x3C
};

//! @}

#endif
