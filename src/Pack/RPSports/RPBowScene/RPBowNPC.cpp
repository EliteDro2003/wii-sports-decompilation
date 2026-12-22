#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowNPC.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCBall.h>
#include <Pack/RPSports/RPBowScene/RPBowNPCPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>
#include <Pack/RPUtility/RPUtlRandom.h>

// NOTE: No official symbols exist for this unit's helper. Names are guesses.

/**
 * @brief Gets a pin's world matrix, or identity if the pin does not exist
 */
static inline nw4r::math::MTX34 GetPinMatrix(const RPBowNPC* pMgr,
                                             int idx) {
    if (idx >= pMgr->mpLaneContext->pinCount) {
        nw4r::math::MTX34 m;
        PSMTXIdentity(m);
        return m;
    }

    const PhysicsBodyState& rState =
        pMgr->mpLaneContext->pPinManager->pPinBodies[idx]->state;

    return nw4r::math::MTX34(
        rState.basisX.x, rState.basisY.x, rState.basisZ.x, rState.position.x,
        rState.basisX.y, rState.basisY.y, rState.basisZ.y, rState.position.y,
        rState.basisX.z, rState.basisY.z, rState.basisZ.z, rState.position.z);
}

/**
 * @brief Computes an NPC's throw velocity
 * @details Aims at the frontmost standing pin, then adds random speed and a
 * random sideways spread. The spread is wider for a full rack or one pin.
 *
 * @param pOutVelocity Throw velocity
 * @param pMgr NPC manager of the lane
 * @param pBallPosition Ball position
 * @param pPinStatus Pins standing
 */
void CalculateNpcThrowVelocity(nw4r::math::VEC3* pOutVelocity,
                               const RPBowNPC* pMgr,
                               const nw4r::math::VEC3* pBallPosition,
                               const PinStatus* pPinStatus) {
    int target = 0;
    for (int i = 9; i >= 0; i--) {
        if (pPinStatus->pinBits[i / 30] & (1 << (i % 30))) {
            target = i;
        }
    }

    nw4r::math::VEC3 pinPos(GetPinMatrix(pMgr, target)._03,
                            GetPinMatrix(pMgr, target)._13,
                            GetPinMatrix(pMgr, target)._23);

    nw4r::math::VEC3 dir = pinPos - *pBallPosition;
    dir.y = 0.0f;
    PSVECNormalize(dir, dir);

    nw4r::math::VEC3 up(0.0f, 1.0f, 0.0f);
    nw4r::math::VEC3 side;
    PSVECCrossProduct(dir, up, side);

    nw4r::math::MTX34 rot(side.x, up.x, dir.x, 0.0f,
                          side.y, up.y, dir.y, 0.0f,
                          side.z, up.z, dir.z, 0.0f);

    f32 spread = 0.05f;
    if (pPinStatus->getStandingPinCount() == 10) {
        spread = 0.06f;
    }
    if (pPinStatus->getStandingPinCount() == 1) {
        spread = 0.08f;
    }

    nw4r::math::VEC3 vel;
    vel.z = 5.029318f + 3.0f * RPUtlRandom::getF32();
    vel.y = 1.130258f + 0.5f * RPUtlRandom::getF32();
    vel.x = spread * (2.0f * RPUtlRandom::getF32() - 1.0f);

    nw4r::math::VEC3TransformNormal(pOutVelocity, &rot, &vel);
}

extern "C" int rand();

// Extern symbols
extern u8 lbl_804BF998;

// Extern functions:
void fn_80334270(RPBowNPCPlayer* pContext);
void initNpcContext(RPBowNPCPlayer* pContext, int laneIdx, int npcIdx);
PinStatus fn_80324994(RPBowLane* pLaneContext);
void CalculateNpcBallTransform(nw4r::math::MTX34* pOutMtx, const RPBowNPCPlayer* pContext);
void CalculateNpcThrowVelocity(nw4r::math::VEC3* pOutVelocity, const RPBowNPC* pLane, const nw4r::math::VEC3* pBallPosition, const PinStatus* pPinStatus);
void updateNpcLane(u8* pUpdateData, const RPBowNPCPlayer* pContext);

// The lane's sound object, as this unit uses it
struct RPBowLaneSoundBase {
    u8 _00[0x78];
};

struct RPBowLaneSound : public RPBowLaneSoundBase {
    virtual void VF_0x8();
    virtual void VF_0xC();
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
    virtual void VF_0x48(const nw4r::math::VEC3& rPos); // at 0x48
    virtual void VF_0x4C();
    virtual void VF_0x50();
    virtual void VF_0x54();
    virtual void VF_0x58();
    virtual void VF_0x5C();
    virtual void VF_0x60(int id, int arg1); // at 0x60
};

#define PLAY_SOUND(id) static_cast<RPBowLaneSound*>(mpSoundAudioMgr)->VF_0x60(id, 0)

/**
 * @brief Initializes audio-related structures for the manager
 * @details Allocates memory for sound actors and configures 3D audio settings.
 *
 * @param laneIdx Index of the lane
 */
void RPBowNPC::initAudioActors(int laneIdx) {
    // TODO: Stub
    laneIdx = laneIdx;
}

/**
 * @brief Configures internal pointers and prepares initial contexts
 *
 * @param pLaneContext Pointer to the lane physics and gameplay context
 * @param pNpc0 Pointer to the first NPC object
 * @param pNpc1 Pointer to the second NPC object
 * @param pNpc2 Pointer to the third NPC object
 * @param laneIdx Lane index
 * @param pReturnRack Rack containing usable balls
 * @param pAudioStruct Pointer to the audio structure
 */
void RPBowNPC::setup(RPBowLane* pLaneContext, RPBowNPCPlayer* pNpc0, RPBowNPCPlayer* pNpc1, RPBowNPCPlayer* pNpc2, int laneIdx, RPBowNPCBall* pReturnRack, void* pAudioStruct) {
    mpNpcs[0] = pNpc0;
    mpNpcs[1] = pNpc1;
    mpNpcs[2] = pNpc2;

    mpLaneContext = pLaneContext;
    mLaneIdx = laneIdx;
    mpReturnRack = pReturnRack;
    mpSomeAudioStruct = pAudioStruct;

    memset(&mStateId, 0, 12);

    for (int i = 0; i < 3; i++) {
        mpNpcs[i]->fn_80334270();
        mpNpcs[i]->initNpcContext(mLaneIdx, i);
    }

    mpCurrentNpc = mpNpcs[0];
    mCurrentNpcIdx = 0;
}

/**
 * @brief Tests whether the lane is idle
 *
 * @return 1 if idle, 0 otherwise
 */
int RPBowNPC::isLaneIdle() {
    return mStateId == 0;
}

/**
 * @brief Sets the NPC state flag
 *
 * @param flag Status value applied
 */
void RPBowNPC::setStateFlag(u8 flag) {
    mDisableResultSfx = flag;
}

/**
 * @brief Activates a new NPC turn for the lane
 * @details Cycles to the next NPC in the lane (0->1->2->0).
 */
void RPBowNPC::activateNpcTurn() {
    memset(&mStateId, 0, 12);
    mStateId = 1;
    mStateTimer = -1;
    mpLaneContext->throwContext.throwState = 0;

    mpCurrentNpc = mpNpcs[mCurrentNpcIdx];

    int nextIdx = mCurrentNpcIdx; // TODO: remove?
    mCurrentNpcIdx = mCurrentNpcIdx + 1;
    if (mCurrentNpcIdx == 3) {
        mCurrentNpcIdx = 0;
    }
}

// States for RPBowNPC::update()
enum NpcBowlingStates {
    NPC_BOWLING_STATE_IDLE = 0,               // Inactive, ball hidden off-screen
    NPC_BOWLING_STATE_WAIT_PREPARE_LINE = 1,  // Walk to approach area, pick up ball
    NPC_BOWLING_STATE_PREPARE = 2,            // Idle at line, RNG delay before bowling
    NPC_BOWLING_STATE_RUN = 3,                // Swing and release ball
    NPC_BOWLING_STATE_SEE = 4,                // Watch ball roll, handle result SFX
    NPC_BOWLING_STATE_BACK = 5,               // Walk to ball return or back to seat
};

// Gets the pose of an NPC's ball
static inline nw4r::math::MTX34 GetNpcBallMtx(const RPBowNPCPlayer* pNpc) {
    nw4r::math::MTX34 mtx;
    CalculateNpcBallTransform(&mtx, pNpc);
    return mtx;
}

// Sets the pins of a lane up from a pin status
static inline void SetLanePins(RPBowLane* pLane, const PinStatus& rPins) {
    pLane->fn_80327330(const_cast<PinStatus*>(&rPins));
}

// Sets a lane up with all pins standing
static inline void ResetLanePins(RPBowLane* pLane) {
    PinStatus pins;
    pLane->fn_80327330(&pins);
}

// Starts a new state of an NPC
static inline void SetNpcState(RPBowNPCPlayer* pNpc, NpcStates state) {
    pNpc->actionState.npcState = state;
    pNpc->actionState.stateFrameCounter = -1;
    pNpc->actionState.triggerTransition = false;
}

// Tells whether the head pin is down and the standing pins have a gap
static inline BOOL IsSplit(const PinStatus& rPins) {
    if (lbl_804BF998) {
        return TRUE;
    }

    if (rPins.pinBits[0] & 1) {
        return FALSE;
    }

    // The column of each pin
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
 * @brief Updates the manager's state machine
 */
void RPBowNPC::update() {
    if (mStateTimer < 0) {
        mStateTimer = 0;
    }

    switch (mStateId) {
        case NPC_BOWLING_STATE_IDLE: { // IDLE
            nw4r::math::MTX34 mtx;
            mtx.m[2][3] = 9999.0f;
            mpLaneContext->throwContext.ballMtx = mtx;
            mActiveSubObjIdx = -1;
            break;
        }

        case NPC_BOWLING_STATE_WAIT_PREPARE_LINE: { // WAIT_PREPARE_LINE
            if (mActiveSubObjIdx < 0) {
                mActiveSubObjIdx = mpReturnRack->selectBallForNPC();
            }

            if (mActiveSubObjIdx >= 0) {
                mpCurrentNpc->actionState.targetZPos =
                    mpReturnRack->mBalls[mActiveSubObjIdx].mPos.z +
                    gBallReturnRackConstants.mPositionOffsets[mpReturnRack->mRackIndex].z;
            } else {
                mpCurrentNpc->actionState.targetZPos = -999.0f;
            }

            if (mStateTimer == 0) {
                SetNpcState(mpCurrentNpc, NPC_STATE_WALK_TO_APPROACH_AREA);
            }

            if (mpCurrentNpc->actionState.triggerTransition) {
                mStateId = 2;
                mStateTimer = -1;
            }

            if (mpCurrentNpc->isHoldingBall != 0) {
                mpLaneContext->throwContext.throwState = 0;
                *(s32*)((u8*)mpSomeAudioStruct + 0x78) = mpReturnRack->getBallSlotIndex(mActiveSubObjIdx);

                if (mpReturnRack->isBallOnRack(mActiveSubObjIdx)) {
                    mpReturnRack->removeBallFromRack(mActiveSubObjIdx);
                }
            }

            mHasReleasedBall = false;
            break;
        }

        case NPC_BOWLING_STATE_PREPARE: { // PREPARE
            if ((rand() % 100) != 0) break;
            if (mStateTimer <= 80) break;
            if (mpLaneContext->isPinSetterActive()) break;

            mStateId = 3;
            mStateTimer = -1;
            break;
        }

        case NPC_BOWLING_STATE_RUN: { // RUN
            if (mStateTimer == 0) {
                SetNpcState(mpCurrentNpc, NPC_STATE_BOWL);

                mpLaneContext->resetPinSetterState(mIsSecondThrow);
                mHasPlayedGutterSfx = false;

                if (mIsSecondThrow) {
                    SetLanePins(mpLaneContext, fn_80324994(mpLaneContext));
                } else {
                    ResetLanePins(mpLaneContext);
                }
            }

            u8 triggerThrow = mpCurrentNpc->actionState.triggerThrow;
            mpCurrentNpc->actionState.triggerThrow = false;
            if (triggerThrow) {

                nw4r::math::VEC3 ballPosition(GetNpcBallMtx(mpCurrentNpc)._03,
                                              GetNpcBallMtx(mpCurrentNpc)._13,
                                              GetNpcBallMtx(mpCurrentNpc)._23);

                nw4r::math::VEC3 velocity;
                if (mIsSecondThrow) {
                    nw4r::math::VEC3 velocityCopy;
                    CalculateNpcThrowVelocity(&velocityCopy, this, &ballPosition, &mPinStatus);
                    velocity = velocityCopy;
                } else {
                    PinStatus tempPinStatus;

                    nw4r::math::VEC3 velocityCopy;
                    CalculateNpcThrowVelocity(&velocityCopy, this, &ballPosition, &tempPinStatus);
                    velocity = velocityCopy;
                }

                nw4r::math::VEC3 finalVelocity = velocity;
                mpLaneContext->fn_80324DD0(&finalVelocity, 0);
                mHasReleasedBall = true;
            }

            if (mpCurrentNpc->actionState.triggerTransition) {
                mStateId = 4;
                mStateTimer = -1;
            }
            break;
        }

        case NPC_BOWLING_STATE_SEE: { // SEE

            if (!mHasPlayedGutterSfx &&
                mpLaneContext->throwContext.isGutterBall != 0 &&
                !mDisableResultSfx) {

                PLAY_SOUND(0x34);
                mHasPlayedGutterSfx = true;
            }

            if (!mpLaneContext->fn_80324B10()) break;

            mpReturnRack->spawnBallOnRack(mActiveSubObjIdx);
            mActiveSubObjIdx = -1;
            mStateId = 5;
            mStateTimer = -1;

            PinStatus pinStatus = fn_80324994(mpLaneContext);

            if (!mDisableResultSfx) {
                if (!mIsSecondThrow) {
                    int count1 = pinStatus.getStandingPinCount();
                    if (count1 == 0) {
                        PLAY_SOUND(0x2F);
                        PLAY_SOUND(0x50);
                    } else {
                        int count2 = pinStatus.getStandingPinCount();
                        if (count2 <= 3) {
                            PLAY_SOUND(0x31);
                        } else {
                            int count3 = pinStatus.getStandingPinCount();
                            if (count3 <= 9) {
                                PLAY_SOUND(0x32);
                            }
                        }
                    }
                } else {
                    int count1 = pinStatus.getStandingPinCount();
                    if (count1 == 0) {
                        if (IsSplit(mPinStatus)) {
                            PLAY_SOUND(0x33);
                            PLAY_SOUND(0x52);
                        } else {
                            PLAY_SOUND(0x30);
                            PLAY_SOUND(0x51);
                        }
                    } else {
                        if (pinStatus.getStandingPinCount() != mPinStatus.getStandingPinCount()) {
                            PLAY_SOUND(0x36);
                        } else if (!mHasPlayedGutterSfx) {
                            PLAY_SOUND(0x35);
                        }
                    }
                }
            }

            mPinStatus = fn_80324994(mpLaneContext);
            break;
        }

        case NPC_BOWLING_STATE_BACK: { // BACK
            if (mStateTimer == 0) {
                if (mIsSecondThrow || fn_80324994(mpLaneContext).getStandingPinCount() == 0) {
                    mShouldReturnToSeat = true;
                } else {
                    mShouldReturnToSeat = false;
                }
            }

            if (mStateTimer == 0) {
                if (mShouldReturnToSeat) {
                    if (fn_80324994(mpLaneContext).getStandingPinCount() == 0) {
                        mpCurrentNpc->flag_A5 = 1;
                    } else {
                        mpCurrentNpc->flag_A5 = 0;
                    }

                    SetNpcState(mpCurrentNpc, NPC_STATE_WALK_BACK_TO_SEAT);
                } else {
                    SetNpcState(mpCurrentNpc, NPC_STATE_WALK_TO_BALL_RETURN);
                }
            }

            if (!mShouldReturnToSeat) {
                if (mActiveSubObjIdx < 0) {
                    mActiveSubObjIdx = mpReturnRack->selectBallForNPC();
                }

                if (mActiveSubObjIdx >= 0) {
                    mpCurrentNpc->actionState.targetZPos =
                        mpReturnRack->mBalls[mActiveSubObjIdx].mPos.z +
                        gBallReturnRackConstants.mPositionOffsets[mpReturnRack->mRackIndex].z;
                } else {
                    mpCurrentNpc->actionState.targetZPos = -999.0f;
                }
            }

            if (!mShouldReturnToSeat && mpCurrentNpc->isHoldingBall != 0) {
                mpLaneContext->throwContext.throwState = 0;
                *(s32*)((u8*)mpSomeAudioStruct + 0x78) = mpReturnRack->getBallSlotIndex(mActiveSubObjIdx);

                if (mpReturnRack->isBallOnRack(mActiveSubObjIdx)) {
                    mpReturnRack->removeBallFromRack(mActiveSubObjIdx);
                }
            }

            if (mpCurrentNpc->actionState.triggerTransition) {
                if (mShouldReturnToSeat) {
                    if (mActiveSubObjIdx >= 0) {
                        mpReturnRack->releaseBallFromNPC(mActiveSubObjIdx);
                        mActiveSubObjIdx = -1;
                    }
                    mStateId = 0;
                    mStateTimer = -1;
                } else {
                    mIsSecondThrow = true;
                    mStateId = 2;
                    mStateTimer = -1;
                }
                mpLaneContext->throwContext.throwState = 0;
            }
            break;
        }
    }

    mStateTimer++;

    nw4r::math::VEC3 pos;
    updateNpcLane(reinterpret_cast<u8*>(&pos), mpCurrentNpc);

    static_cast<RPBowLaneSound*>(mpSoundAudioMgr)->VF_0x48(pos);

    if (mpCurrentNpc->isHoldingBall != 0) {
        nw4r::math::MTX34 mtx;
        CalculateNpcBallTransform(&mtx, mpCurrentNpc);
        mpLaneContext->throwContext.ballMtx = mtx;
    }
}

struct StateStrings {
    const char* str[6];
};

// const char* lbl_80392C30[] = {
//     "IDLE",
//     "WAIT_PREPARE_LINE",
//     "PREPARE",
//     "RUN",
//     "SEE",
//     "BACK NPC[%d(%s)] %s  phy:%d\x00\x32\x6E\x64\x00\x31\x73\x74\x00\x00\x00\x00"
// };

extern StateStrings lbl_80392C30;
extern char lbl_80392C48[];

extern "C" void fn_801C38B8(char* pBuffer, int a, int b, float c, float d, float e);
extern float lbl_804C618C;

/**
 * @brief Prints debug information for this NPC manager
 * @details Example string formats: 'NPC[0(1st)] PREPARE phy:0'
 */
void RPBowNPC::debugPrintNpcState() {
    StateStrings localStrings = lbl_80392C30;

    int laneCalc = (mLaneIdx * 20) + 100;

    char buffer[256];

    const char* pStr2 = (mIsSecondThrow) ? &lbl_80392C48[0x43] : &lbl_80392C48[0x47];
    int throwState = mpLaneContext->throwContext.throwState;

    sprintf(buffer, &lbl_80392C48[0x2C], mLaneIdx, pStr2, localStrings.str[mStateId], throwState);

    int VAL_400 = 400;
    fn_801C38B8(buffer, -1, 1, (float)VAL_400, (float)laneCalc, lbl_804C618C);
}
