#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSoundObject.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSystem.h>
#include <RPSports/RPSportsCommon/RPSportsFaceChanger.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for these functions. Names are guesses.
// MATCH: the functions are in address order, and the unit is built without
// deferred code generation (see configure.py). THROW_FRAMES depends on both.

// Animations of the Mii. Each is registered under its number.
enum EAnim {
    EAnim_Walk,     // bwg_walkR, legs
    EAnim_Throw1,   // bwg_throw1R, arms: backswing
    EAnim_Throw2,   // bwg_throw2R, arms: forward swing
    EAnim_WaitLeg,  // bwg_wait_legR
    EAnim_ThrowTmp, // bwg_throwR_tmp, arms: practice swings while aiming
    EAnim_WaitArm   // bwg_wait_armR
};

// Size of the Miis
#define MODEL_SCALE 0.7f
// Height of the movement node of the leg animations when the Mii stands
#define MOVE_NODE_HEIGHT 5.4f
#define DEG_180 180.0f
#define PI 3.14159f

// The body animations of the player and their frames, legs first
struct RPBowPlayerAnm {
    u16 ids[2];    // offset 0x0, size 0x4
    f32 frames[2]; // offset 0x4, size 0x8
};

// RPBowPlayer with its animation members as arrays
struct RPBowPlayerAnmState {
    u8 pad_0x0[0xAC];
    RPBowPlayerAnm anms[2]; // offset 0xAC, size 0x18 (current, previous)
    f32 weights[2];         // offset 0xC4, size 0x8 (legs, arms)
};

static inline RPBowPlayerAnmState& GetAnmState(RPBowPlayer* pPlayer) {
    return *reinterpret_cast<RPBowPlayerAnmState*>(pPlayer);
}

// The animation frames that show an arm angle. The table has one entry for
// every 6 degrees, from -90 (straight up) on.
struct RPBowAimFrame {
    f32 side; // offset 0x0, size 0x4 (EAnim_Throw1 and EAnim_ThrowTmp)
    f32 full; // offset 0x4, size 0x4 (EAnim_Throw2)
};

// BowExcelGlobal.bin
struct RPBowGlobalFile {
    u8 pad_0x0[0xD4];
    RPBowAimFrame aimFrames[1]; // offset 0xD4 (the real length is unknown)
};

#define AIM_FRAMES                                                             \
    (static_cast<RPBowGlobalFile*>(                                            \
         RPBowResourceManager::sInstance->pGlobalFile)                         \
         ->aimFrames)

// The virtual functions of the sound object by slot. TRPSndObject has
// set3DPosition one slot too low, so the call goes through this.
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

// RPBowSound.cpp: plays the sound of a footstep
extern "C" void RPBowSoundStartStep(void* pSound, f32 strength);
// RPUtlDraw.cpp: sets a color of a material
extern "C" void RPUtlDrawSetMatColor(RPGrpModel* pModel, int arg1, int arg2,
                                     GXColor* pColor);

extern "C" void RPBowPlayerCalcAnm(RPBowPlayer* pPlayer);

// The Mii (0) or the reflection (1) of the current player
#define KOKESHI (&pPlayer->mKokeshis[pPlayer->mCurrentPlayer].realKokeshi)[i]

void RPBowPlayer::Update() {}

/**
 * @brief Gets the matrix of the ball in the hand of the current player
 * @details The Miis of left-handed players are mirrored: the right hand of the
 * model is on the left side. The ball is mirrored too.
 */
extern "C" nw4r::math::MTX34 RPBowPlayerGetBallMtx(const RPBowPlayer* pPlayer) {
    EGG::Matrix34f handMtx;
    pPlayer->mKokeshis[pPlayer->mCurrentPlayer]
        .realKokeshi->GetRightHandJointMtx(&handMtx);

    nw4r::math::VEC3 trans(0.6f, 0.0f, -1.2f);
    nw4r::math::VEC3 rot(-90.0f, 0.0f, 180.0f);

    nw4r::math::MTX34 rotMtx;
    nw4r::math::MTX34RotXYZDeg(&rotMtx, rot.x, rot.y, rot.z);

    if (pPlayer->mIsRightHand[pPlayer->mCurrentPlayer] == 0) {
        nw4r::math::MTX34 flip(1.0f, 0.0f, 0.0f, 0.0f,
                               0.0f, 1.0f, 0.0f, 0.0f,
                               0.0f, 0.0f, -1.0f, 0.0f);
        PSMTXConcat(rotMtx, flip, rotMtx);
    }

    nw4r::math::MTX34 mtx;
    PSMTXIdentity(mtx);
    PSMTXTransApply(mtx, mtx, trans.x, trans.y, trans.z);
    PSMTXConcat(mtx, rotMtx, mtx);
    PSMTXConcat(handMtx, mtx, mtx);
    return mtx;
}

/**
 * @brief Sets the draw group of the current player and the shadow, but not of
 * the reflection
 */
void RPBowPlayer::SetDrawGroup(u8 drawGroup) {
    for (int i = 0; i < 1; i++) {
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]
            ->GetBodyModel()
            ->SetDrawGroup(drawGroup);
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]
            ->GetHeadModel()
            ->SetDrawGroup(drawGroup);
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]
            ->GetLeftHandModel()
            ->SetDrawGroup(drawGroup);
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]
            ->GetRightHandModel()
            ->SetDrawGroup(drawGroup);
    }

    mpShadowModel->SetDrawGroup(drawGroup);
}

/**
 * @brief Shows or hides the current player and the shadow, but not the
 * reflection
 */
void RPBowPlayer::SetVisible(bool enable) {
    for (int i = 0; i < 1; i++) {
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]->GetBodyModel()->SetVisible(
            enable);
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]->GetHeadModel()->SetVisible(
            enable);
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]
            ->GetLeftHandModel()
            ->SetVisible(enable);
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]
            ->GetRightHandModel()
            ->SetVisible(enable);
    }

    mpShadowModel->SetVisible(enable);
}

// Only used for a result that nothing reads, see RPBowPlayerCalc
static const s32 THROW_FRAMES[1] = {30};

/**
 * @brief Runs one frame of the current player: moves the Mii, steps its
 * animations, and submits the Mii, its reflection and its shadow for drawing
 *
 * @param alpha RPBowCamera::GetPlayerAlpha, for the shadow
 */
extern "C" void RPBowPlayerCalc(RPBowPlayer* pPlayer, f32 alpha,
                                int /* unused */) {
    switch (pPlayer->mThrow.mState) {
    case RPBowPlayerThrow::EState_Walk:
        pPlayer->mThrow.mProgress += 1.0f / 180.0f;
        if (pPlayer->mThrow.mProgress > 1.0f) {
            pPlayer->mThrow.mState = RPBowPlayerThrow::EState_Arrived;
            pPlayer->mThrow.mTimer = -1;
        }
        break;
    }

    pPlayer->mThrow.mTimer++;

    // Position for the sound
    nw4r::math::VEC3 front(std::sinf(pPlayer->mThrow.mWalkAngle), 0.0f,
                           -std::cosf(pPlayer->mThrow.mWalkAngle));
    nw4r::math::VEC3 left(front.z, 0.0f, -front.x);

    pPlayer->mPos = nw4r::math::VEC3(0.0f, 0.0f, pPlayer->mThrow.mStartZ) +
                    front * pPlayer->mThrow.mProgress * pPlayer->mThrow.mStartZ;
    pPlayer->mPos += nw4r::math::VEC3(pPlayer->mThrow.mStartX, 0.0f, 0.0f);
    pPlayer->mPos += pPlayer->mAnmMove;

    nw4r::math::MTX34RotXYZRad(&pPlayer->mThrow.mRotMtx, 0.0f,
                               -pPlayer->mThrow.mWalkAngle, 0.0f);

    RPBowPlayerCalcAnm(pPlayer);

    // Footsteps
    if (pPlayer->mAnimIdA == EAnim_Walk &&
        pPlayer->mThrow.mNextStep < RPBowPlayer::STEP_NUM) {
        if (pPlayer->mAnimFrameA >
            pPlayer->mStepFrames[pPlayer->mThrow.mNextStep]) {
            RPBowSoundStartStep(
                pPlayer->mpSound,
                pPlayer->mStepStrengths[pPlayer->mThrow.mNextStep]);
            pPlayer->mThrow.mNextStep++;
        }
    }

    reinterpret_cast<RPBowSoundView*>(pPlayer->mpSound)
        ->Set3DPosition(pPlayer->mPos);

    // Matrix of the body. The Mii walks as far as its animation moves it, and
    // the model faces +Z
    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34 turnMtx;
    nw4r::math::MTX34RotXYZRad(&turnMtx, 0.0f, PI, 0.0f);

    PSMTXIdentity(mtx);
    PSMTXConcat(turnMtx, mtx, mtx);
    PSMTXConcat(pPlayer->mThrow.mRotMtx, mtx, mtx);

    f32 side = pPlayer->mIsRightHand[pPlayer->mCurrentPlayer] != 0
                   ? pPlayer->mSideOffset
                   : -pPlayer->mSideOffset;
    if (pPlayer->mThrow.mIsCentered != 0) {
        side = 0.0f;
    }

    nw4r::math::VEC3 trans =
        nw4r::math::VEC3(pPlayer->mThrow.mStartX -
                             nw4r::math::VEC3Dot(&pPlayer->mAnmMove, &left),
                         pPlayer->mAnmMove.y,
                         pPlayer->mThrow.mStartZ +
                             nw4r::math::VEC3Dot(&pPlayer->mAnmMove, &front)) +
        left * side;
    PSMTXTransApply(mtx, mtx, trans.x, trans.y, trans.z);

    nw4r::math::VEC3 scale(pPlayer->mModelScale, pPlayer->mModelScale,
                           pPlayer->mModelScale);

    // The reflection is upside down below the floor
    nw4r::math::MTX34 reflectionMtx = mtx;
    reflectionMtx._10 *= -1.0f;
    reflectionMtx._11 *= -1.0f;
    reflectionMtx._12 *= -1.0f;
    reflectionMtx._13 *= -1.0f;

    for (int i = 0; i < 2; i++) {
        // Body, which gives the matrices of the head and the hands
        if (KOKESHI->GetBodyModel()->GetScnObj() != NULL) {
            KOKESHI->GetBodyModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, i == 0 ? &mtx : &reflectionMtx);
        }
        KOKESHI->GetBodyModel()->SetBaseScale(scale);
        KOKESHI->GetBodyModel()->UpdateFrame();
        KOKESHI->GetBodyModel()->Calc();

        EGG::Matrix34f leftMtx;
        EGG::Matrix34f rightMtx;
        EGG::Matrix34f headMtx;
        KOKESHI->GetHeadJointMtx(&headMtx);
        KOKESHI->GetLeftHandJointMtx(&leftMtx);
        KOKESHI->GetRightHandJointMtx(&rightMtx);

        // Shadow on the floor, below the head
        if (i == 0) {
            // Not used
            f32 ratio = pPlayer->mAnmMove.z / pPlayer->mThrow.mStartZ;
            f32 step = ratio * (THROW_FRAMES[0] - 2);
            int idx = static_cast<int>(step);
            f32 rest = step - idx;

            nw4r::math::MTX34 shadowMtx = mtx;
            shadowMtx._03 = headMtx._03;
            shadowMtx._13 = pPlayer->mShadowHeight;
            shadowMtx._23 = headMtx._23;

            if (pPlayer->mpShadowModel->GetScnObj() != NULL) {
                pPlayer->mpShadowModel->GetScnObj()->SetMtx(
                    nw4r::g3d::ScnObj::MTX_LOCAL, &shadowMtx);
            }
            pPlayer->mpShadowModel->SetBaseScale(scale * 1.0f);
            pPlayer->mpShadowModel->UpdateFrame();
            pPlayer->mpShadowModel->Calc();
            pPlayer->mpShadowModel->Entry();

            GXColor color;
            color.r = color.g = color.b = 0;
            f32 shadowAlpha = alpha * pPlayer->mShadowAlphaScale;
            if (shadowAlpha > 1.0f) {
                shadowAlpha = 1.0f;
            }
            color.a = static_cast<u8>(60.0f * shadowAlpha);
            GXColor arg = color;
            RPUtlDrawSetMatColor(pPlayer->mpShadowModel, 0, 0, &arg);
        }

        // Turn the hands, and mirror the parts of a left-handed player
        nw4r::math::VEC3 rightRot(90.0f, 0.0f, 0.0f);
        nw4r::math::MTX34 rightRotMtx;
        nw4r::math::MTX34RotXYZDeg(&rightRotMtx, rightRot.x, rightRot.y,
                                   rightRot.z);
        PSMTXConcat(rightMtx, rightRotMtx, rightMtx);

        nw4r::math::VEC3 leftRot(-90.0f, 0.0f, 0.0f);
        nw4r::math::MTX34 leftRotMtx;
        nw4r::math::MTX34RotXYZDeg(&leftRotMtx, leftRot.x, leftRot.y,
                                   leftRot.z);
        PSMTXConcat(leftMtx, leftRotMtx, leftMtx);

        if (pPlayer->mIsRightHand[pPlayer->mCurrentPlayer] == 0) {
            nw4r::math::MTX34 flip(1.0f, 0.0f, 0.0f, 0.0f,
                                   0.0f, 1.0f, 0.0f, 0.0f,
                                   0.0f, 0.0f, -1.0f, 0.0f);
            PSMTXConcat(headMtx, flip, headMtx);
            PSMTXConcat(leftMtx, flip, leftMtx);
            PSMTXConcat(rightMtx, flip, rightMtx);
        }

        // Mirror the head of the reflection
        if (i != 0) {
            nw4r::math::MTX34 flip(-1.0f, 0.0f, 0.0f, 0.0f,
                                   0.0f, 1.0f, 0.0f, 0.0f,
                                   0.0f, 0.0f, 1.0f, 0.0f);
            PSMTXConcat(headMtx, flip, headMtx);
        }

        // Head and hands
        if (KOKESHI->GetHeadModel()->GetScnObj() != NULL) {
            KOKESHI->GetHeadModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &headMtx);
        }
        KOKESHI->GetHeadModel()->SetBaseScale(scale);
        KOKESHI->GetHeadModel()->UpdateFrame();
        KOKESHI->GetHeadModel()->Calc();

        if (KOKESHI->GetLeftHandModel()->GetScnObj() != NULL) {
            KOKESHI->GetLeftHandModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &leftMtx);
        }
        KOKESHI->GetLeftHandModel()->SetBaseScale(scale);
        KOKESHI->GetLeftHandModel()->UpdateFrame();
        KOKESHI->GetLeftHandModel()->Calc();

        if (KOKESHI->GetRightHandModel()->GetScnObj() != NULL) {
            KOKESHI->GetRightHandModel()->GetScnObj()->SetMtx(
                nw4r::g3d::ScnObj::MTX_LOCAL, &rightMtx);
        }
        KOKESHI->GetRightHandModel()->SetBaseScale(scale);
        KOKESHI->GetRightHandModel()->UpdateFrame();
        KOKESHI->GetRightHandModel()->Calc();

        KOKESHI->GetBodyModel()->Entry();
        KOKESHI->GetHeadModel()->Entry();
        KOKESHI->GetLeftHandModel()->Entry();
        KOKESHI->GetRightHandModel()->Entry();
    }
}

/**
 * @brief Gets the point that the walk has reached, on a straight line from the
 * start and without the movement of the animation
 */
extern "C" nw4r::math::VEC3 RPBowPlayerGetWalkPos(const RPBowPlayer* pPlayer) {
    const RPBowPlayerThrow& rThrow = pPlayer->mThrow;
    nw4r::math::VEC3 dir(std::sinf(rThrow.mWalkAngle), 0.0f,
                         -std::cosf(rThrow.mWalkAngle));
    nw4r::math::VEC3 pos = nw4r::math::VEC3(0.0f, 0.0f, rThrow.mStartZ) +
                           dir * rThrow.mProgress * rThrow.mStartZ;
    pos += nw4r::math::VEC3(rThrow.mStartX, 0.0f, 0.0f);
    return pos;
}

/**
 * @brief Starts the walk and the backswing
 */
void RPBowPlayer::StartThrow() {
    mThrow.mState = RPBowPlayerThrow::EState_Walk;
    mThrow.mTimer = -1;
    SetAnimation(EAnim_Walk, EAnim_Throw1);
}

/**
 * @brief Puts the player back to the start position, before the next throw
 *
 * @param isAiming Whether the arm follows the remote. If not, it is at rest
 * @param isCentered Whether the player stands on the aim line and not next to
 * it
 */
void RPBowPlayer::ResetThrow(int isAiming, u8 isCentered) {
    std::memset(&mThrow, 0, sizeof(RPBowPlayerThrow));

    mPos = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    mThrow.mStartZ = 20.0f;
    mThrow.mState = RPBowPlayerThrow::EState_Wait;
    mThrow.mTimer = -1;

    mAnimIdA = 0;
    mAnimIdB = 0;
    mAnimFrameA = 0.0f;
    mAnimFrameB = 0.0f;
    mPrevAnimIdA = 0;
    mPrevAnimIdB = 0;
    mPrevAnimFrameA = 0.0f;
    mPrevAnimFrameB = 0.0f;
    mAnimWeightB = 0.0f;
    mAnimWeightA = 0.0f;

    // MATCH: the two values must come from an enum
    SetAnimation(EAnim_WaitLeg, isAiming ? EAnim_ThrowTmp : EAnim_WaitArm);

    // Do not blend over from the last throw
    mAnimWeightB = 1.0f;
    mAnimWeightA = 1.0f;
    mAnmMove = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    mThrow.mIsCentered = isCentered;
}

/**
 * @brief Steps and blends the animations of the current player, and gets how
 * far the leg animations have moved the body
 */
extern "C" void RPBowPlayerCalcAnm(RPBowPlayer* pPlayer) {
    nw4r::math::VEC3 pos[2] = {nw4r::math::VEC3(0.0f, 0.0f, 0.0f),
                               nw4r::math::VEC3(0.0f, 0.0f, 0.0f)};

    // The arm starts to swing forward
    if (pPlayer->mAnimIdB == EAnim_Throw1 &&
        pPlayer->mThrow.mIsBackswing == 0) {
        pPlayer->mAnimIdB = EAnim_Throw2;
        pPlayer->mPrevAnimIdB = EAnim_Throw1;

        for (int i = 0; i < 2; i++) {
            (&pPlayer->mKokeshis[pPlayer->mCurrentPlayer].realKokeshi)[i]
                ->GetBodyModel()
                ->GetModelAnm()
                ->Start(RPGrpModelAnm::Anm_Chr, EAnim_Throw2, 0.0f);
        }

        pPlayer->mAnimWeightB = 0.0f;
    }

    // Step the current (i = 0) and the previous animations (i = 1) of the legs
    // (j = 0) and the arms (j = 1)
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            if (GetAnmState(pPlayer).anms[i].ids[j] == EAnim_WaitArm) {
                GetAnmState(pPlayer).anms[i].frames[j] += 1.0f;
                if (GetAnmState(pPlayer).anms[i].frames[j] >=
                    pPlayer->mKokeshis[pPlayer->mCurrentPlayer]
                        .realKokeshi->GetBodyModel()
                        ->GetModelAnm()
                        ->GetNumFrame(RPGrpModelAnm::Anm_Chr, EAnim_WaitArm)) {
                    GetAnmState(pPlayer).anms[i].frames[j] -=
                        pPlayer->mKokeshis[pPlayer->mCurrentPlayer]
                            .realKokeshi->GetBodyModel()
                            ->GetModelAnm()
                            ->GetNumFrame(RPGrpModelAnm::Anm_Chr,
                                          EAnim_WaitArm);
                }
            }

            if (GetAnmState(pPlayer).anms[i].ids[j] == EAnim_WaitLeg) {
                GetAnmState(pPlayer).anms[i].frames[j] += 1.0f;
                if (GetAnmState(pPlayer).anms[i].frames[j] >=
                    pPlayer->mKokeshis[pPlayer->mCurrentPlayer]
                        .realKokeshi->GetBodyModel()
                        ->GetModelAnm()
                        ->GetNumFrame(RPGrpModelAnm::Anm_Chr, EAnim_WaitLeg)) {
                    GetAnmState(pPlayer).anms[i].frames[j] -=
                        pPlayer->mKokeshis[pPlayer->mCurrentPlayer]
                            .realKokeshi->GetBodyModel()
                            ->GetModelAnm()
                            ->GetNumFrame(RPGrpModelAnm::Anm_Chr,
                                          EAnim_WaitLeg);
                }

                RPGrpModelResManager::GetCurrent()->GetResultTransform(
                    pPlayer->mWaitMoveHandle, pPlayer->mMoveNode,
                    GetAnmState(pPlayer).anms[i].frames[j], NULL,
                    static_cast<EGG::Vector3f*>(&pos[i]), NULL, NULL);
                pos[i].y -= MOVE_NODE_HEIGHT;
                pos[i] *= MODEL_SCALE;
            }

            if (GetAnmState(pPlayer).anms[i].ids[j] == EAnim_Walk) {
                GetAnmState(pPlayer).anms[i].frames[j] += pPlayer->mWalkAnmRate;
                RPGrpModelResManager::GetCurrent()->GetResultTransform(
                    pPlayer->mWalkMoveHandle, pPlayer->mMoveNode,
                    GetAnmState(pPlayer).anms[i].frames[j], NULL,
                    static_cast<EGG::Vector3f*>(&pos[i]), NULL, NULL);
                pos[i].y -= MOVE_NODE_HEIGHT;
                pos[i] *= MODEL_SCALE;
            }

            if (GetAnmState(pPlayer).anms[i].ids[j] == EAnim_Throw1 ||
                GetAnmState(pPlayer).anms[i].ids[j] == EAnim_ThrowTmp) {
                f32 angle = DEG_180 * pPlayer->mThrow.mArmAngle / PI;
                while (angle > 180.0f) {
                    angle -= 360.0f;
                }
                while (angle < -180.0f) {
                    angle += 360.0f;
                }

                // The practice swing goes from straight up to straight down, so
                // mirror the angles behind the player. The backswing goes on
                // behind, up to a full turn. Mirror there only until the arm
                // has been low.
                if (GetAnmState(pPlayer).anms[i].ids[j] == EAnim_ThrowTmp) {
                    if (angle < -90.0f) {
                        angle = -90.0f + (-angle - 90.0f);
                    } else if (angle > 90.0f) {
                        angle = 90.0f - (angle - 90.0f);
                    }
                } else {
                    if (angle > 0.0f) {
                        pPlayer->mThrow.mWasArmLow = true;
                    }
                    if (angle < -90.0f) {
                        if (pPlayer->mThrow.mWasArmLow) {
                            f32 half = 180.0f;
                            angle += half + half;
                        } else {
                            angle = -90.0f + (-angle - 90.0f);
                        }
                    }
                }

                f32 step = (90.0f + angle) / 6.0f;
                f32 frame =
                    (step - static_cast<int>(step)) *
                        (AIM_FRAMES[static_cast<int>(step) + 1].side -
                         AIM_FRAMES[static_cast<int>(step)].side) +
                    AIM_FRAMES[static_cast<int>(step)].side;
                GetAnmState(pPlayer).anms[i].frames[j] +=
                    pPlayer->mArmFollowRate *
                    (frame - GetAnmState(pPlayer).anms[i].frames[j]);
            }

            if (GetAnmState(pPlayer).anms[i].ids[j] == EAnim_Throw2) {
                f32 angle = DEG_180 * pPlayer->mThrow.mArmAngle / PI;
                while (angle > 180.0f) {
                    angle -= 360.0f;
                }
                while (angle < -180.0f) {
                    angle += 360.0f;
                }

                if (angle < -90.0f) {
                    f32 half = 180.0f;
                    angle += half + half;
                }

                f32 step = (90.0f + angle) / 6.0f;
                f32 frame =
                    (step - static_cast<int>(step)) *
                        (AIM_FRAMES[static_cast<int>(step) + 1].full -
                         AIM_FRAMES[static_cast<int>(step)].full) +
                    AIM_FRAMES[static_cast<int>(step)].full;
                GetAnmState(pPlayer).anms[i].frames[j] +=
                    pPlayer->mArmFollowRate *
                    (frame - GetAnmState(pPlayer).anms[i].frames[j]);
            }
        }
    }

    // Blend over the legs (i = 0) and the arms (i = 1). At the end, stop the
    // old animation
    for (int i = 0; i < 2; i++) {
        GetAnmState(pPlayer).weights[i] += 1.0f / 30.0f;
        if (GetAnmState(pPlayer).weights[i] > 1.0f) {
            for (int j = 0; j < 2; j++) {
                (&pPlayer->mKokeshis[pPlayer->mCurrentPlayer].realKokeshi)[j]
                    ->GetBodyModel()
                    ->GetModelAnm()
                    ->Cancel(RPGrpModelAnm::Anm_Chr,
                             GetAnmState(pPlayer).anms[1].ids[i]);
            }
            GetAnmState(pPlayer).weights[i] = 1.0f;
        }
    }

    pPlayer->mAnmMove = pos[0] * pPlayer->mAnimWeightA +
                        pos[1] * (1.0f - pPlayer->mAnimWeightA);

    // Hand the result to the models
    for (int i = 0; i < 2; i++) {
        RPGrpModelAnm* pAnm =
            (&pPlayer->mKokeshis[pPlayer->mCurrentPlayer].realKokeshi)[i]
                ->GetBodyModel()
                ->GetModelAnm();

        pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, 0, pPlayer->mAnimWeightA,
                             0);
        pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, 1, pPlayer->mAnimWeightB,
                             0);
        pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, 2,
                             1.0f - pPlayer->mAnimWeightA, 0);
        pAnm->SetBlendWeight(RPGrpModelAnm::Anm_Chr, 3,
                             1.0f - pPlayer->mAnimWeightB, 0);

        pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, 0, pPlayer->mAnimIdA);
        pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, 1, pPlayer->mAnimIdB);
        pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, 2, pPlayer->mPrevAnimIdA);
        pAnm->SetBlendAnm(RPGrpModelAnm::Anm_Chr, 3, pPlayer->mPrevAnimIdB);

        pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, pPlayer->mAnimIdA,
                       pPlayer->mAnimFrameA);
        pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, pPlayer->mAnimIdB,
                       pPlayer->mAnimFrameB);
        pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, pPlayer->mPrevAnimIdA,
                       pPlayer->mPrevAnimFrameA);
        pAnm->SetFrame(RPGrpModelAnm::Anm_Chr, pPlayer->mPrevAnimIdB,
                       pPlayer->mPrevAnimFrameB);

        // The original sets the rates of these two twice, but not those of
        // mAnimIdB and mPrevAnimIdA
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, pPlayer->mAnimIdA, 0.0f);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, pPlayer->mPrevAnimIdB,
                            0.0f);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, pPlayer->mAnimIdA, 0.0f);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, pPlayer->mPrevAnimIdB,
                            0.0f);
    }

    pPlayer->mpFaceChangers[pPlayer->mCurrentPlayer]->Calc();
}

/**
 * @brief Starts new animations of the current player, blended over from the
 * present ones
 *
 * @param animA Animation of the legs (EAnim)
 * @param animB Animation of the arms (EAnim)
 */
void RPBowPlayer::SetAnimation(u16 animA, u16 animB) {
    mPrevAnimIdA = mAnimIdA;
    mPrevAnimIdB = mAnimIdB;
    mPrevAnimFrameA = mAnimFrameA;
    mPrevAnimFrameB = mAnimFrameB;
    mAnimIdA = animA;
    mAnimIdB = animB;
    mAnimFrameA = 0.0f;
    mAnimFrameB = 0.0f;

    for (int i = 0; i < 2; i++) {
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]
            ->GetBodyModel()
            ->GetModelAnm()
            ->Start(RPGrpModelAnm::Anm_Chr, animA, 0.0f);
        (&mKokeshis[mCurrentPlayer].realKokeshi)[i]
            ->GetBodyModel()
            ->GetModelAnm()
            ->Start(RPGrpModelAnm::Anm_Chr, animB, 0.0f);
    }

    mAnimWeightA = 0.0f;
    mAnimWeightB = 0.0f;
}

/**
 * @brief Sets the movement animations of the legs and the model of the shadow
 */
void RPBowPlayer::SetResources(u16 hWalkMove, u16 hWaitMove, u16 moveNode,
                               RPGrpModel* pShadowModel) {
    mWalkMoveHandle = hWalkMove;
    mMoveNode = moveNode;
    mWaitMoveHandle = hWaitMove;
    mpShadowModel = pShadowModel;
}

/**
 * @brief Sets the Mii of a player and its reflection
 */
void RPBowPlayer::SetKokeshi(int idx, RPSysKokeshi* pRealKokeshi,
                             RPSysKokeshi* pReflectionKokeshi) {
    mKokeshis[idx].realKokeshi = pRealKokeshi;
    mKokeshis[idx].reflectionKokeshi = pReflectionKokeshi;
    mpFaceChangers[idx]->SetModel(pRealKokeshi->GetHeadModel());
}

/**
 * @brief Creates the sound object and the face changer of each player
 */
extern "C" void RPBowPlayerInit(RPBowPlayer* pPlayer) {
    pPlayer->mpSound = new RPBowSoundObject();

    for (int i = 0; i < RPBowPlayer::PLAYER_MAX; i++) {
        pPlayer->mpFaceChangers[i] = new RPSportsFaceChanger();
    }
}

/**
 * @brief Sets the parameters and goes back to the first player
 */
void RPBowPlayer::Reset() {
    mModelScale = MODEL_SCALE;
    field_0x1C = 5.0f;
    field_0x20 = 1.8f;
    mSideOffset = 2.0f;
    field_0xCC = 1.0f;
    field_0xD0 = 0.08f;
    field_0xE8 = -0.2f;
    mWalkAnmRate = 1.0f;
    mCurrentPlayer = 0;
    mArmFollowRate = 1.0f;
    mStepFrames[0] = 52.0f;
    mStepFrames[1] = 72.0f;
    mStepFrames[2] = 89.0f;
    mStepFrames[3] = 105.0f;
    mStepStrengths[0] = 0.5f;
    mStepStrengths[1] = 0.4f;
    mStepStrengths[2] = 0.4f;
    mStepStrengths[3] = 1.0f;
    mShadowHeight = 0.01f;
    mAnmMove = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    mShadowAlphaScale = 2.7f;
    ResetThrow(1, 0);
}

RPBowPlayer::~RPBowPlayer() {}
