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

void* RPUtlGameResourceMgr::GetFile(const char* pName, EArchive archive) {
    return RPSysResourceManager::GetFileFromArchive(mpArchives[archive], pName,
                                                    NULL);
}
