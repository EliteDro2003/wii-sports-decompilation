#include <Pack/RPSports/RPBowScene/RPBowAudience.h>
#include <Pack/RPUtility/RPUtlRandom.h>

// Set on the result screen of the Standard game: the spectators stand lower and
// their reflections are visible
u8 gBowAudienceAtResult;

// These three are in RPBowIdleAnm.
// Goes up with each action that the idle behavior reacts to
extern u32 gRPBowIdleAnmActionCount;

// Resets an idle behavior
void RPBowIdleAnmReset(NpcIdleState* pIdleState, int param_2, int param_3);
// Advances an idle behavior by one frame
NpcIdleStateSub* RPBowIdleAnmUpdate(NpcIdleState* pIdleState);

BackgroundNpcConfig gBackgroundNpcParams;

// Reaches two protected members of RPGrpModel
class RPGrpModelAccessor : public RPGrpModel {
public:
    static RPGrpModelAnm* GetModelAnm(RPGrpModel* pModel) {
        return pModel->*(&RPGrpModelAccessor::mpModelAnm);
    }

    static void SetScale(RPGrpModel* pModel, const nw4r::math::VEC3& rScale) {
        pModel->*(&RPGrpModelAccessor::mBaseScale) = rScale;
    }
};

/**
 * @brief Starts an animation on both models, unless it is already playing
 *
 * @param anim Animation index
 */
inline void RPBowAudience::setAnimation(int anim) {
    if (mMovement.animationState != anim) {
        mMovement.animationState = anim;

        for (int i = 0; i < 2; i++) {
            RPSysKokeshi* pGroup = mModelGroups[mActiveMii][i];
            RPGrpModelAnm* pAnimation =
                RPGrpModelAccessor::GetModelAnm(pGroup->GetBodyModel());
            pAnimation->StartBlend(RPGrpModelAnm::Anm_Chr, anim, 60.0f, 0.0f);
        }
    }
}

/**
 * @brief Destructor
 */
RPBowAudience::~RPBowAudience() {}

/**
 * @brief Sets the row of this spectator, and the tuning values of all of them
 *
 * @param row Row from 0 (nearest to the lanes) to 3
 */
void RPBowAudience::initializeConfig(int row) {
    mRow = row;

    gBackgroundNpcParams.rowPosZ[0] = 92.0f;
    gBackgroundNpcParams.rowPosZ[1] = 99.0f;
    gBackgroundNpcParams.rowPosZ[2] = 106.0f;
    gBackgroundNpcParams.rowPosZ[3] = 113.0f;

    gBackgroundNpcParams.basePosY = 3.85f;
    gBackgroundNpcParams.resultPosY = 2.0f;
    gBackgroundNpcParams.reflectionOffsetY = 6.5f;
    gBackgroundNpcParams.minX = -120.0f;
    gBackgroundNpcParams.maxX = 120.0f;
    gBackgroundNpcParams.minWalkSpeed = 0.07f;
    gBackgroundNpcParams.maxWalkSpeed = 0.25f;

    gBackgroundNpcParams.awayToWalkChance = 200;
    gBackgroundNpcParams.walkToIdleChance = 400;
    gBackgroundNpcParams.idleToWalkChance = 300;

    gBackgroundNpcParams.turnLerpRate = 0.05f;
    gBackgroundNpcParams.idleMaxX = 70.0f;

    gBackgroundNpcParams.minStateDuration = 120;
}

/**
 * @brief Sets one of the two Miis
 *
 * @param mii Which of the two
 * @param realKokeshi The Mii
 * @param reflectionKokeshi Its reflection
 */
void RPBowAudience::setModelGroups(int mii, RPSysKokeshi* realKokeshi,
                                   RPSysKokeshi* reflectionKokeshi) {
    mModelGroups[mii][0] = realKokeshi;
    mModelGroups[mii][1] = reflectionKokeshi;
}

/**
 * @brief Does nothing. The Standard game calls reset() instead.
 */
void RPBowAudience::Reset() {
    ;
}

/**
 * @brief Sends the spectator away and hides it, then runs 600 updates, so that
 * the spectators are spread out when the game begins
 */
void RPBowAudience::reset() {
    mActiveMii = 0;
    mMovement.animationState = -1;
    setAnimation(0);

    memset(&mMovement, 0, 0x30);

    mMovement.behaviorState = EBehavior_Away;
    mMovement.stateTimer = -1;

    RPBowIdleAnmReset(&mIdleState, 999, 0);
    isVisible = 0;

    for (int j = 0; j < 600; j++) {
        updateMovement(NULL, NULL);
    }

    gBowAudienceAtResult = 0;
}

/**
 * @brief Runs one frame of the behavior
 *
 * @param[out] pOutPosition Offset from mMovement.position, for the jumps of the
 * idle behavior
 * @param[out] pOutIsPresent Whether the spectator is there to draw
 */
void RPBowAudience::updateMovement(nw4r::math::VEC3* pOutPosition,
                                   bool* pOutIsPresent) {
    bool isPresent = true;
    BackgroundNpcConfig* pConfig = &gBackgroundNpcParams;

    if (mMovement.stateTimer < 0) {
        mMovement.stateTimer = 0;
    }

    nw4r::math::VEC3 offset(0.0f, 0.0f, 0.0f);

    switch (mMovement.behaviorState) {
    case EBehavior_Away: {
        if (RPUtlRandom::getU32(pConfig->awayToWalkChance) == 0) {
            mActiveMii = RPUtlRandom::getU32(2);
            if (mActiveMii >= 2) {
                mActiveMii = 1;
            }
            mMovement.animationState = -1;
            mMovement.behaviorState = EBehavior_Walk;
            mMovement.stateTimer = -1;
        }
        isPresent = false;
        break;
    }

    case EBehavior_Walk: {
        // Come in from one side, at a random speed. After the idle state, the
        // timer goes on from 1, so that the place does not change.
        if (mMovement.stateTimer == 0) {
            f32 walkSpeed = pConfig->minWalkSpeed +
                            RPUtlRandom::getF32() *
                                (pConfig->maxWalkSpeed - pConfig->minWalkSpeed);
            if (RPUtlRandom::getU32(2) == 0) {
                walkSpeed *= -1.0f;
            }

            mMovement.velocity.x = walkSpeed;
            mMovement.velocity.y = 0.0f;
            mMovement.velocity.z = 0.0f;

            if (walkSpeed < 0.0f) {
                mMovement.position.x = pConfig->maxX;
            } else {
                mMovement.position.x = pConfig->minX;
            }

            mMovement.position.y = pConfig->basePosY;
            mMovement.position.z = pConfig->rowPosZ[mRow];
        }

        setAnimation(1);

        // Stop only near the middle
        if (std::fabs(mMovement.position.x) < pConfig->idleMaxX &&
            (int)pConfig->minStateDuration < mMovement.stateTimer) {
            if (RPUtlRandom::getU32(pConfig->walkToIdleChance) == 0) {
                mMovement.behaviorState = EBehavior_Idle;
                mMovement.stateTimer = -1;
            }
        }

        // Face the way it walks
        f32 targetAngle;
        if (mMovement.velocity.x < 0.0f) {
            targetAngle = 270.0f;
        } else {
            targetAngle = 90.0f;
        }

        mMovement.rotation.y +=
            pConfig->turnLerpRate * (targetAngle - mMovement.rotation.y);
        mMovement.position += mMovement.velocity;

        if (mMovement.position.x < pConfig->minX ||
            mMovement.position.x > pConfig->maxX) {
            mMovement.behaviorState = EBehavior_Away;
            mMovement.stateTimer = -1;
        }
        break;
    }

    case EBehavior_Idle: {
        // Begin with a turn, and do not react to an earlier action
        if (mMovement.stateTimer == 0) {
            mIdleState.sub.isLookRequested = true;
            mIdleState.sub.lastActionCount = gRPBowIdleAnmActionCount;
        }

        setAnimation(0);

        NpcIdleStateSub* pRet = RPBowIdleAnmUpdate(&mIdleState);
        f32 target = pRet->targetRotation;
        f32 speed = pRet->rotationSpeed;
        offset = pRet->pos;
        mMovement.rotation.y += speed * (target - mMovement.rotation.y);

        if ((int)pConfig->minStateDuration < mMovement.stateTimer) {
            if (RPUtlRandom::getU32(pConfig->idleToWalkChance) == 0) {
                // Walk on, in either direction
                mMovement.behaviorState = EBehavior_Walk;
                mMovement.stateTimer = 0;

                f32 walkSpeed = pConfig->minWalkSpeed +
                                RPUtlRandom::getF32() * (pConfig->maxWalkSpeed -
                                                         pConfig->minWalkSpeed);
                if (RPUtlRandom::getU32(2) == 0) {
                    walkSpeed *= -1.0f;
                }
                mMovement.velocity.x = walkSpeed;
            }
        }
        break;
    }
    }

    mMovement.stateTimer++;

    if (pOutPosition != NULL) {
        *pOutPosition = offset;
    }
    if (pOutIsPresent != NULL) {
        *pOutIsPresent = isPresent;
    }
}

/**
 * @brief Runs one frame of the behavior and draws the Mii and its reflection
 */
void RPBowAudience::Draw(nw4r::math::MTX34* /* pViewMtx */) {
    bool isPresent = true;
    nw4r::math::VEC3 position(0.0f, 0.0f, 0.0f);
    BackgroundNpcConfig* pConfig = &gBackgroundNpcParams;

    updateMovement(&position, &isPresent);

    if (!isPresent || !isVisible) {
        return;
    }

    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34Identity(&mtx);

    position += mMovement.position;
    if (gBowAudienceAtResult != 0) {
        position.y += pConfig->resultPosY - pConfig->basePosY;
    }

    nw4r::math::MTX34Trans(&mtx, &position, &mtx);

    nw4r::math::MTX34 rotMtx;
    nw4r::math::MTX34RotXYZDeg(&rotMtx, mMovement.rotation.x,
                               mMovement.rotation.y, mMovement.rotation.z);

    nw4r::math::MTX34Mult(&mtx, &mtx, &rotMtx);

    // Turn the reflection upside down
    nw4r::math::VEC3 scale(0.7f, 0.7f, 0.7f);
    nw4r::math::MTX34 reflectionMtx = mtx;

    reflectionMtx._10 *= -1.0f;
    reflectionMtx._11 *= -1.0f;
    reflectionMtx._12 *= -1.0f;
    reflectionMtx._13 *= -1.0f;
    reflectionMtx._13 += pConfig->reflectionOffsetY;

    for (int i = 0; i < 2; i++) {
        RPSysKokeshi* pGroup = mModelGroups[mActiveMii][i];

        nw4r::math::MTX34 leftHandMtx;
        nw4r::math::MTX34 rightHandMtx;
        nw4r::math::MTX34 headMtx;

        // Place the body first, because the head and hands follow its joints
        if (pGroup->GetBodyModel()->GetScnObj() != NULL) {
            pGroup->GetBodyModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, i == 0 ? &mtx : &reflectionMtx);
        }
        RPGrpModelAccessor::SetScale(pGroup->GetBodyModel(), scale);
        pGroup->GetBodyModel()->UpdateFrame();
        pGroup->GetBodyModel()->Calc();

        RPSysKokeshi* pKokeshi = reinterpret_cast<RPSysKokeshi*>(pGroup);
        pKokeshi->GetHeadJointMtx(reinterpret_cast<EGG::Matrix34f*>(&headMtx));
        pKokeshi->GetLeftHandJointMtx(
            reinterpret_cast<EGG::Matrix34f*>(&leftHandMtx));
        pKokeshi->GetRightHandJointMtx(
            reinterpret_cast<EGG::Matrix34f*>(&rightHandMtx));

        // Mirror the head of the reflection
        if (i != 0) {
            nw4r::math::MTX34 flipMtx(-1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
                                      0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
            nw4r::math::MTX34Mult(&headMtx, &headMtx, &flipMtx);
        }

        if (pGroup->GetHeadModel()->GetScnObj() != NULL) {
            pGroup->GetHeadModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &headMtx);
        }
        RPGrpModelAccessor::SetScale(pGroup->GetHeadModel(), scale);
        pGroup->GetHeadModel()->UpdateFrame();
        pGroup->GetHeadModel()->Calc();

        if (pGroup->GetLeftHandModel()->GetScnObj() != NULL) {
            pGroup->GetLeftHandModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &leftHandMtx);
        }
        RPGrpModelAccessor::SetScale(pGroup->GetLeftHandModel(), scale);
        pGroup->GetLeftHandModel()->UpdateFrame();
        pGroup->GetLeftHandModel()->Calc();

        if (pGroup->GetRightHandModel()->GetScnObj() != NULL) {
            pGroup->GetRightHandModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &rightHandMtx);
        }
        RPGrpModelAccessor::SetScale(pGroup->GetRightHandModel(), scale);
        pGroup->GetRightHandModel()->UpdateFrame();
        pGroup->GetRightHandModel()->Calc();

        // The reflection is only drawn on the result screen
        if (i == 1 && !gBowAudienceAtResult) {
            break;
        }

        pGroup->GetBodyModel()->Entry();
        pGroup->GetHeadModel()->Entry();
        pGroup->GetLeftHandModel()->Entry();
        pGroup->GetRightHandModel()->Entry();
    }
}

/**
 * @brief Does nothing. Draw runs the behavior.
 */
void RPBowAudience::Update() {
    ;
}
