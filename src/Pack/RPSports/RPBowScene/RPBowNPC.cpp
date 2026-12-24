#include <Pack/RPAudio/archive/rp_Bow_sound.h>
#include <Pack/RPSports/RPBowScene/RPBowBallModel.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowNPC.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCBall.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPSports/RPBowScene/RPBowSoundObject.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <cstdio>

// NOTE: No official symbols exist for CalculateNpcThrowVelocity. The name is a
// guess.

extern "C" int rand();

// If set, IsSplit is always true (owned by RPBowScene.cpp)
extern u8 lbl_804BF998;

// Functions of the lane and of RPBowNPCPlayer.cpp
PinStatus RPBowLaneGetStandingPins(RPBowLane* pLane);
void CalculateNpcBallTransform(nw4r::math::MTX34* pOutMtx,
                               const RPBowNPCPlayer* pContext);
// Gets the center of the three seats of the player's lane
nw4r::math::VEC3 updateNpcLane(const RPBowNPCPlayer* pContext);

nw4r::math::VEC3 CalculateNpcThrowVelocity(const RPBowNPC* pNpc,
                                           nw4r::math::VEC3& rBallPos,
                                           const PinStatus& rPinStatus);

// The sound object's virtual functions by slot. TRPSndObject puts
// set3DPosition one slot too low, so the position call goes through this.
struct RPBowSoundBase {
    u8 _00[0x78];
};

struct RPBowSoundView : public RPBowSoundBase {
    virtual void VF_0x08();
    virtual void VF_0x0C();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void VF_0x24();
    virtual void VF_0x28();
    virtual void VF_0x2C();
    virtual void VF_0x30();
    virtual void VF_0x34();
    virtual void VF_0x38();
    virtual void VF_0x3C();
    virtual void VF_0x40();
    virtual void VF_0x44();
    virtual void Set3DPosition(const nw4r::math::VEC3& rPos); // at 0x48
};

#define PLAY_SOUND(id) mpSound->startSound((unsigned int)(id), 0)

/**
 * @brief Creates the sound object of the lane
 */
void RPBowNPC::initAudioActors(int /* laneIdx */) {
    mpSound = new RPBowSoundObject();
}

/**
 * @brief Connects the lane with its objects, and resets it
 *
 * @param pLane Lane
 * @param pNpc0 First player
 * @param pNpc1 Second player
 * @param pNpc2 Third player
 * @param laneIdx Lane index, from 0
 * @param pBallReturn Ball return, which another lane may share
 * @param pBallModel Ball in the hand and on the lane
 */
void RPBowNPC::setup(RPBowLane* pLane, RPBowNPCPlayer* pNpc0,
                     RPBowNPCPlayer* pNpc1, RPBowNPCPlayer* pNpc2, int laneIdx,
                     RPBowNPCBall* pBallReturn, RPBowBallModel* pBallModel) {
    mpNpcs[0] = pNpc0;
    mpNpcs[1] = pNpc1;
    mpNpcs[2] = pNpc2;

    mpLane = pLane;
    mLaneIdx = laneIdx;
    mpBallReturn = pBallReturn;
    mpBallModel = pBallModel;

    // The state, the timer and the four bytes after them
    memset(&mState, 0, 12);

    for (int i = 0; i < PLAYER_NUM; i++) {
        mpNpcs[i]->fn_80334270();
        mpNpcs[i]->initNpcContext(mLaneIdx, i);
    }

    mpCurrentNpc = mpNpcs[0];
    mNextNpcIdx = 0;
}

/**
 * @brief Tests whether nobody has a turn on the lane
 */
int RPBowNPC::isLaneIdle() {
    return mState == EState_Idle;
}

/**
 * @brief Turns the sounds for the result of a throw off or on
 *
 * @param disabled Whether the lane is silent
 */
void RPBowNPC::setResultSfxDisabled(u8 disabled) {
    mDisableResultSfx = disabled;
}

/**
 * @brief Starts the turn of the next player
 */
void RPBowNPC::activateNpcTurn() {
    // The state, the timer and the four bytes after them
    memset(&mState, 0, 12);
    mState = EState_WaitPrepareLine;
    mStateTimer = -1;
    mpLane->throwContext.throwState = ThrowContext::EState_Idle;

    mpCurrentNpc = mpNpcs[mNextNpcIdx];

    mNextNpcIdx = mNextNpcIdx + 1;
    if (mNextNpcIdx == PLAYER_NUM) {
        mNextNpcIdx = 0;
    }
}

// Gets the matrix of the ball in a player's hand
static inline nw4r::math::MTX34 GetNpcBallMtx(const RPBowNPCPlayer* pNpc) {
    nw4r::math::MTX34 mtx;
    CalculateNpcBallTransform(&mtx, pNpc);
    return mtx;
}

// Sets the pins of a lane up from a pin status
static inline void SetLanePins(RPBowLane* pLane, const PinStatus& rPins) {
    pLane->SetPins(const_cast<PinStatus*>(&rPins));
}

// Throws the ball of a lane.
// MATCH: the original seems to pass the velocity to ThrowBall by value
static inline void ThrowBall(RPBowLane* pLane, nw4r::math::VEC3 velocity) {
    pLane->ThrowBall(&velocity, 0);
}

// Sets a lane up with all pins standing
static inline void ResetLanePins(RPBowLane* pLane) {
    PinStatus pins;
    pLane->SetPins(&pins);
}

// Starts a new state of a player
static inline void SetNpcState(RPBowNPCPlayer* pNpc, NpcStates state) {
    pNpc->actionState.npcState = state;
    pNpc->actionState.stateFrameCounter = -1;
    pNpc->actionState.triggerTransition = false;
}

// Tests whether the pins left standing are a split: the first pin is down, and
// there is an empty column between two columns with standing pins
static inline BOOL IsSplit(const PinStatus& rPins) {
    if (lbl_804BF998) {
        return TRUE;
    }

    if (rPins.pinBits[0] & 1) {
        return FALSE;
    }

    // Column of each pin, from left to right
    int columns[10] = {3, 2, 4, 1, 3, 5, 0, 2, 4, 6};
    u32 bits = 0;
    for (int i = 0; i < rPins.pinCount; i++) {
        if (rPins.isStanding(i)) {
            bits |= 1 << columns[i];
        }
    }

    for (int i = 0; i < 5; i++) {
        if ((bits & (1 << i)) && !(bits & (1 << (i + 1)))) {
            for (int j = i + 2; j < 7; j++) {
                if (bits & (1 << j)) {
                    return TRUE;
                }
            }
        }
    }

    return FALSE;
}

/**
 * @brief Runs the state of the lane, and moves its ball with the hand
 */
void RPBowNPC::update() {
    if (mStateTimer < 0) {
        mStateTimer = 0;
    }

    switch (mState) {
        case EState_Idle: {
            // Put the ball out of sight. The rest of the matrix is not set.
            nw4r::math::MTX34 mtx;
            mtx.m[2][3] = 9999.0f;
            mpLane->throwContext.ballMtx = mtx;
            mBallIdx = -1;
            break;
        }

        case EState_WaitPrepareLine: {
            // Choose a ball, and send the player to it
            if (mBallIdx < 0) {
                mBallIdx = mpBallReturn->selectBallForNPC();
            }

            if (mBallIdx >= 0) {
                mpCurrentNpc->actionState.targetZPos =
                    mpBallReturn->mBalls[mBallIdx].mPos.z +
                    gBallReturnRackConstants
                        .mPositionOffsets[mpBallReturn->mRackIndex]
                        .z;
            } else {
                // The player goes to the usual place
                mpCurrentNpc->actionState.targetZPos = -999.0f;
            }

            if (mStateTimer == 0) {
                SetNpcState(mpCurrentNpc, NPC_STATE_WALK_TO_APPROACH_AREA);
            }

            if (mpCurrentNpc->actionState.triggerTransition) {
                mState = EState_Prepare;
                mStateTimer = -1;
            }

            // From now on the ball is in the hand, not on the return
            if (mpCurrentNpc->isHoldingBall != 0) {
                mpLane->throwContext.throwState = ThrowContext::EState_Idle;
                mpBallModel->index = mpBallReturn->getBallColor(mBallIdx);

                if (mpBallReturn->isBallOnRack(mBallIdx)) {
                    mpBallReturn->removeBallFromRack(mBallIdx);
                }
            }

            mHasReleasedBall = false;
            break;
        }

        case EState_Prepare: {
            // After 80 frames, a 1 in 100 chance in each frame
            if ((rand() % 100) != 0) break;
            if (mStateTimer <= 80) break;
            if (mpLane->isPinSetterActive()) break;

            mState = EState_Run;
            mStateTimer = -1;
            break;
        }

        case EState_Run: {
            // Start the throw, and set the pins up: all of them, or the ones
            // that the first throw left
            if (mStateTimer == 0) {
                SetNpcState(mpCurrentNpc, NPC_STATE_BOWL);

                mpLane->resetPinSetterState(mIsSecondThrow);
                mHasPlayedGutterSfx = false;

                if (mIsSecondThrow) {
                    SetLanePins(mpLane, RPBowLaneGetStandingPins(mpLane));
                } else {
                    ResetLanePins(mpLane);
                }
            }

            // The ball leaves the hand
            u8 triggerThrow = mpCurrentNpc->actionState.triggerThrow;
            mpCurrentNpc->actionState.triggerThrow = false;
            if (triggerThrow) {
                nw4r::math::VEC3 ballPosition(GetNpcBallMtx(mpCurrentNpc)._03,
                                              GetNpcBallMtx(mpCurrentNpc)._13,
                                              GetNpcBallMtx(mpCurrentNpc)._23);

                nw4r::math::VEC3 velocity;
                if (mIsSecondThrow) {
                    velocity = CalculateNpcThrowVelocity(this, ballPosition,
                                                         mPinStatus);
                } else {
                    PinStatus pins;
                    velocity =
                        CalculateNpcThrowVelocity(this, ballPosition, pins);
                }

                ThrowBall(mpLane, velocity);
                mHasReleasedBall = true;
            }

            if (mpCurrentNpc->actionState.triggerTransition) {
                mState = EState_See;
                mStateTimer = -1;
            }
            break;
        }

        case EState_See: {
            if (!mHasPlayedGutterSfx &&
                mpLane->throwContext.isGutterBall != 0 &&
                !mDisableResultSfx) {
                PLAY_SOUND(SE_TR_Kansei_gutter);
                mHasPlayedGutterSfx = true;
            }

            if (!mpLane->IsThrowOver()) break;

            // The throw is over: the ball comes back
            mpBallReturn->spawnBallOnRack(mBallIdx);
            mBallIdx = -1;
            mState = EState_Back;
            mStateTimer = -1;

            PinStatus pinStatus = RPBowLaneGetStandingPins(mpLane);

            // Play the reaction to the result. mPinStatus still has the pins
            // before the second throw.
            if (!mDisableResultSfx) {
                if (!mIsSecondThrow) {
                    int count1 = pinStatus.getStandingPinCount();
                    if (count1 == 0) {
                        PLAY_SOUND(SE_TR_Kansei_Strike);
                        PLAY_SOUND(VOICE_TR_NiceThrow_NPC);
                    } else {
                        int count2 = pinStatus.getStandingPinCount();
                        if (count2 <= 3) {
                            PLAY_SOUND(SE_TR_Kansei_9_X);
                        } else {
                            int count3 = pinStatus.getStandingPinCount();
                            if (count3 <= 9) {
                                PLAY_SOUND(SE_TR_Kansei_X_1);
                            }
                        }
                    }
                } else {
                    int count1 = pinStatus.getStandingPinCount();
                    if (count1 == 0) {
                        if (IsSplit(mPinStatus)) {
                            PLAY_SOUND(SE_TR_Kansei_split);
                            PLAY_SOUND(VOICE_TR_GreatShot_NPC);
                        } else {
                            PLAY_SOUND(SE_TR_Kansei_spare);
                            PLAY_SOUND(VOICE_TR_NiceCover_NPC);
                        }
                    } else {
                        if (pinStatus.getStandingPinCount() !=
                            mPinStatus.getStandingPinCount()) {
                            PLAY_SOUND(SE_TR_Kansei_no_spare_but_get1over);
                        } else if (!mHasPlayedGutterSfx) {
                            PLAY_SOUND(SE_TR_Kansei_no_spare_any_pin);
                        }
                    }
                }
            }

            mPinStatus = RPBowLaneGetStandingPins(mpLane);
            break;
        }

        case EState_Back: {
            // Decide whether there is a second throw, and start to walk
            if (mStateTimer == 0) {
                if (mIsSecondThrow || RPBowLaneGetStandingPins(mpLane)
                                              .getStandingPinCount() == 0) {
                    mShouldReturnToSeat = true;
                } else {
                    mShouldReturnToSeat = false;
                }
            }

            if (mStateTimer == 0) {
                if (mShouldReturnToSeat) {
                    // The player is happy about a strike or a spare
                    if (RPBowLaneGetStandingPins(mpLane)
                            .getStandingPinCount() == 0) {
                        mpCurrentNpc->flag_A5 = true;
                    } else {
                        mpCurrentNpc->flag_A5 = false;
                    }

                    SetNpcState(mpCurrentNpc, NPC_STATE_WALK_BACK_TO_SEAT);
                } else {
                    SetNpcState(mpCurrentNpc, NPC_STATE_WALK_TO_BALL_RETURN);
                }
            }

            // Second throw: choose and take a ball as in WaitPrepareLine
            if (!mShouldReturnToSeat) {
                if (mBallIdx < 0) {
                    mBallIdx = mpBallReturn->selectBallForNPC();
                }

                if (mBallIdx >= 0) {
                    mpCurrentNpc->actionState.targetZPos =
                        mpBallReturn->mBalls[mBallIdx].mPos.z +
                        gBallReturnRackConstants
                            .mPositionOffsets[mpBallReturn->mRackIndex]
                            .z;
                } else {
                    mpCurrentNpc->actionState.targetZPos = -999.0f;
                }
            }

            if (!mShouldReturnToSeat && mpCurrentNpc->isHoldingBall != 0) {
                mpLane->throwContext.throwState = ThrowContext::EState_Idle;
                mpBallModel->index = mpBallReturn->getBallColor(mBallIdx);

                if (mpBallReturn->isBallOnRack(mBallIdx)) {
                    mpBallReturn->removeBallFromRack(mBallIdx);
                }
            }

            // End the turn at the seat, or throw again
            if (mpCurrentNpc->actionState.triggerTransition) {
                if (mShouldReturnToSeat) {
                    if (mBallIdx >= 0) {
                        mpBallReturn->releaseBallFromNPC(mBallIdx);
                        mBallIdx = -1;
                    }
                    mState = EState_Idle;
                    mStateTimer = -1;
                } else {
                    mIsSecondThrow = true;
                    mState = EState_Prepare;
                    mStateTimer = -1;
                }
                mpLane->throwContext.throwState = ThrowContext::EState_Idle;
            }
            break;
        }
    }

    mStateTimer++;

    // The sounds of the lane come from the seats
    reinterpret_cast<RPBowSoundView*>(mpSound)->Set3DPosition(
        updateNpcLane(mpCurrentNpc));

    if (mpCurrentNpc->isHoldingBall != 0) {
        nw4r::math::MTX34 mtx;
        CalculateNpcBallTransform(&mtx, mpCurrentNpc);
        mpLane->throwContext.ballMtx = mtx;
    }
}

// Draws a debug text (in RPUtility)
extern "C" void fn_801C38B8(f32 x, f32 y, const char* pText, u32 color,
                            BOOL shadow, f32 scale);

/**
 * @brief Prints the state of the lane, such as "NPC[0(1st)] PREPARE  phy:0"
 */
void RPBowNPC::debugPrintNpcState() {
    // By EState
    const char* names[] = {
        "IDLE", "WAIT_PREPARE_LINE", "PREPARE", "RUN", "SEE", "BACK",
    };

    int x = 400;
    int y = mLaneIdx * 20 + 100;
    int throwState = mpLane->throwContext.throwState;

    char text[256];
    std::sprintf(text, "NPC[%d(%s)] %s  phy:%d", mLaneIdx,
                 mIsSecondThrow ? "2nd" : "1st", names[mState], throwState);
    fn_801C38B8(x, y, text, 0xFFFFFFFF, 1, 1.0f);
}

/**
 * @brief Gets a pin's world matrix, or identity if the pin does not exist
 */
static inline nw4r::math::MTX34 GetPinMatrix(const RPBowNPC* pNpc, int idx) {
    if (idx >= pNpc->mpLane->pinCount) {
        nw4r::math::MTX34 m;
        PSMTXIdentity(m);
        return m;
    }

    const PhysicsBodyState& rState =
        pNpc->mpLane->pPinManager->pPinBodies[idx]->state;

    return nw4r::math::MTX34(
        rState.basisX.x, rState.basisY.x, rState.basisZ.x, rState.position.x,
        rState.basisX.y, rState.basisY.y, rState.basisZ.y, rState.position.y,
        rState.basisX.z, rState.basisY.z, rState.basisZ.z, rState.position.z);
}

/**
 * @brief Gets a random velocity for a throw at the first standing pin
 *
 * The speed forward is about 5.0 to 8.0 and the speed up about 1.1 to 1.6. The
 * ball goes a little to the side at random, more so with all pins and most with
 * a single one.
 *
 * @param pNpc Turns of the lane
 * @param rBallPos Position of the ball
 * @param rPinStatus Pins standing
 * @return Velocity in the scene
 */
nw4r::math::VEC3 CalculateNpcThrowVelocity(const RPBowNPC* pNpc,
                                           nw4r::math::VEC3& rBallPos,
                                           const PinStatus& rPinStatus) {
    // The standing pin with the lowest number
    int target = 0;
    for (int i = 9; i >= 0; i--) {
        if (rPinStatus.pinBits[i / 30] & (1 << (i % 30))) {
            target = i;
        }
    }

    nw4r::math::VEC3 pinPos(GetPinMatrix(pNpc, target)._03,
                            GetPinMatrix(pNpc, target)._13,
                            GetPinMatrix(pNpc, target)._23);

    // Axes of the throw: to the side, up, and to the pin
    nw4r::math::VEC3 dir = pinPos - rBallPos;
    dir.y = 0.0f;
    PSVECNormalize(dir, dir);

    nw4r::math::VEC3 up(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 side;
    PSVECCrossProduct(dir, up, side);

    nw4r::math::MTX34 rot(side.x, up.x, dir.x, 0.0f,
                          side.y, up.y, dir.y, 0.0f,
                          side.z, up.z, dir.z, 0.0f);

    f32 spread = 0.05f;
    if (rPinStatus.getStandingPinCount() == 10) {
        spread = 0.06f;
    }
    if (rPinStatus.getStandingPinCount() == 1) {
        spread = 0.08f;
    }

    nw4r::math::VEC3 vel;
    vel.z = 5.029318f + 3.0f * RPUtlRandom::getF32();
    vel.y = 1.130258f + 0.5f * RPUtlRandom::getF32();
    vel.x = spread * (2.0f * RPUtlRandom::getF32() - 1.0f);

    nw4r::math::VEC3 out;
    nw4r::math::VEC3TransformNormal(&out, &rot, &vel);
    return out;
}
