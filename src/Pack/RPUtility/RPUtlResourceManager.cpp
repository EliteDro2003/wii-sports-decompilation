#include <Pack/RPSystem.h>
#include <Pack/RPUtility.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.

RPUtlResourceManager* RPUtlResourceManager::spInstance = NULL;

inline RPUtlResourceManager::RPUtlResourceManager() {
    for (int i = 0; i < EArchive_Max; i++) {
        mpArchives[i] = NULL;
    }

    mpArchives[EArchive_StaticCommon] =
        RPSysResourceManager::GetInstance()->GetStaticCommonArchive();
    mpArchives[EArchive_StaticLocal] =
        RPSysResourceManager::GetInstance()->GetStaticLocalArchive();
}

void RPUtlResourceManager::CreateInstance() {
    spInstance = new RPUtlResourceManager();
}

void RPUtlResourceManager::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPUtlResourceManager::~RPUtlResourceManager() {}

void RPUtlResourceManager::LoadGameCommonArchive() {
    mpArchives[EArchive_GameCommon] =
        RPSysResourceManager::LoadGameCommonArchive();
}

void RPUtlResourceManager::LoadGameLocalArchive() {
    mpArchives[EArchive_GameLocal] =
        RPSysResourceManager::LoadGameLocalArchive();
}

void RPUtlResourceManager::LoadGameStageArchive(const char* pName) {
    mpArchives[EArchive_GameStage] =
        RPSysResourceManager::LoadGameStageArchive(pName);
}

void* RPUtlResourceManager::GetFile(const char* pName, EArchive archive) {
    return RPSysResourceManager::GetFileFromArchive(mpArchives[archive], pName,
                                                    NULL);
}

EGG::Archive* RPUtlResourceManager::GetArchive(EArchive archive) {
    return mpArchives[archive];
}
