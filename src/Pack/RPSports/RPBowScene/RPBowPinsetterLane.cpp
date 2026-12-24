#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>

// The pin setter part of RPBowLane. One counter, sequenceFrameCount, runs the
// whole sequence: lift the standing pins, sweep, put the pins down.

// The ball has passed the last row of pins
#define SWEEPER_BALL_Z_TRIGGER -192.0f

// Values of sequenceFrameCount
#define SWEEPER_FRAME_LIFT_PINS 115
#define SWEEPER_FRAME_START_SWEEP 175
#define SWEEPER_FRAME_PLACE_PINS 245
#define SWEEPER_FRAME_END 440

// ThrowContext::animationMode. The replay of the normal game sets it, and
// SetPins clears it
enum {
    ANIMATION_LIVE,
    ANIMATION_REPLAY,       // The sweeper still comes after the ball
    ANIMATION_REPLAY_STILL, // End of the replay, or its third view
};

// PinPhysicsBody::mode_0x28C, see RPBowLane::MovePin
enum {
    PIN_MODE_FREE,
    PIN_MODE_LIFT,
    PIN_MODE_STILL,
    PIN_MODE_LOWER
};

// Moves a pin body to a position (the argument is copied by value)
static inline void SetPinPos(PinPhysicsBody* p, nw4r::math::VEC3 pos) {
    p->state.position = pos;
}

// Stands a pin body upright
static inline void ResetBasis(PinPhysicsBody* p) {
    nw4r::math::VEC3 basisX(1.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 basisY(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 basisZ(0.0f, 0.0f, 1.0f);
    p->state.basisX = basisX;
    p->state.basisY = basisY;
    p->state.basisZ = basisZ;
}

/**
 * @brief Stops the pin setter and puts it back to rest
 *
 * @param isNewRack Whether the next sequence sets up all pins, and not only
 * the standing ones
 */
void RPBowLane::ResetPinSetter(bool isNewRack) {
    memset(&setterAnimation, 0, 0x10);
    setterAnimation.isNewRack = isNewRack;

    RPBowPinsetter* pSetter = pPinSetter;
    pSetter->mNextStage = RPBowPinsetter::EStage_Rest;
    pSetter->mStage = RPBowPinsetter::EStage_Rest;
    pSetter->mFrame = 0.0f;
}

/**
 * @brief Starts the pin setter, if it has not run since the last reset
 *
 * @param isNewRack Whether to set up all pins. If it is false, the value from
 * ResetPinSetter counts
 */
void RPBowLane::StartPinSetter(int isNewRack) {
    if (setterAnimation.sequenceFrameCount == 0) {
        setterAnimation.sequenceFrameCount = 1;
        if (isNewRack != 0) {
            setterAnimation.isNewRack = 1;
        }
    }
}

/**
 * @brief Runs one frame of the pin setter: chooses its animation, moves the
 * sweeper, and lifts and lowers the pins
 *
 * @return Always 1
 */
int RPBowLane::UpdatePinSetter() {
    int animationMode = throwContext.animationMode;
    setterAnimation.sweeperDistance = 0.0f;
    setterAnimation.sweeperStartZ = -180.5f;

    if (animationMode == ANIMATION_REPLAY_STILL) {
        return 1;
    }

    // Before the start: only follow the ball
    int sequenceFrame = setterAnimation.sequenceFrameCount;
    if (sequenceFrame == 0) {
        for (int i = 0; i < pinCount; i++) {
            pPinManager->pPinBodies[i]->mode_0x28C = PIN_MODE_FREE;
        }

        nw4r::math::VEC3 ballPos(throwContext.ballMtx._03,
                                 throwContext.ballMtx._13,
                                 throwContext.ballMtx._23);

        if (ballPos.z < SWEEPER_BALL_Z_TRIGGER) {
            pPinSetter->mNextStage = RPBowPinsetter::EStage_BallPassed;
        }
        return 1;
    }

    if (animationMode != ANIMATION_LIVE) {
        return 1;
    }

    // Pick up the pins that still stand
    if (sequenceFrame == 1 && setterAnimation.isNewRack == 0) {
        pPinSetter->mNextStage = RPBowPinsetter::EStage_LiftPins;
    }

    if (setterAnimation.sequenceFrameCount == SWEEPER_FRAME_LIFT_PINS &&
        setterAnimation.isNewRack == 0) {
        for (int i = 0; i < pinCount; i++) {
            if (pPinManager->pPinBodies[i]->unkFlag_0x250 == 0) {
                pPinManager->pPinBodies[i]->mode_0x28C = PIN_MODE_LIFT;
            }
        }
    }

    // Sweep the fallen pins away from the player
    if (setterAnimation.sequenceFrameCount == SWEEPER_FRAME_START_SWEEP) {
        pPinSetter->mNextStage = RPBowPinsetter::EStage_Sweep;
    }

    if (setterAnimation.sequenceFrameCount > SWEEPER_FRAME_START_SWEEP) {
        setterAnimation.sweeperDistance =
            0.28f * ((float)setterAnimation.sequenceFrameCount -
                     (float)SWEEPER_FRAME_START_SWEEP);
    }

    // Put the lifted pins down again
    if (setterAnimation.sequenceFrameCount == SWEEPER_FRAME_PLACE_PINS &&
        setterAnimation.isNewRack == 0) {
        for (int i = 0; i < pinCount; i++) {
            if (pPinManager->pPinBodies[i]->unkFlag_0x250 == 0) {
                pPinManager->pPinBodies[i]->mode_0x28C = PIN_MODE_LOWER;
            }
        }
    }

    // Or let down a new rack from above the start positions
    if (setterAnimation.sequenceFrameCount == SWEEPER_FRAME_PLACE_PINS &&
        setterAnimation.isNewRack != 0) {
        for (int i = 0; i < pinCount; i++) {
            pPinManager->pPinBodies[i]->Reset();

            pPinManager->pPinBodies[i]->isActive = 1;

            PinPhysicsBody* pBody = pPinManager->pPinBodies[i];
            SetPinPos(pBody, nw4r::math::VEC3(pBody->field_0xFC.x, 8.0f,
                                              pBody->field_0xFC.z));
            ResetBasis(pBody);

            pPinManager->pPinBodies[i]->mode_0x28C = PIN_MODE_LOWER;
        }
    }

    setterAnimation.sequenceFrameCount++;
    return 1;
}

/**
 * @brief Tests whether the pin setter has started and is not done yet
 */
int RPBowLane::IsPinSetterActive() {
    int frame = setterAnimation.sequenceFrameCount;
    if (frame != 0 && frame < SWEEPER_FRAME_END) {
        return 1;
    }
    return 0;
}

/**
 * @brief Does nothing. DebugDraw calls it, so it was probably a debug view
 */
void RPBowLane::fn_803345F0() {
    ;
}
