#include <Pack/RPSports/RPBowScene/bowling.h>

#include <Pack/RPSystem.h>

#include <cmath>
#include <cstring>

// NOTE: No official symbols exist for these functions. Names are guesses.
// TODO: Only the small functions are decompiled. The sound actor
// destructor fn_80320C7C and its thunk fn_80320D94 are left, as are the
// large lane NPC functions.

extern "C" void fn_80320830(RPBowLaneDataHolder* pHolder, u16 animA, u16 animB);
extern "C" void fn_801FFE90(void* pModelData, RPGrpModel* pModel);

RPBowLaneDataHolder::~RPBowLaneDataHolder() {}

RPBowExcelData* RPBowExcelData::sInstance;

RPBowExcelData::~RPBowExcelData() {}

/**
 * @brief Destroys the archive holder
 */
void RPBowExcelData::DestroyInstance() {
    delete sInstance;
    sInstance = NULL;
}

/**
 * @brief Creates the archive holder
 */
void RPBowExcelData::CreateInstance() {
    sInstance = new RPBowExcelData();
}

extern "C" {

void fn_80320EF8() {}

/**
 * @brief Resets the lane NPC state and its animations
 */
void fn_8031FDC4(RPBowLaneDataHolder* pHolder, int alternate, u8 flag) {
    std::memset(&pHolder->mSubData, 0, sizeof(SubNpcLaneData));

    *reinterpret_cast<nw4r::math::VEC3*>(&pHolder->field_0x0C) =
        nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pHolder->mSubData.mOffsetZ = 20.0f;
    pHolder->mSubData.mState = 0;
    pHolder->mSubData.mTimer = -1;

    pHolder->mAnimIdA = 0;
    pHolder->mAnimIdB = 0;
    pHolder->mAnimFrameA = 0.0f;
    pHolder->mAnimFrameB = 0.0f;
    pHolder->mPrevAnimIdA = 0;
    pHolder->mPrevAnimIdB = 0;
    pHolder->mPrevAnimFrameA = 0.0f;
    pHolder->mPrevAnimFrameB = 0.0f;
    pHolder->mAnimWeightB = 0.0f;
    pHolder->mAnimWeightA = 0.0f;

    int animB = 5;
    if (alternate != 0) {
        animB = 4;
    }
    fn_80320830(pHolder, 3, animB);

    pHolder->mAnimWeightB = 1.0f;
    pHolder->mAnimWeightA = 1.0f;
    pHolder->mSpawnPos = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pHolder->mSubData.flag_0x55 = flag;
}

/**
 * @brief Sets the lane NPC tuning and resets its state
 */
void fn_80320B18(RPBowLaneDataHolder* pHolder) {
    pHolder->field_0x18 = 0.7f;
    pHolder->field_0x1C = 5.0f;
    pHolder->field_0x20 = 1.8f;
    pHolder->field_0x24 = 2.0f;
    pHolder->field_0xCC = 1.0f;
    pHolder->field_0xD0 = 0.08f;
    pHolder->field_0xE8 = -0.2f;
    pHolder->field_0xEC = 1.0f;
    pHolder->mCurrentGroup = 0;
    pHolder->field_0x28 = 1.0f;
    pHolder->field_0xF8 = 52.0f;
    pHolder->field_0xFC = 72.0f;
    pHolder->field_0x100 = 89.0f;
    pHolder->field_0x104 = 105.0f;
    pHolder->field_0x108 = 0.5f;
    pHolder->field_0x10C = 0.4f;
    pHolder->field_0x110 = 0.4f;
    pHolder->field_0x114 = 1.0f;
    pHolder->field_0x11C = 0.01f;
    pHolder->mSpawnPos = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    pHolder->mWaitTime = 2.7f;
    fn_8031FDC4(pHolder, 1, 0);
}

/**
 * @brief Loads the bowling archives and the global parameter file
 */
void fn_80320E00(RPBowExcelData* pData) {
    pData->pCommonArc = RPSysResourceManager::LoadGameCommonArchive();
    pData->pLocalArc = RPSysResourceManager::LoadGameLocalArchive();
    pData->pGlobalFile = RPSysResourceManager::GetFileFromArchive(
        pData->pCommonArc, "BowExcelGlobal.bin");
}

/**
 * @brief Gets a file from the common archive
 */
void* fn_80320D9C(RPBowExcelData* pData, const char* pName) {
    return RPSysResourceManager::GetFileFromArchive(pData->pCommonArc, pName);
}

/**
 * @brief Stores an NPC's two Mii models and binds the face model
 */
void fn_80320944(RPBowLaneDataHolder* pHolder, int idx,
                 RPSysKokeshi* pRealKokeshi,
                 RPSysKokeshi* pReflectionKokeshi) {
    pHolder->mGroups[idx].realKokeshi = pRealKokeshi;
    pHolder->mGroups[idx].reflectionKokeshi = pReflectionKokeshi;
    fn_801FFE90(pHolder->mpModelDataArray[idx],
                pRealKokeshi->GetNigaoeModel());
}

/**
 * @brief Stores three IDs and an extra model
 */
void fn_80320930(RPBowLaneDataHolder* pHolder, u16 idD4, u16 idD6, u16 idD8,
                 RPGrpModel* pModel) {
    pHolder->field_0xD4 = idD4;
    pHolder->field_0xD8 = idD8;
    pHolder->field_0xD6 = idD6;
    pHolder->mpExtraModel = pModel;
}

/**
 * @brief Restarts the lane NPC state
 */
void fn_8031FDA8(RPBowLaneDataHolder* pHolder) {
    pHolder->mSubData.mState = 1;
    pHolder->mSubData.mTimer = -1;
    fn_80320830(pHolder, 0, 1);
}

/**
 * @brief Starts two body animations on the current NPC and remembers the
 * previous ones
 */
void fn_80320830(RPBowLaneDataHolder* pHolder, u16 animA, u16 animB) {
    pHolder->mPrevAnimIdA = pHolder->mAnimIdA;
    pHolder->mPrevAnimIdB = pHolder->mAnimIdB;
    pHolder->mPrevAnimFrameA = pHolder->mAnimFrameA;
    pHolder->mPrevAnimFrameB = pHolder->mAnimFrameB;
    pHolder->mAnimIdA = animA;
    pHolder->mAnimIdB = animB;
    pHolder->mAnimFrameA = 0.0f;
    pHolder->mAnimFrameB = 0.0f;

    for (int i = 0; i < 2; i++) {
        (&pHolder->mGroups[pHolder->mCurrentGroup].realKokeshi)[i]
            ->GetBodyModel()
            ->GetModelAnm()
            ->Start(RPGrpModelAnm::Anm_Chr, animA, 0.0f);
        (&pHolder->mGroups[pHolder->mCurrentGroup].realKokeshi)[i]
            ->GetBodyModel()
            ->GetModelAnm()
            ->Start(RPGrpModelAnm::Anm_Chr, animB, 0.0f);
    }

    pHolder->mAnimWeightA = 0.0f;
    pHolder->mAnimWeightB = 0.0f;
}

/**
 * @brief Gets the matrix of the ball in the current NPC's right hand. The ball
 * is mirrored in Z unless the NPC's flag is set.
 */
void fn_8031EFE4(nw4r::math::MTX34* pOutMtx, RPBowLaneDataHolder* pHolder) {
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
void RPBowLaneDataHolder::SetDrawGroup(u8 drawGroup) {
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
void RPBowLaneDataHolder::SetVisibility(bool enable) {
    mGroups[mCurrentGroup].realKokeshi->GetBodyModel()->SetVisible(enable);
    mGroups[mCurrentGroup].realKokeshi->GetNigaoeModel()->SetVisible(enable);
    mGroups[mCurrentGroup].realKokeshi->GetLeftHandModel()->SetVisible(enable);
    mGroups[mCurrentGroup].realKokeshi->GetRightHandModel()->SetVisible(enable);
    mpExtraModel->SetVisible(enable);
}
