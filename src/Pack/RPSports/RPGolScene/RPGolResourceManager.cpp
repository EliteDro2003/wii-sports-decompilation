#include <Pack/RPSports/RPGolScene.h>
#include <Pack/RPSystem.h>

RP_SINGLETON_IMPL(RPGolResourceManager);

RPGolResourceManager::RPGolResourceManager() {
    mpArchives[EArchive_GameCommon] = NULL;
    mpArchives[EArchive_GameLocal] = NULL;
    mpArchives[EArchive_GameStage] = NULL;
    mpArchives[EArchive_StaticCommon] = NULL;
    mpArchives[EArchive_StaticLocal] = NULL;
}

RPGolResourceManager::~RPGolResourceManager() {}

void RPGolResourceManager::getGameArchive(const char* pName) {
    RPGolResourceManager* pInstance = RP_GET_INSTANCE(RPGolResourceManager);

    pInstance->mpArchives[EArchive_GameCommon] =
        RPSysResourceManager::LoadGameCommonArchive();
    pInstance->mpArchives[EArchive_GameStage] =
        RPSysResourceManager::LoadGameStageArchive(pName);
}

void* RPGolResourceManager::hasFile(const char* pName, EArchive archive) {
    return RPSysResourceManager::GetFileFromArchive(
        RP_GET_INSTANCE(RPGolResourceManager)->mpArchives[archive], pName);
}

bool RPGolResourceManager::checkFile(const char* pName, EArchive archive) {
    return (RP_GET_INSTANCE(RPGolResourceManager)->mpArchives[archive])
               ->getFile(pName, NULL) != NULL;
}

RPGrpHandle RPGolResourceManager::createModel(const char* pName,
                                              EArchive archive) {
    RPGrpModelResManager* pResMgr = RPGrpModelResManager::GetCurrent();

    void* pFileData = RPSysResourceManager::GetFileFromArchive(
        (RP_GET_INSTANCE(RPGolResourceManager)->mpArchives[archive]), pName);
    return pResMgr->CreateData(RPGrpModelResManager::Type_ResFile, pFileData);
}
