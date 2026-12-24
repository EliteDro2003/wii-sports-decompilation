#include <Pack/RPSports/RPBowScene/RPBowNpcIdleState.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for this unit. It runs the idle behavior of
// the audience, the NPC bowlers and the waiting players: they turn around, hop
// and jump. Function, field and state names are guesses.

/**
 * @brief Tuning values of the idle behavior
 * @details A chance of N means one in N per frame. Ranges are in degrees. A
 * turn speed is the part of the remaining angle that is turned each frame.
 */
struct NpcIdleParams {
    // Calm state: slow turns now and then
    u32 turnChance; // at 0x0
    f32 turnRange;  // at 0x4
    f32 turnSpeed;  // at 0x8

    // Chances to leave the calm state
    u32 bounceChance; // at 0xC
    u32 lookChance;   // at 0x10

    // Bounce state: a few small jumps
    s32 bounceCountMin;  // at 0x14
    u32 bounceCountRand; // at 0x18
    f32 bounceGravity;   // at 0x1C
    f32 bounceVelocity;  // at 0x20

    // Look around state: quick turns
    u32 lookTurnChance; // at 0x24
    f32 lookTurnRange;  // at 0x28
    f32 lookTurnSpeed;  // at 0x2C
    u32 lookDuration;   // at 0x30, upper limit in frames

    // Spin jump state
    f32 jumpGravity;   // at 0x34
    f32 jumpVelocity;  // at 0x38
    f32 spinRate;      // at 0x3C, part of the whole spin per frame
    f32 spinTurnSpeed; // at 0x40

    u32 field_0x44; // at 0x44 (not set or read here)
};

NpcIdleParams gRPBowIdleAnmParams;

// The action that every character reacts to, and a counter that goes up with
// each new action
int gRPBowIdleAnmAction;
int gRPBowIdleAnmActionCount;

enum {
    IDLE_ACTION_NONE,
    IDLE_ACTION_SPIN_JUMP,
};

enum {
    IDLE_STATE_CALM,
    IDLE_STATE_BOUNCE,
    IDLE_STATE_LOOK_AROUND,
    IDLE_STATE_SPIN_JUMP,
};

/**
 * @brief Sets the tuning values of the idle behavior
 */
extern "C" void RPBowIdleAnmInit() {
    gRPBowIdleAnmParams.turnChance = 120;
    gRPBowIdleAnmParams.turnRange = 100.0f;
    gRPBowIdleAnmParams.turnSpeed = 0.01f;
    gRPBowIdleAnmParams.bounceChance = 1300;
    gRPBowIdleAnmParams.lookChance = 500;
    gRPBowIdleAnmParams.bounceCountMin = 2;
    gRPBowIdleAnmParams.bounceCountRand = 5;
    gRPBowIdleAnmParams.bounceGravity = -0.04f;
    gRPBowIdleAnmParams.bounceVelocity = 0.3f;
    gRPBowIdleAnmParams.lookTurnChance = 30;
    gRPBowIdleAnmParams.lookTurnRange = 100.0f;
    gRPBowIdleAnmParams.lookTurnSpeed = 0.1f;
    gRPBowIdleAnmParams.lookDuration = 300;
    gRPBowIdleAnmParams.jumpGravity = -0.06f;
    gRPBowIdleAnmParams.jumpVelocity = 0.8f;
    gRPBowIdleAnmParams.spinRate = 0.04f;
    gRPBowIdleAnmParams.spinTurnSpeed = 1.0f;
}

/**
 * @brief Puts a character in the calm state, turned to about 180 degrees, and
 * clears the shared action
 *
 * @param pIdleState State of the character
 * @param group Stored, but nothing reads it. 999 for the audience, 0 for a
 * waiting player, the lane number plus 1 for an NPC bowler
 * @param index Stored, but nothing reads it. Number inside the group
 */
void RPBowIdleAnmReset(NpcIdleState* pIdleState, int group, int index) {
    pIdleState->unk_0x04 = group;
    pIdleState->unk_0x08 = index;
    std::memset(&pIdleState->sub, 0, sizeof(NpcIdleStateSub));

    pIdleState->sub.targetRotation =
        180.0f + 80.0f * RPUtlRandom::getF32() - 40.0f;
    pIdleState->sub.rotationSpeed = 0.01f;
    pIdleState->sub.idleState = IDLE_STATE_CALM;
    pIdleState->sub.frameCounter = -1;

    gRPBowIdleAnmAction = IDLE_ACTION_NONE;
    gRPBowIdleAnmActionCount = 0;
}

/**
 * @brief Advances the idle behavior of a character by one frame
 * @details Only sets the target rotation, the turn speed and the height. The
 * caller applies them to the model.
 *
 * @return The updated idle state
 */
NpcIdleStateSub* RPBowIdleAnmUpdate(NpcIdleState* pIdleState) {
    NpcIdleParams& rParams = gRPBowIdleAnmParams;
    int action = IDLE_ACTION_NONE;

    // See each new action once. A character that is bouncing or already in a
    // spin jump ignores it, and it is not kept for later
    if (pIdleState->sub.unk_0x8 != gRPBowIdleAnmActionCount) {
        action = gRPBowIdleAnmAction;
        pIdleState->sub.unk_0x8 = gRPBowIdleAnmActionCount;
    }

    // The states set the counter to -1 when they change the state, so it is 0
    // in the first frame of the new state
    if (pIdleState->sub.frameCounter < 0) {
        pIdleState->sub.frameCounter = 0;
    }

    switch (pIdleState->sub.idleState) {
    // Slow turns, until chance, a request or an action starts another state.
    // The last test that succeeds decides
    case IDLE_STATE_CALM: {
        if (RPUtlRandom::getU32(rParams.turnChance) == 0) {
            pIdleState->sub.targetRotation =
                180.0f + rParams.turnRange * RPUtlRandom::getF32() -
                0.5f * rParams.turnRange;
        }

        pIdleState->sub.rotationSpeed = rParams.turnSpeed;

        if (RPUtlRandom::getU32(rParams.bounceChance) == 0) {
            pIdleState->sub.idleState = IDLE_STATE_BOUNCE;
            pIdleState->sub.frameCounter = -1;
        }

        // field_0x2C is a request from outside to look around
        if (RPUtlRandom::getU32(rParams.lookChance) == 0 ||
            pIdleState->sub.field_0x2C) {
            pIdleState->sub.field_0x2C = false;
            pIdleState->sub.idleState = IDLE_STATE_LOOK_AROUND;
            pIdleState->sub.frameCounter = -1;
        }

        if (action == IDLE_ACTION_SPIN_JUMP) {
            pIdleState->sub.idleState = IDLE_STATE_SPIN_JUMP;
            pIdleState->sub.frameCounter = -1;
        }
        break;
    }

    // Two to six small jumps
    case IDLE_STATE_BOUNCE: {
        if (pIdleState->sub.frameCounter == 0) {
            pIdleState->sub.bouncesRemaining =
                rParams.bounceCountMin +
                RPUtlRandom::getU32(rParams.bounceCountRand);
            pIdleState->sub.bounceVelocity = rParams.bounceVelocity;
        }

        pIdleState->sub.bounceVelocity += rParams.bounceGravity;
        pIdleState->sub.pos.y += pIdleState->sub.bounceVelocity;

        if (pIdleState->sub.pos.y < 0.0f) {
            pIdleState->sub.pos.y = 0.0f;

            if (--pIdleState->sub.bouncesRemaining <= 0) {
                pIdleState->sub.idleState = IDLE_STATE_CALM;
                pIdleState->sub.frameCounter = -1;
            }

            pIdleState->sub.bounceVelocity = rParams.bounceVelocity;
        }
        break;
    }

    // Quick turns for a random time of up to 300 frames
    case IDLE_STATE_LOOK_AROUND: {
        if (pIdleState->sub.frameCounter == 0) {
            pIdleState->sub.unk_countdown_0x28 =
                RPUtlRandom::getU32(rParams.lookDuration);
        }

        if (RPUtlRandom::getU32(rParams.lookTurnChance) == 0) {
            pIdleState->sub.targetRotation =
                180.0f + rParams.lookTurnRange * RPUtlRandom::getF32() -
                0.5f * rParams.lookTurnRange;
        }

        pIdleState->sub.rotationSpeed = rParams.lookTurnSpeed;

        if (--pIdleState->sub.unk_countdown_0x28 < 0) {
            pIdleState->sub.idleState = IDLE_STATE_CALM;
            pIdleState->sub.frameCounter = -1;
        }

        if (action == IDLE_ACTION_SPIN_JUMP) {
            pIdleState->sub.idleState = IDLE_STATE_SPIN_JUMP;
            pIdleState->sub.frameCounter = -1;
        }
        break;
    }

    // A high jump with two full turns, to a random side
    case IDLE_STATE_SPIN_JUMP: {
        // field_0x30 is the velocity, field_0x34 the progress of the spin
        // (0 to 1) and field_0x38 the other direction
        if (pIdleState->sub.frameCounter == 0) {
            pIdleState->sub.field_0x30 =
                rParams.jumpVelocity +
                0.2f * (rParams.jumpVelocity * RPUtlRandom::getF32());
            pIdleState->sub.field_0x34 = 0.0f;

            if (RPUtlRandom::getU32(2) == 0) {
                pIdleState->sub.field_0x38 = true;
            } else {
                pIdleState->sub.field_0x38 = false;
            }
        }

        pIdleState->sub.field_0x34 += rParams.spinRate;
        if (pIdleState->sub.field_0x34 > 1.0f) {
            pIdleState->sub.field_0x34 = 1.0f;
        }

        // The spin starts fast and slows down at the end
        f32 spin = std::sin(0.5f * (3.14159f * pIdleState->sub.field_0x34));
        pIdleState->sub.targetRotation = 180.0f + 2.0f * (360.0f * spin);

        if (pIdleState->sub.field_0x34 > 0.99f) {
            pIdleState->sub.targetRotation = 180.0f;
        }

        if (pIdleState->sub.field_0x38) {
            pIdleState->sub.targetRotation =
                360.0f - pIdleState->sub.targetRotation;
        }

        pIdleState->sub.rotationSpeed = rParams.spinTurnSpeed;

        pIdleState->sub.field_0x30 += rParams.jumpGravity;
        pIdleState->sub.pos.y += pIdleState->sub.field_0x30;

        if (pIdleState->sub.pos.y < 0.0f) {
            pIdleState->sub.pos.y = 0.0f;
            pIdleState->sub.idleState = IDLE_STATE_CALM;
            pIdleState->sub.frameCounter = -1;
        }
        break;
    }
    }

    pIdleState->sub.frameCounter++;
    return &pIdleState->sub;
}
