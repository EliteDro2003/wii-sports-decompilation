#include <Pack/RPSports/RPBowScene/RPBowNpcIdleState.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for this unit. It runs the idle behavior of
// the background NPCs. Field and state names are guesses.

struct NpcIdleParams {
    u32 turnChance;       // at 0x0
    f32 turnRange;        // at 0x4
    f32 turnSpeed;        // at 0x8
    u32 bounceChance;     // at 0xC
    u32 lookChance;       // at 0x10
    s32 bounceCountMin;   // at 0x14
    u32 bounceCountRand;  // at 0x18
    f32 bounceGravity;    // at 0x1C
    f32 bounceVelocity;   // at 0x20
    u32 lookTurnChance;   // at 0x24
    f32 lookTurnRange;    // at 0x28
    f32 lookTurnSpeed;    // at 0x2C
    u32 lookDuration;     // at 0x30
    f32 jumpGravity;      // at 0x34
    f32 jumpVelocity;     // at 0x38
    f32 spinRate;         // at 0x3C
    f32 spinTurnSpeed;    // at 0x40
    u32 field_0x44;       // at 0x44 (not set or read here)
};

NpcIdleParams lbl_804BD2A0;

// The action every NPC reacts to, and a counter that goes up with each one
int lbl_804BF9F0;
int lbl_804BF9F4;

enum {
    IDLE_STATE_LOOK,
    IDLE_STATE_BOUNCE,
    IDLE_STATE_TURN,
    IDLE_STATE_SPIN_JUMP,
};

/**
 * @brief Sets the tuning values of the idle behavior
 */
extern "C" void fn_8034D094() {
    lbl_804BD2A0.turnChance = 120;
    lbl_804BD2A0.turnRange = 100.0f;
    lbl_804BD2A0.turnSpeed = 0.01f;
    lbl_804BD2A0.bounceChance = 1300;
    lbl_804BD2A0.lookChance = 500;
    lbl_804BD2A0.bounceCountMin = 2;
    lbl_804BD2A0.bounceCountRand = 5;
    lbl_804BD2A0.bounceGravity = -0.04f;
    lbl_804BD2A0.bounceVelocity = 0.3f;
    lbl_804BD2A0.lookTurnChance = 30;
    lbl_804BD2A0.lookTurnRange = 100.0f;
    lbl_804BD2A0.lookTurnSpeed = 0.1f;
    lbl_804BD2A0.lookDuration = 300;
    lbl_804BD2A0.jumpGravity = -0.06f;
    lbl_804BD2A0.jumpVelocity = 0.8f;
    lbl_804BD2A0.spinRate = 0.04f;
    lbl_804BD2A0.spinTurnSpeed = 1.0f;
}

/**
 * @brief Resets an NPC's idle behavior
 */
void fn_8034CFC4(NpcIdleState* pIdleState, int param_2, int param_3) {
    pIdleState->unk_0x04 = param_2;
    pIdleState->unk_0x08 = param_3;
    std::memset(&pIdleState->sub, 0, sizeof(NpcIdleStateSub));

    pIdleState->sub.targetRotation =
        180.0f + 80.0f * RPUtlRandom::getF32() - 40.0f;
    pIdleState->sub.rotationSpeed = 0.01f;
    pIdleState->sub.idleState = IDLE_STATE_LOOK;
    pIdleState->sub.frameCounter = -1;

    lbl_804BF9F0 = 0;
    lbl_804BF9F4 = 0;
}

/**
 * @brief Advances an NPC's idle behavior by one frame
 *
 * @return The updated idle state
 */
NpcIdleStateSub* fn_8034C95C(NpcIdleState* pIdleState) {
    NpcIdleParams& rParams = lbl_804BD2A0;
    int trigger = 0;

    if (pIdleState->sub.unk_0x8 != lbl_804BF9F4) {
        trigger = lbl_804BF9F0;
        pIdleState->sub.unk_0x8 = lbl_804BF9F4;
    }

    if (pIdleState->sub.frameCounter < 0) {
        pIdleState->sub.frameCounter = 0;
    }

    switch (pIdleState->sub.idleState) {
    case IDLE_STATE_LOOK: {
        if (RPUtlRandom::getU32(rParams.turnChance) == 0) {
            pIdleState->sub.targetRotation = 180.0f +
                                  rParams.turnRange * RPUtlRandom::getF32() -
                                  0.5f * rParams.turnRange;
        }

        pIdleState->sub.rotationSpeed = rParams.turnSpeed;

        if (RPUtlRandom::getU32(rParams.bounceChance) == 0) {
            pIdleState->sub.idleState = IDLE_STATE_BOUNCE;
            pIdleState->sub.frameCounter = -1;
        }

        if (RPUtlRandom::getU32(rParams.lookChance) == 0 || pIdleState->sub.field_0x2C) {
            pIdleState->sub.field_0x2C = false;
            pIdleState->sub.idleState = IDLE_STATE_TURN;
            pIdleState->sub.frameCounter = -1;
        }

        if (trigger == 1) {
            pIdleState->sub.idleState = IDLE_STATE_SPIN_JUMP;
            pIdleState->sub.frameCounter = -1;
        }
        break;
    }

    case IDLE_STATE_BOUNCE: {
        if (pIdleState->sub.frameCounter == 0) {
            pIdleState->sub.bouncesRemaining = rParams.bounceCountMin +
                                    RPUtlRandom::getU32(rParams.bounceCountRand);
            pIdleState->sub.bounceVelocity = rParams.bounceVelocity;
        }

        pIdleState->sub.bounceVelocity += rParams.bounceGravity;
        pIdleState->sub.pos.y += pIdleState->sub.bounceVelocity;

        if (pIdleState->sub.pos.y < 0.0f) {
            pIdleState->sub.pos.y = 0.0f;

            if (--pIdleState->sub.bouncesRemaining <= 0) {
                pIdleState->sub.idleState = IDLE_STATE_LOOK;
                pIdleState->sub.frameCounter = -1;
            }

            pIdleState->sub.bounceVelocity = rParams.bounceVelocity;
        }
        break;
    }

    case IDLE_STATE_TURN: {
        if (pIdleState->sub.frameCounter == 0) {
            pIdleState->sub.unk_countdown_0x28 =
                RPUtlRandom::getU32(rParams.lookDuration);
        }

        if (RPUtlRandom::getU32(rParams.lookTurnChance) == 0) {
            pIdleState->sub.targetRotation = 180.0f +
                                  rParams.lookTurnRange * RPUtlRandom::getF32() -
                                  0.5f * rParams.lookTurnRange;
        }

        pIdleState->sub.rotationSpeed = rParams.lookTurnSpeed;

        if (--pIdleState->sub.unk_countdown_0x28 < 0) {
            pIdleState->sub.idleState = IDLE_STATE_LOOK;
            pIdleState->sub.frameCounter = -1;
        }

        if (trigger == 1) {
            pIdleState->sub.idleState = IDLE_STATE_SPIN_JUMP;
            pIdleState->sub.frameCounter = -1;
        }
        break;
    }

    case IDLE_STATE_SPIN_JUMP: {
        if (pIdleState->sub.frameCounter == 0) {
            pIdleState->sub.field_0x30 = rParams.jumpVelocity +
                              0.2f * (rParams.jumpVelocity *
                                      RPUtlRandom::getF32());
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

        f32 spin = std::sin(0.5f * (3.14159f * pIdleState->sub.field_0x34));
        pIdleState->sub.targetRotation = 180.0f + 2.0f * (360.0f * spin);

        if (pIdleState->sub.field_0x34 > 0.99f) {
            pIdleState->sub.targetRotation = 180.0f;
        }

        if (pIdleState->sub.field_0x38) {
            pIdleState->sub.targetRotation = 360.0f - pIdleState->sub.targetRotation;
        }

        pIdleState->sub.rotationSpeed = rParams.spinTurnSpeed;

        pIdleState->sub.field_0x30 += rParams.jumpGravity;
        pIdleState->sub.pos.y += pIdleState->sub.field_0x30;

        if (pIdleState->sub.pos.y < 0.0f) {
            pIdleState->sub.pos.y = 0.0f;
            pIdleState->sub.idleState = IDLE_STATE_LOOK;
            pIdleState->sub.frameCounter = -1;
        }
        break;
    }
    }

    pIdleState->sub.frameCounter++;
    return &pIdleState->sub;
}
