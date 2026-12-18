#include <Pack/RPSports/RPBowScene/bowling.h>

#include <Pack/RPSystem.h>

#include <cstring>

// NOTE: No official symbols exist for these functions. Names are guesses.
// TODO: Only the small functions are decompiled. The two thunks
// fn_80320D8C and fn_80320D94 are left, as are the large lane NPC
// functions.

extern "C" void fn_80320830(RPBowLaneDataHolder* pHolder, int, int);
extern "C" void fn_801FFE90(void* pModelData, RPGrpModel* pModel);

// Holds the bowling archives and the global parameter file
class RPBowExcelData : public IRPSysHostIOSocket {
public:
    static void CreateInstance();
    static void DestroyInstance();

    RPBowExcelData() : pGlobalFile(NULL) {}
    virtual ~RPBowExcelData();

    void* pGlobalFile;         // at 0x4
    EGG::Archive* pCommonArc;  // at 0x8
    EGG::Archive* pLocalArc;   // at 0xC

    static RPBowExcelData* sInstance;
};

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
