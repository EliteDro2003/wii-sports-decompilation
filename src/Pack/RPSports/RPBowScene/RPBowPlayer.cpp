#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>
#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>
#include <Pack/RPSports/RPBowScene/RPBowSoundObject.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPSystem.h>
#include <RPSports/RPSportsCommon/RPSportsFaceChanger.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for these functions. Names are guesses.
// The unit is built without deferred code generation (see configure.py), so the
// functions are in address order. That puts THROW_FRAMES between the constants
// of the functions around it.

// Animations that reset picks from. Names are guesses.
enum EAnim {
    EAnim_Alternate = 4,
    EAnim_Default,
};

/**
 * @brief Aim settings that place a point on a circle around the lane
 * @note Only the fields this unit reads are known.
 */
struct RPBowAimCircle {
    u8 pad_0x0[0x40];  // offset 0x0, size 0x40
    f32 radius;        // offset 0x40, size 0x4
    f32 depth;         // offset 0x44, size 0x4
    f32 angle;         // offset 0x48, size 0x4
    f32 offsetX;       // offset 0x4C, size 0x4
};

/**
 * @brief The body animations of the lane NPC and their frames
 * @note The player's header has the same fields one by one.
 */
struct RPBowPlayerAnm {
    u16 ids[2];    // offset 0x0, size 0x4
    f32 frames[2]; // offset 0x4, size 0x8
};

// Overlay on RPBowPlayer
struct RPBowPlayerAnmState {
    u8 pad_0x0[0xAC];
    RPBowPlayerAnm anms[2]; // offset 0xAC, size 0x18
    f32 weights[2];         // offset 0xC4, size 0x8
};

static inline RPBowPlayerAnmState& GetAnmState(RPBowPlayer* pPlayer) {
    return *reinterpret_cast<RPBowPlayerAnmState*>(pPlayer);
}

/**
 * @brief Pairs of animation frames, one per angle step
 */
struct RPBowAimFrame {
    f32 side; // offset 0x0, size 0x4
    f32 full; // offset 0x4, size 0x4
};

struct RPBowGlobalFile {
    u8 pad_0x0[0xD4];
    RPBowAimFrame aimFrames[1]; // offset 0xD4
};

#define AIM_FRAMES                                                             \
    (static_cast<RPBowGlobalFile*>(                                            \
         RPBowResourceManager::sInstance->pGlobalFile)                         \
         ->aimFrames)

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

extern "C" void fn_80315DB0(void* pSound, f32 strength);
extern "C" void fn_801C37EC(RPGrpModel* pModel, int arg1, int arg2,
                            GXColor* pColor);

extern "C" void fn_8031FEB8(RPBowPlayer* pPlayer);

#define KOKESHI (&pPlayer->mGroups[pPlayer->mCurrentGroup].realKokeshi)[i]

// The player's position and rotation matrix. The header has them as single
// floats.
#define PLAYER_POS (*reinterpret_cast<nw4r::math::VEC3*>(&pPlayer->field_0x0C))
#define PLAYER_ROT_MTX                                                         \
    (*reinterpret_cast<nw4r::math::MTX34*>(&pPlayer->mSubData.field_0x20))

void RPBowPlayer::Update() {}

/**
 * @brief Gets the matrix of the ball in the current NPC's right hand. The ball
 * is mirrored in Z unless the NPC's flag is set.
 */
extern "C" nw4r::math::MTX34 fn_8031EFE4(const RPBowPlayer* pHolder) {
    EGG::Matrix34f handMtx;
    pHolder->mGroups[pHolder->mCurrentGroup].realKokeshi->GetRightHandJointMtx(
        &handMtx);

    nw4r::math::VEC3 trans(0.6f, 0.0f, -1.2f);
    nw4r::math::VEC3 rot(-90.0f, 0.0f, 180.0f);

    nw4r::math::MTX34 rotMtx;
    nw4r::math::MTX34RotXYZDeg(&rotMtx, rot.x, rot.y, rot.z);

    if (pHolder->mFlags[pHolder->mCurrentGroup] == 0) {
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
 * @brief Sets the draw group of the current NPC and the extra model. Only the
 * real Mii is changed, not its reflection.
 */
void RPBowPlayer::SetDrawGroup(u8 drawGroup) {
    for (int i = 0; i < 1; i++) {
        (&mGroups[mCurrentGroup].realKokeshi)[i]->GetBodyModel()->SetDrawGroup(
            drawGroup);
        (&mGroups[mCurrentGroup].realKokeshi)[i]->GetHeadModel()->SetDrawGroup(
            drawGroup);
        (&mGroups[mCurrentGroup].realKokeshi)[i]
            ->GetLeftHandModel()
            ->SetDrawGroup(drawGroup);
        (&mGroups[mCurrentGroup].realKokeshi)[i]
            ->GetRightHandModel()
            ->SetDrawGroup(drawGroup);
    }

    mpExtraModel->SetDrawGroup(drawGroup);
}

/**
 * @brief Shows or hides the current NPC and the extra model. Only the real Mii
 * is changed, not its reflection.
 */
void RPBowPlayer::SetVisible(bool enable) {
    for (int i = 0; i < 1; i++) {
        (&mGroups[mCurrentGroup].realKokeshi)[i]->GetBodyModel()->SetVisible(
            enable);
        (&mGroups[mCurrentGroup].realKokeshi)[i]->GetHeadModel()->SetVisible(
            enable);
        (&mGroups[mCurrentGroup].realKokeshi)[i]
            ->GetLeftHandModel()
            ->SetVisible(enable);
        (&mGroups[mCurrentGroup].realKokeshi)[i]
            ->GetRightHandModel()
            ->SetVisible(enable);
    }

    mpExtraModel->SetVisible(enable);
}

static const s32 THROW_FRAMES[1] = {30};

/**
 * @brief Moves the current NPC, advances its animations and submits its models
 * and their reflections for drawing
 */
extern "C" void fn_8031F28C(RPBowPlayer* pPlayer, f32 time) {
    switch (pPlayer->mSubData.mState) {
    case 1:
        pPlayer->mSubData.mScale += 1.0f / 180.0f;
        if (pPlayer->mSubData.mScale > 1.0f) {
            pPlayer->mSubData.mState = 2;
            pPlayer->mSubData.mTimer = -1;
        }
        break;
    }

    pPlayer->mSubData.mTimer++;

    nw4r::math::VEC3 front(std::sinf(pPlayer->mSubData.mRotY), 0.0f,
                           -std::cosf(pPlayer->mSubData.mRotY));
    nw4r::math::VEC3 right(front.z, 0.0f, -front.x);

    PLAYER_POS = nw4r::math::VEC3(0.0f, 0.0f, pPlayer->mSubData.mOffsetZ) +
           front * pPlayer->mSubData.mScale * pPlayer->mSubData.mOffsetZ;
    PLAYER_POS += nw4r::math::VEC3(pPlayer->mSubData.mOffsetX, 0.0f, 0.0f);
    PLAYER_POS += pPlayer->mSpawnPos;

    nw4r::math::MTX34RotXYZRad(&PLAYER_ROT_MTX, 0.0f, -pPlayer->mSubData.mRotY, 0.0f);

    fn_8031FEB8(pPlayer);

    if (pPlayer->mAnimIdA == 0 && pPlayer->mSubData.field_0x58 < 4) {
        if (pPlayer->mAnimFrameA >
            (&pPlayer->field_0xF8)[pPlayer->mSubData.field_0x58]) {
            fn_80315DB0(pPlayer->unkPtr_0xF4,
                        (&pPlayer->field_0x108)[pPlayer->mSubData.field_0x58]);
            pPlayer->mSubData.field_0x58++;
        }
    }

    static_cast<RPBowSoundView*>(pPlayer->unkPtr_0xF4)->Set3DPosition(PLAYER_POS);

    nw4r::math::MTX34 mtx;
    nw4r::math::MTX34 turnMtx;
    nw4r::math::MTX34RotXYZRad(&turnMtx, 0.0f, 3.14159f, 0.0f);

    PSMTXIdentity(mtx);
    PSMTXConcat(turnMtx, mtx, mtx);
    PSMTXConcat(PLAYER_ROT_MTX, mtx, mtx);

    f32 side = pPlayer->mFlags[pPlayer->mCurrentGroup] != 0
                   ? pPlayer->field_0x24
                   : -pPlayer->field_0x24;
    if (pPlayer->mSubData.flag_0x55 != 0) {
        side = 0.0f;
    }

    nw4r::math::VEC3 trans =
        nw4r::math::VEC3(
            pPlayer->mSubData.mOffsetX -
                nw4r::math::VEC3Dot(&pPlayer->mSpawnPos, &right),
            pPlayer->mSpawnPos.y,
            pPlayer->mSubData.mOffsetZ +
                nw4r::math::VEC3Dot(&pPlayer->mSpawnPos, &front)) +
        right * side;
    PSMTXTransApply(mtx, mtx, trans.x, trans.y, trans.z);

    nw4r::math::VEC3 scale(pPlayer->field_0x18, pPlayer->field_0x18,
                           pPlayer->field_0x18);

    nw4r::math::MTX34 reflectionMtx = mtx;
    reflectionMtx._10 *= -1.0f;
    reflectionMtx._11 *= -1.0f;
    reflectionMtx._12 *= -1.0f;
    reflectionMtx._13 *= -1.0f;

    for (int i = 0; i < 2; i++) {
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

        if (i == 0) {
            f32 ratio = pPlayer->mSpawnPos.z / pPlayer->mSubData.mOffsetZ;
            f32 step = ratio * (THROW_FRAMES[0] - 2);
            int idx = static_cast<int>(step);
            f32 rest = step - idx;

            nw4r::math::MTX34 extraMtx = mtx;
            extraMtx._03 = headMtx._03;
            extraMtx._13 = pPlayer->field_0x11C;
            extraMtx._23 = headMtx._23;

            if (pPlayer->mpExtraModel->GetScnObj() != NULL) {
                pPlayer->mpExtraModel->GetScnObj()->SetMtx(
                    nw4r::g3d::ScnObj::MTX_LOCAL, &extraMtx);
            }
            pPlayer->mpExtraModel->SetBaseScale(scale * 1.0f);
            pPlayer->mpExtraModel->UpdateFrame();
            pPlayer->mpExtraModel->Calc();
            pPlayer->mpExtraModel->Entry();

            GXColor color;
            color.r = color.g = color.b = 0;
            f32 alpha = time * pPlayer->mWaitTime;
            if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            color.a = static_cast<u8>(60.0f * alpha);
            GXColor arg = color;
            fn_801C37EC(pPlayer->mpExtraModel, 0, 0, &arg);
        }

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

        if (pPlayer->mFlags[pPlayer->mCurrentGroup] == 0) {
            nw4r::math::MTX34 flip(1.0f, 0.0f, 0.0f, 0.0f,
                                   0.0f, 1.0f, 0.0f, 0.0f,
                                   0.0f, 0.0f, -1.0f, 0.0f);
            PSMTXConcat(headMtx, flip, headMtx);
            PSMTXConcat(leftMtx, flip, leftMtx);
            PSMTXConcat(rightMtx, flip, rightMtx);
        }

        if (i != 0) {
            nw4r::math::MTX34 flip(-1.0f, 0.0f, 0.0f, 0.0f,
                                   0.0f, 1.0f, 0.0f, 0.0f,
                                   0.0f, 0.0f, 1.0f, 0.0f);
            PSMTXConcat(headMtx, flip, headMtx);
        }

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
 * @brief Gets the point at the circle's angle, pushed out to its depth and
 * shifted by its X offset
 */
extern "C" nw4r::math::VEC3 fn_8031FCB4(const RPBowAimCircle* pCircle) {
    nw4r::math::VEC3 dir(std::sinf(pCircle->angle), 0.0f,
                         -std::cosf(pCircle->angle));
    nw4r::math::VEC3 pos = nw4r::math::VEC3(0.0f, 0.0f, pCircle->depth) +
                           dir * pCircle->radius * pCircle->depth;
    pos += nw4r::math::VEC3(pCircle->offsetX, 0.0f, 0.0f);
    return pos;
}

/**
 * @brief Restarts the lane NPC state
 */
void RPBowPlayer::startThrow() {
    mSubData.mState = 1;
    mSubData.mTimer = -1;
    setAnimation(0, 1);
}

/**
 * @brief Resets the lane NPC state and its animations
 */
void RPBowPlayer::reset(int alternate, u8 flag) {
    std::memset(&mSubData, 0, sizeof(SubNpcLaneData));

    *reinterpret_cast<nw4r::math::VEC3*>(&field_0x0C) =
        nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    mSubData.mOffsetZ = 20.0f;
    mSubData.mState = 0;
    mSubData.mTimer = -1;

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

    // The values must come from an enum: MWCC turns the same choice between two
    // plain integers into branch-free code.
    setAnimation(3, alternate ? EAnim_Alternate : EAnim_Default);

    mAnimWeightB = 1.0f;
    mAnimWeightA = 1.0f;
    mSpawnPos = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    mSubData.flag_0x55 = flag;
}

/**
 * @brief Advances the animations of the current NPC and blends them
 */
extern "C" void fn_8031FEB8(RPBowPlayer* pPlayer) {
    nw4r::math::VEC3 pos[2] = {nw4r::math::VEC3(0.0f, 0.0f, 0.0f),
                               nw4r::math::VEC3(0.0f, 0.0f, 0.0f)};

    if (pPlayer->mAnimIdB == 1 && pPlayer->mSubData.pad_0xC[0] == 0) {
        pPlayer->mAnimIdB = 2;
        pPlayer->mPrevAnimIdB = 1;

        for (int i = 0; i < 2; i++) {
            (&pPlayer->mGroups[pPlayer->mCurrentGroup].realKokeshi)[i]
                ->GetBodyModel()
                ->GetModelAnm()
                ->Start(RPGrpModelAnm::Anm_Chr, 2, 0.0f);
        }

        pPlayer->mAnimWeightB = 0.0f;
    }

    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            if (GetAnmState(pPlayer).anms[i].ids[j] == 5) {
                GetAnmState(pPlayer).anms[i].frames[j] += 1.0f;
                if (GetAnmState(pPlayer).anms[i].frames[j] >=
                    pPlayer->mGroups[pPlayer->mCurrentGroup]
                        .realKokeshi->GetBodyModel()
                        ->GetModelAnm()
                        ->GetNumFrame(RPGrpModelAnm::Anm_Chr, 5)) {
                    GetAnmState(pPlayer).anms[i].frames[j] -=
                        pPlayer->mGroups[pPlayer->mCurrentGroup]
                        .realKokeshi->GetBodyModel()
                        ->GetModelAnm()
                        ->GetNumFrame(RPGrpModelAnm::Anm_Chr, 5);
                }
            }

            if (GetAnmState(pPlayer).anms[i].ids[j] == 3) {
                GetAnmState(pPlayer).anms[i].frames[j] += 1.0f;
                if (GetAnmState(pPlayer).anms[i].frames[j] >=
                    pPlayer->mGroups[pPlayer->mCurrentGroup]
                        .realKokeshi->GetBodyModel()
                        ->GetModelAnm()
                        ->GetNumFrame(RPGrpModelAnm::Anm_Chr, 3)) {
                    GetAnmState(pPlayer).anms[i].frames[j] -=
                        pPlayer->mGroups[pPlayer->mCurrentGroup]
                        .realKokeshi->GetBodyModel()
                        ->GetModelAnm()
                        ->GetNumFrame(RPGrpModelAnm::Anm_Chr, 3);
                }

                RPGrpModelResManager::GetCurrent()->GetResultTransform(
                    pPlayer->field_0xD6, pPlayer->field_0xD8,
                    GetAnmState(pPlayer).anms[i].frames[j], NULL,
                    static_cast<EGG::Vector3f*>(&pos[i]), NULL, NULL);
                pos[i].y -= 5.4f;
                pos[i] *= 0.7f;
            }

            if (GetAnmState(pPlayer).anms[i].ids[j] == 0) {
                GetAnmState(pPlayer).anms[i].frames[j] += pPlayer->field_0xEC;
                RPGrpModelResManager::GetCurrent()->GetResultTransform(
                    pPlayer->field_0xD4, pPlayer->field_0xD8,
                    GetAnmState(pPlayer).anms[i].frames[j], NULL,
                    static_cast<EGG::Vector3f*>(&pos[i]), NULL, NULL);
                pos[i].y -= 5.4f;
                pos[i] *= 0.7f;
            }

            if (GetAnmState(pPlayer).anms[i].ids[j] == 1 ||
                GetAnmState(pPlayer).anms[i].ids[j] == 4) {
                f32 angle = 180.0f * pPlayer->mSubData.field_0x8 / 3.14159f;
                while (angle > 180.0f) {
                    angle -= 360.0f;
                }
                while (angle < -180.0f) {
                    angle += 360.0f;
                }

                if (GetAnmState(pPlayer).anms[i].ids[j] == 4) {
                    if (angle < -90.0f) {
                        angle = -90.0f + (-angle - 90.0f);
                    } else if (angle > 90.0f) {
                        angle = 90.0f - (angle - 90.0f);
                    }
                } else {
                    if (angle > 0.0f) {
                        pPlayer->mSubData.flag_0x54 = 1;
                    }
                    if (angle < -90.0f) {
                        if (pPlayer->mSubData.flag_0x54 != 0) {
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
                    pPlayer->field_0x28 *
                    (frame - GetAnmState(pPlayer).anms[i].frames[j]);
            }

            if (GetAnmState(pPlayer).anms[i].ids[j] == 2) {
                f32 angle = 180.0f * pPlayer->mSubData.field_0x8 / 3.14159f;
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
                    pPlayer->field_0x28 *
                    (frame - GetAnmState(pPlayer).anms[i].frames[j]);
            }
        }
    }

    for (int i = 0; i < 2; i++) {
        GetAnmState(pPlayer).weights[i] += 1.0f / 30.0f;
        if (GetAnmState(pPlayer).weights[i] > 1.0f) {
            for (int j = 0; j < 2; j++) {
                (&pPlayer->mGroups[pPlayer->mCurrentGroup].realKokeshi)[j]
                    ->GetBodyModel()
                    ->GetModelAnm()
                    ->Cancel(RPGrpModelAnm::Anm_Chr,
                             GetAnmState(pPlayer).anms[1].ids[i]);
            }
            GetAnmState(pPlayer).weights[i] = 1.0f;
        }
    }

    pPlayer->mSpawnPos = pos[0] * pPlayer->mAnimWeightA +
                         pos[1] * (1.0f - pPlayer->mAnimWeightA);

    for (int i = 0; i < 2; i++) {
        RPGrpModelAnm* pAnm =
            (&pPlayer->mGroups[pPlayer->mCurrentGroup].realKokeshi)[i]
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

        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, pPlayer->mAnimIdA, 0.0f);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, pPlayer->mPrevAnimIdB,
                            0.0f);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, pPlayer->mAnimIdA, 0.0f);
        pAnm->SetUpdateRate(RPGrpModelAnm::Anm_Chr, pPlayer->mPrevAnimIdB,
                            0.0f);
    }

    static_cast<RPSportsFaceChanger*>(
        pPlayer->mpModelDataArray[pPlayer->mCurrentGroup])
        ->Calc();
}

/**
 * @brief Starts two body animations on the current NPC and remembers the
 * previous ones
 */
void RPBowPlayer::setAnimation(u16 animA, u16 animB) {
    mPrevAnimIdA = mAnimIdA;
    mPrevAnimIdB = mAnimIdB;
    mPrevAnimFrameA = mAnimFrameA;
    mPrevAnimFrameB = mAnimFrameB;
    mAnimIdA = animA;
    mAnimIdB = animB;
    mAnimFrameA = 0.0f;
    mAnimFrameB = 0.0f;

    for (int i = 0; i < 2; i++) {
        (&mGroups[mCurrentGroup].realKokeshi)[i]
            ->GetBodyModel()
            ->GetModelAnm()
            ->Start(RPGrpModelAnm::Anm_Chr, animA, 0.0f);
        (&mGroups[mCurrentGroup].realKokeshi)[i]
            ->GetBodyModel()
            ->GetModelAnm()
            ->Start(RPGrpModelAnm::Anm_Chr, animB, 0.0f);
    }

    mAnimWeightA = 0.0f;
    mAnimWeightB = 0.0f;
}

/**
 * @brief Stores three IDs and an extra model
 */
void RPBowPlayer::setModelData(u16 idD4, u16 idD6, u16 idD8,
                               RPGrpModel* pModel) {
    field_0xD4 = idD4;
    field_0xD8 = idD8;
    field_0xD6 = idD6;
    mpExtraModel = pModel;
}

/**
 * @brief Stores an NPC's two Mii models and binds the face model
 */
void RPBowPlayer::registerGroups(int idx, RPSysKokeshi* pRealKokeshi,
                                 RPSysKokeshi* pReflectionKokeshi) {
    mGroups[idx].realKokeshi = pRealKokeshi;
    mGroups[idx].reflectionKokeshi = pReflectionKokeshi;
    static_cast<RPSportsFaceChanger*>(mpModelDataArray[idx])
        ->SetModel(pRealKokeshi->GetHeadModel());
}

/**
 * @brief Creates the sound object and one face changer per NPC
 */
extern "C" void fn_80320968(RPBowPlayer* pPlayer) {
    pPlayer->unkPtr_0xF4 = new RPBowSoundObject();

    for (int i = 0; i < 4; i++) {
        pPlayer->mpModelDataArray[i] = new RPSportsFaceChanger();
    }
}

/**
 * @brief Sets the lane NPC tuning and resets its state
 */
void RPBowPlayer::Reset() {
    field_0x18 = 0.7f;
    field_0x1C = 5.0f;
    field_0x20 = 1.8f;
    field_0x24 = 2.0f;
    field_0xCC = 1.0f;
    field_0xD0 = 0.08f;
    field_0xE8 = -0.2f;
    field_0xEC = 1.0f;
    mCurrentGroup = 0;
    field_0x28 = 1.0f;
    field_0xF8 = 52.0f;
    field_0xFC = 72.0f;
    field_0x100 = 89.0f;
    field_0x104 = 105.0f;
    field_0x108 = 0.5f;
    field_0x10C = 0.4f;
    field_0x110 = 0.4f;
    field_0x114 = 1.0f;
    field_0x11C = 0.01f;
    mSpawnPos = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    mWaitTime = 2.7f;
    reset(1, 0);
}

RPBowPlayer::~RPBowPlayer() {}
