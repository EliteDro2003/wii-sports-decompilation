#include <Pack/RPSports/RPBowScene/RPBowResourceManager.h>

#include <Pack/RPSystem/RPSysResourceManager.h>

// NOTE: No official symbols exist for this unit. Names are guesses.

RPBowResourceManager* RPBowResourceManager::sInstance;

void RPBowResourceManager::CreateInstance() {
    sInstance = new RPBowResourceManager();
}

void RPBowResourceManager::DestroyInstance() {
    delete sInstance;
    sInstance = NULL;
}

extern "C" {

/**
 * @brief Loads the Bowling archives and finds the global parameter file
 */
void RPBowResourceManagerLoad(RPBowResourceManager* pData) {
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
void* RPBowResourceManagerGetFile(RPBowResourceManager* pData,
                                  const char* pName) {
    return RPSysResourceManager::GetFileFromArchive(pData->pCommonArc, pName);
}

} // extern "C"
