#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>

#include <Pack/RPSystem/RPSysResourceManager.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

RPBowResourceManager* RPBowResourceManager::sInstance;

/**
 * @brief Creates the archive holder
 */
void RPBowResourceManager::CreateInstance() {
    sInstance = new RPBowResourceManager();
}

/**
 * @brief Destroys the archive holder
 */
void RPBowResourceManager::DestroyInstance() {
    delete sInstance;
    sInstance = NULL;
}

extern "C" {

/**
 * @brief Loads the bowling archives and the global parameter file
 */
void fn_80320E00(RPBowResourceManager* pData) {
    pData->pCommonArc = RPSysResourceManager::LoadGameCommonArchive();
    pData->pLocalArc = RPSysResourceManager::LoadGameLocalArchive();
    pData->pGlobalFile = RPSysResourceManager::GetFileFromArchive(
        pData->pCommonArc, "BowExcelGlobal.bin");
}

} // extern "C"

RPBowResourceManager::~RPBowResourceManager() {}

extern "C" {

/**
 * @brief Gets a file from the common archive
 */
void* fn_80320D9C(RPBowResourceManager* pData, const char* pName) {
    return RPSysResourceManager::GetFileFromArchive(pData->pCommonArc, pName);
}

} // extern "C"
