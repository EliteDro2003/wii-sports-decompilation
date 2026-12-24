#include <Pack/RPSystem.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlGameResourceMgr* RPUtlGameResourceMgr::spInstance = NULL;

void RPUtlGameResourceMgr::CreateInstance() {
    spInstance = new RPUtlGameResourceMgr();
}

void RPUtlGameResourceMgr::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPUtlGameResourceMgr::~RPUtlGameResourceMgr() {}

/**
 * @brief Loads the archives of the current scene
 * @details The static archives are already in memory. This only looks them up.
 *
 * @param pStageName Stage archive name, or NULL for a scene without a stage
 * archive. The entry of the stage archive then stays as it is.
 */
void RPUtlGameResourceMgr::Load(const char* pStageName) {
    mpArchives[EArchive_GameCommon] =
        RPSysResourceManager::LoadGameCommonArchive();
    mpArchives[EArchive_GameLocal] =
        RPSysResourceManager::LoadGameLocalArchive();

    if (pStageName != NULL) {
        mpArchives[EArchive_GameStage] =
            RPSysResourceManager::LoadGameStageArchive(pStageName);
    }

    mpArchives[EArchive_StaticCommon] =
        RPSysResourceManager::GetInstance()->GetStaticCommonArchive();
    mpArchives[EArchive_StaticLocal] =
        RPSysResourceManager::GetInstance()->GetStaticLocalArchive();
}

/**
 * @brief Gets a file from one of the archives
 *
 * @param pName File name
 * @param archive Archive type
 */
void* RPUtlGameResourceMgr::GetFile(const char* pName, EArchive archive) {
    return RPSysResourceManager::GetFileFromArchive(mpArchives[archive], pName,
                                                    NULL);
}
