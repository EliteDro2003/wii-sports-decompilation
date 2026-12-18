#include <Pack/RPSports/RPBowScene/bowling.h>

#include <Pack/RPSystem.h>

// NOTE: No official symbols exist for these functions. Names are guesses.
// TODO: Only the small functions are decompiled. The two thunks
// fn_80320D8C and fn_80320D94, the destructor fn_80320DA8 and the
// singleton functions fn_80320E60 and fn_80320EA4 (vtable lbl_803CA570)
// are left, as are the large lane NPC functions.

extern "C" void fn_80320830(RPBowLaneDataHolder* pHolder, int, int);
extern "C" void fn_801FFE90(void* pModelData, RPGrpModel* pModel);

// Holds the bowling archives and the global parameter file
struct RPBowExcelData {
    void* vtable;              // at 0x0
    void* pGlobalFile;         // at 0x4
    EGG::Archive* pCommonArc;  // at 0x8
    EGG::Archive* pLocalArc;   // at 0xC
};

extern "C" {

void fn_80320EF8() {}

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
