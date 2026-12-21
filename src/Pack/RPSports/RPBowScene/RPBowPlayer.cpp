#include <Pack/RPSports/RPBowScene/RPBowPlayer.h>

#include <Pack/RPSystem.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for these functions. Names are guesses.
// TODO: Only the small functions are decompiled. The sound actor
// destructor fn_80320C7C and its thunk fn_80320D94 are left, as are the
// large lane NPC functions.

extern "C" void fn_801FFE90(void* pModelData, RPGrpModel* pModel);

RPBowPlayer::~RPBowPlayer() {}

extern "C" void fn_8031EFE0() {}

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

    int animB = 5;
    if (alternate != 0) {
        animB = 4;
    }
    setAnimation(3, animB);

    mAnimWeightB = 1.0f;
    mAnimWeightA = 1.0f;
    mSpawnPos = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    mSubData.flag_0x55 = flag;
}

/**
 * @brief Sets the lane NPC tuning and resets its state
 */
void RPBowPlayer::initialize() {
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

/**
 * @brief Stores an NPC's two Mii models and binds the face model
 */
void RPBowPlayer::registerGroups(int idx, RPSysKokeshi* pRealKokeshi,
                                 RPSysKokeshi* pReflectionKokeshi) {
    mGroups[idx].realKokeshi = pRealKokeshi;
    mGroups[idx].reflectionKokeshi = pReflectionKokeshi;
    fn_801FFE90(mpModelDataArray[idx],
                pRealKokeshi->GetNigaoeModel());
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
 * @brief Restarts the lane NPC state
 */
void RPBowPlayer::startThrow() {
    mSubData.mState = 1;
    mSubData.mTimer = -1;
    setAnimation(0, 1);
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

extern "C" {

/**
 * @brief Gets the matrix of the ball in the current NPC's right hand. The ball
 * is mirrored in Z unless the NPC's flag is set.
 */
void fn_8031EFE4(nw4r::math::MTX34* pOutMtx, RPBowPlayer* pHolder) {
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

    PSMTXIdentity(*pOutMtx);
    PSMTXTransApply(*pOutMtx, *pOutMtx, trans.x, trans.y, trans.z);
    PSMTXConcat(*pOutMtx, rotMtx, *pOutMtx);
    PSMTXConcat(handMtx, *pOutMtx, *pOutMtx);
}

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
 * @brief Gets the point at the circle's angle, pushed out to its depth and
 * shifted by its X offset
 */
nw4r::math::VEC3 fn_8031FCB4(const RPBowAimCircle* pCircle) {
    nw4r::math::VEC3 dir(std::sinf(pCircle->angle), 0.0f,
                         -std::cosf(pCircle->angle));
    nw4r::math::VEC3 pos = nw4r::math::VEC3(0.0f, 0.0f, pCircle->depth) +
                           dir * pCircle->radius * pCircle->depth;
    pos += nw4r::math::VEC3(pCircle->offsetX, 0.0f, 0.0f);
    return pos;
}

} // extern "C"

/**
 * @brief Sets the draw group of the current NPC and the extra model
 */
void RPBowPlayer::setDrawGroup(u8 drawGroup) {
    mGroups[mCurrentGroup].realKokeshi->GetBodyModel()->SetDrawGroup(drawGroup);
    mGroups[mCurrentGroup].realKokeshi->GetNigaoeModel()->SetDrawGroup(drawGroup);
    mGroups[mCurrentGroup].realKokeshi->GetLeftHandModel()->SetDrawGroup(
        drawGroup);
    mGroups[mCurrentGroup].realKokeshi->GetRightHandModel()->SetDrawGroup(
        drawGroup);
    mpExtraModel->SetDrawGroup(drawGroup);
}

/**
 * @brief Shows or hides the current NPC and the extra model
 */
void RPBowPlayer::setVisibility(bool enable) {
    mGroups[mCurrentGroup].realKokeshi->GetBodyModel()->SetVisible(enable);
    mGroups[mCurrentGroup].realKokeshi->GetNigaoeModel()->SetVisible(enable);
    mGroups[mCurrentGroup].realKokeshi->GetLeftHandModel()->SetVisible(enable);
    mGroups[mCurrentGroup].realKokeshi->GetRightHandModel()->SetVisible(enable);
    mpExtraModel->SetVisible(enable);
}
