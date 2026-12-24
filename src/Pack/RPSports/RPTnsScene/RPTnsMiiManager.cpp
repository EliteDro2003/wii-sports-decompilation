#include <Pack/RPSports/RPTnsScene/RPTnsMiiManager.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPTnsScene/RPTnsAvatar.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerManager.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlRand.h>

//! Body model of the players, see RPSportsBodyManager
static const u16 BODY_TYPE = 2;

//! Color of the shades
static const u8 SHADE_R = 70;
static const u8 SHADE_G = 70;
static const u8 SHADE_B = 90;

/**
 * @brief Tests whether a list of CPUs contains one
 */
static inline BOOL Contains(const int* pBegin, const int* pEnd, int cpu) {
    for (const int* p = pBegin; p < pEnd; p++) {
        if (cpu == *p) {
            return TRUE;
        }
    }

    return FALSE;
}

/**
 * @brief Sets up the generation of an avatar from the Mii of an icon
 */
static inline void SetAvatarInfo(RPSysKokeshiGenInfo* pInfo,
                                 const RPSysKokeshiIcon* pIcon) {
    *pInfo = pIcon->GetGenInfo();
    pInfo->SetGenType(RPSysKokeshiManager::cGenType_Direct);
    pInfo->SetBodyType(BODY_TYPE);
    pInfo->SetHandType(RPSysKokeshiManager::cHandType_Sphere);
    pInfo->SetExpressionFlag(RFLExpFlag_Normal | RFLExpFlag_Blink);
    pInfo->SetResolution(RFLResolution_128M);
    pInfo->SetViewNum(2);
}

/**
 * @brief Destructor
 */
RPTnsMiiManager::~RPTnsMiiManager() {}

/**
 * @brief Creates the avatars, icons and data for the game mode
 */
RPTnsMiiManager::RPTnsMiiManager() {
    int i = cGroupNum - 1;
    do {
        int j = cPlayerNum - 1;
        do {
            mpPlayerAvatars[i][j] = NULL;
        } while (--j >= 0);

        mpPlayerIcons[i] = NULL;
        mpPlayerColorIcons[i] = NULL;
        mpPlayerDatas[i] = NULL;
    } while (--i >= 0);

    i = cCpuMax - 1;
    do {
        mpCpuAvatars[i] = NULL;
        mpCpuIcons[i] = NULL;
        mpCpuColorIcons[i] = NULL;
        mpCpuDatas[i] = NULL;
    } while (--i >= 0);

    if (RPTnsConfig::GetInstance()->GetGameMode() ==
        RPTnsConfig::EGameMode_Vs) {
        CreateVs();
    } else {
        CreateTraining();
    }
}

/**
 * @brief Creates everything for a match
 */
void RPTnsMiiManager::CreateVs() {
    s32 i;
    int j;
    int index;
    i = cGroupNum - 1;
    do {
        mpPlayerDatas[i] = new RPTnsPlayerData();
    } while (--i >= 0);

    i = cCpuMax - 1;
    do {
        mpCpuDatas[i] = new RPTnsPlayerData();
    } while (--i >= 0);

    // Icons of the players. The color icons have an edge in the player's color
    RPSysKokeshiGenInfo info;
    info.SetWidth(128);
    info.SetHeight(128);
    info.SetOverSampling(true);
    info.SetIconBGType(RFLIconBG_Direct);
    info.SetIconView(RPSysKokeshiManager::cIconView_Front);

    RPSysKokeshiGenInfo colorInfo(info);
    colorInfo.SetWidth(128);
    colorInfo.SetHeight(128);
    colorInfo.SetEdge(true);
    colorInfo.SetEdgeWidth(6);

    info.SetGenType(RPSysKokeshiManager::cGenType_Player);
    colorInfo.SetGenType(RPSysKokeshiManager::cGenType_Player);

    for (i = 0; i < cPlayerNum; i++) {
        info.SetPlayerNo(i);
        mpPlayerIcons[i] = new RPSysKokeshiIcon(&info);

        colorInfo.SetPlayerNo(i);
        colorInfo.SetEdgeColor(RPSysLayout::getPlayerColor(i));
        colorInfo.SetIconBGColor(RPSysLayout::getPlayerColor(i));
        mpPlayerColorIcons[i] = new RPSysKokeshiIcon(&colorInfo);
    }

    mpPlayerIcons[cGroupNum - 1] = NULL;
    mpPlayerColorIcons[cGroupNum - 1] = NULL;

    // The CPUs take their Miis from the database of the CPUs. The current index
    // of the database selects the Mii, and it moves on with every icon
    RPSysMiddleDB* pMiddleDB =
        RPSportsBaseScene::GetInstance()->GetCpuData()->GetMiddleDB();

    RPSysKokeshiLocation location;
    location.SetDataSource(RFLDataSource_Middle);
    location.SetMiddleDB(pMiddleDB);

    info.SetLocation(location);
    info.SetGenType(RPSysKokeshiManager::cGenType_Friend);
    colorInfo.SetLocation(location);
    colorInfo.SetGenType(RPSysKokeshiManager::cGenType_Friend);

    int cpuNum = RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();

    colorInfo.SetEdgeColor(RPSysLayout::getCpuColor());
    colorInfo.SetIconBGColor(RPSysLayout::getCpuColor());

    // Choose the CPUs in pairs, and create their icons. The two CPUs of a pair
    // are next to each other in these arrays
    int ids[cCpuMax];
    int indices[cCpuMax];

    // MATCH: The references and their order, the do-while and the s32 counter
    i = 0;
    do {
        RPTnsPlayerData* pData = mpCpuDatas[i];
        int partner = i + cPlayerNum;
        RPTnsPlayerData* pPartner = mpCpuDatas[partner];
        int& rIndex = indices[i * 2];
        int& rPartnerIndex = indices[i * 2 + 1];
        int& rId = ids[i * 2];
        int& rPartnerId = ids[i * 2 + 1];

        if (i < RPTnsConfig::GetInstance()->GetPlayerNum()) {
            pData->SetCpuDifficulty(RPSportsPlayerMgr::GetInstance()
                                        ->GetPlayer(i)
                                        ->GetTnsDifficulty());
            rIndex = pData->mCpuIndex;
            rId = pData->mCpuId;

            rPartnerId = FindCpu(rId, ids, i * 2 + 1);
            pPartner->SetCpuId(rPartnerId);
            rPartnerIndex = pPartner->mCpuIndex;
        } else {
            rIndex = FindRandomCpu(indices, i * 2);
            pData->SetCpu(rIndex);
            rId = pData->mCpuId;

            rPartnerId = FindCpu(rId, ids, i * 2 + 1);
            pPartner->SetCpuId(rPartnerId);
            rPartnerIndex = pPartner->mCpuIndex;
        }

        pMiddleDB->SetCurrentIndex(rIndex);
        mpCpuIcons[i] = new RPSysKokeshiIcon(&info);
        pMiddleDB->SetCurrentIndex(rIndex);
        mpCpuColorIcons[i] = new RPSysKokeshiIcon(&colorInfo);

        pMiddleDB->SetCurrentIndex(rPartnerIndex);
        mpCpuIcons[partner] = new RPSysKokeshiIcon(&info);
        pMiddleDB->SetCurrentIndex(rPartnerIndex);
        mpCpuColorIcons[partner] = new RPSysKokeshiIcon(&colorInfo);

        i++;
    } while (i < cPlayerNum);

    // The last CPU is weaker than the eight others. If one of them is already
    // the weakest of all, take the weakest one that is free
    int weakestId = 0;
    i = cCpuNum - 1;
    do {
        if (mpCpuDatas[i]->mCpuId > weakestId) {
            weakestId = mpCpuDatas[i]->mCpuId;
        }
    } while (--i >= 0);

    int lastId;
    if (weakestId == cpuNum - 1) {
        lastId = cpuNum - 2;
        do {
            BOOL isUsed = FALSE;
            i = cCpuNum - 1;
            do {
                if (lastId == mpCpuDatas[i]->mCpuId) {
                    isUsed = TRUE;
                    break;
                }
            } while (--i >= 0);

            if (!isUsed) {
                break;
            }
        } while (--lastId > 0);
    } else if (weakestId == cpuNum - 2) {
        lastId = cpuNum - 1;
    } else {
        lastId = weakestId + RPUtlRand::Rand(cpuNum - 1 - weakestId) + 1;
    }

    mpCpuDatas[cTrainer]->SetCpuId(lastId);

    index = mpCpuDatas[cTrainer]->mCpuIndex;
    pMiddleDB->SetCurrentIndex(index);
    mpCpuIcons[cTrainer] = new RPSysKokeshiIcon(&info);
    pMiddleDB->SetCurrentIndex(index);
    mpCpuColorIcons[cTrainer] = new RPSysKokeshiIcon(&colorInfo);

    // Avatars. The last group is the shades, which have no Mii
    i = cGroupNum - 1;
    do {
        if (i == cGroupNum - 1) {
            j = cPlayerNum - 1;
            do {
                RPTnsAvatar* pAvatar = new RPTnsAvatar(NULL, mpPlayerDatas[i]);
                mpPlayerAvatars[i][j] = pAvatar;
                pAvatar->mRate = 0.0f;
                pAvatar->mIsDark = TRUE;
            } while (--j >= 0);
        } else {
            SetAvatarInfo(&info, mpPlayerIcons[i]);

            j = cPlayerNum - 1;
            do {
                mpPlayerAvatars[i][j] =
                    new RPTnsAvatar(&info, mpPlayerDatas[i]);
            } while (--j >= 0);
        }
    } while (--i >= 0);

    i = cCpuMax - 1;
    do {
        SetAvatarInfo(&info, mpCpuIcons[i]);
        mpCpuAvatars[i] = new RPTnsAvatar(&info, mpCpuDatas[i]);
    } while (--i >= 0);
}

/**
 * @brief Creates everything for a training game: one avatar per player, and the
 * trainer, who is the strongest CPU
 */
void RPTnsMiiManager::CreateTraining() {
    int i = cGroupNum - 1;
    do {
        mpPlayerDatas[i] = new RPTnsPlayerData();
    } while (--i >= 0);

    mpCpuDatas[cTrainer] = new RPTnsPlayerData();

    RPSysKokeshiGenInfo info;
    info.SetWidth(128);
    info.SetHeight(128);
    info.SetOverSampling(true);
    info.SetIconBGType(RFLIconBG_Direct);
    info.SetIconView(RPSysKokeshiManager::cIconView_Front);
    info.SetGenType(RPSysKokeshiManager::cGenType_Player);

    info.SetPlayerNo(0);
    mpPlayerIcons[0] = new RPSysKokeshiIcon(&info);
    info.SetPlayerNo(1);
    mpPlayerIcons[1] = new RPSysKokeshiIcon(&info);
    info.SetPlayerNo(2);
    mpPlayerIcons[2] = new RPSysKokeshiIcon(&info);
    info.SetPlayerNo(3);
    mpPlayerIcons[3] = new RPSysKokeshiIcon(&info);

    RPSysMiddleDB* pMiddleDB =
        RPSportsBaseScene::GetInstance()->GetCpuData()->GetMiddleDB();

    RPSysKokeshiLocation location;
    location.SetDataSource(RFLDataSource_Middle);
    location.SetMiddleDB(pMiddleDB);

    info.SetLocation(location);
    info.SetGenType(RPSysKokeshiManager::cGenType_Friend);

    // MATCH: The result is not used
    RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();

    mpCpuDatas[cTrainer]->SetCpuId(0);
    pMiddleDB->SetCurrentIndex(mpCpuDatas[cTrainer]->mCpuIndex);
    mpCpuIcons[cTrainer] = new RPSysKokeshiIcon(&info);

    i = cPlayerNum - 1;
    do {
        SetAvatarInfo(&info, mpPlayerIcons[i]);
        mpPlayerAvatars[i][0] = new RPTnsAvatar(&info, mpPlayerDatas[i]);
    } while (--i >= 0);

    SetAvatarInfo(&info, mpCpuIcons[cTrainer]);
    mpCpuAvatars[cTrainer] = new RPTnsAvatar(&info, mpCpuDatas[cTrainer]);
}

/**
 * @brief Finds a CPU that is not in use: first the given one, then the weaker
 * ones, then the stronger ones
 *
 * @param id ID of the first CPU to try
 * @param pUsed IDs of the CPUs in use
 * @param num Number of CPUs in use
 *
 * @return ID of the CPU, 0 when all are in use
 */
int RPTnsMiiManager::FindCpu(int id, const int* pUsed, int num) const {
    int cpuNum = RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();
    const int* pEnd = pUsed + num;
    int i = id;

    while (Contains(pUsed, pEnd, i)) {
        i++;

        if (i >= cpuNum) {
            int stronger = id - 1;
            if (stronger < 0) {
                return 0;
            }

            while (Contains(pUsed, pEnd, stronger)) {
                stronger--;
                if (stronger < 0) {
                    return 0;
                }
            }

            return stronger;
        }
    }

    return i;
}

/**
 * @brief Finds a CPU that is not in use: first a random one, then the ones with
 * a higher index, then the ones with a lower index
 *
 * @param pUsed Indices of the CPUs in use
 * @param num Number of CPUs in use
 *
 * @return Index of the CPU, 0 when all are in use
 */
int RPTnsMiiManager::FindRandomCpu(const int* pUsed, int num) const {
    int cpuNum = RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();
    int start = RPUtlRand::Rand(cpuNum);
    const int* pEnd = pUsed + num;
    int cpu = start;

    while (Contains(pUsed, pEnd, cpu)) {
        cpu++;

        if (cpu >= cpuNum) {
            int lower = start - 1;
            if (lower < 0) {
                return 0;
            }

            while (Contains(pUsed, pEnd, lower)) {
                lower--;
                if (lower < 0) {
                    return 0;
                }
            }

            return lower;
        }
    }

    return cpu;
}

/**
 * @brief Loads the resources of every avatar and icon
 */
void RPTnsMiiManager::LoadResource() {
    if (RPTnsConfig::GetInstance()->GetGameMode() ==
        RPTnsConfig::EGameMode_Vs) {
        LoadResourceVs();
    } else {
        LoadResourceTraining();
    }
}

/**
 * @brief Loads the avatars and icons of a match
 */
void RPTnsMiiManager::LoadResourceVs() {
    EGG::Archive* pArchive =
        RP_GET_INSTANCE(RPSysResourceManager)->GetKokeshiArchive();
    void* pData = RPUtlGameResourceMgr::instance()->GetFile(
        "G3D/ava_head.brres", RPUtlGameResourceMgr::EArchive_GameCommon);

    // Models of the shades: a plain head, the male body and round hands
    RPGrpModelResManager* pModelResMgr = RPGrpModelResManager::GetCurrent();

    RPGrpHandle handle =
        pModelResMgr->CreateData(RPGrpModelResManager::Type_ResFile, pData);
    RPGrpHandle headHandle = pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResMdl,
        pModelResMgr->GetPtr(RPGrpModelResManager::Type_ResMdl, handle, 0));

    pData = RPSysResourceManager::GetFileFromArchive(
        pArchive, RP_GET_INSTANCE(RPSysKokeshiManager)
                      ->GetBodyManager()
                      ->GetBodyFileName(BODY_TYPE, RFLSex_Male));
    handle =
        pModelResMgr->CreateData(RPGrpModelResManager::Type_ResFile, pData);
    RPGrpHandle bodyHandle = pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResMdl,
        pModelResMgr->GetPtr(RPGrpModelResManager::Type_ResMdl, handle, 0));

    pData = RPSysResourceManager::GetFileFromArchive(
        pArchive, RP_GET_INSTANCE(RPSysKokeshiManager)
                      ->GetHandFileName(RPSysKokeshiManager::cHandType_Sphere));
    handle =
        pModelResMgr->CreateData(RPGrpModelResManager::Type_ResFile, pData);
    RPGrpHandle handHandle = pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResMdl,
        pModelResMgr->GetPtr(RPGrpModelResManager::Type_ResMdl, handle, 0));

    // Players and shades
    int i = cGroupNum - 1;
    do {
        int j = cPlayerNum - 1;
        do {
            if (i == cGroupNum - 1) {
                RPGrpModel* pHead =
                    RPGrpModel::Construct(headHandle, 2, 0, 0x100);
                RPGrpModel* pBody =
                    RPGrpModel::Construct(bodyHandle, 2, 0, 0x100);
                RPGrpModel* pHand =
                    RPGrpModel::Construct(handHandle, 2, 0, 0x100);

                RP_GET_INSTANCE(RPSysKokeshiManager)
                    ->SetMatTevColorEffect(pHead, 0, SHADE_R, SHADE_G, SHADE_B);
                RP_GET_INSTANCE(RPSysKokeshiManager)
                    ->SetMatTevColorEffect(pBody, 0, SHADE_R, SHADE_G, SHADE_B);
                RP_GET_INSTANCE(RPSysKokeshiManager)
                    ->SetMatTevColorEffect(pHand, 0, SHADE_R, SHADE_G, SHADE_B);

                mpPlayerAvatars[i][j]->mpPlayer =
                    RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(j);
                mpPlayerAvatars[i][j]->SetModel(pHead, pBody, pHand);
                mpPlayerAvatars[i][j]->LoadResource(NULL);
            } else {
                RPSysKokeshiOverloadInfo info(
                    RPSysKokeshiManager::cClothesType_Favorite);
                mpPlayerAvatars[i][j]->mpPlayer =
                    RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(j);
                mpPlayerAvatars[i][j]->LoadResource(&info);
            }
        } while (--j >= 0);

        if (mpPlayerIcons[i] != NULL) {
            mpPlayerIcons[i]->LoadResource();
        }
        if (mpPlayerColorIcons[i] != NULL) {
            mpPlayerColorIcons[i]->LoadResource();
        }
    } while (--i >= 0);

    // CPUs. RPTnsPlayer::SetAvatar sets their real player later
    i = cCpuMax - 1;
    do {
        RPSysKokeshiOverloadInfo info(
            RPSysKokeshiManager::cClothesType_Favorite);
        mpCpuAvatars[i]->mpPlayer =
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(0);
        mpCpuAvatars[i]->LoadResource(&info);

        if (mpCpuIcons[i] != NULL) {
            mpCpuIcons[i]->LoadResource();
        }
        if (mpCpuColorIcons[i] != NULL) {
            mpCpuColorIcons[i]->LoadResource();
        }
    } while (--i >= 0);
}

/**
 * @brief Loads the avatars and icons of a training game
 */
void RPTnsMiiManager::LoadResourceTraining() {
    int i = cPlayerNum - 1;
    do {
        RPSysKokeshiOverloadInfo info(
            RPSysKokeshiManager::cClothesType_Favorite);
        // MATCH: Not used, a guess that sets the order of the loop pointers
        int player = mpPlayerDatas[i]->GetPlayer();

        mpPlayerAvatars[i][0]->mpPlayer =
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(i);
        mpPlayerAvatars[i][0]->LoadResource(&info);

        if (mpPlayerIcons[i] != NULL) {
            mpPlayerIcons[i]->LoadResource();
        }
    } while (--i >= 0);

    RPSysKokeshiOverloadInfo info(RPSysKokeshiManager::cClothesType_Favorite);
    mpCpuAvatars[cTrainer]->mpPlayer =
        RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(0);
    mpCpuAvatars[cTrainer]->LoadResource(&info);

    if (mpCpuIcons[cTrainer] != NULL) {
        mpCpuIcons[cTrainer]->LoadResource();
    }
}

/**
 * @brief Gives the players their data and resets every avatar
 */
void RPTnsMiiManager::Reset() {
    mpPlayerDatas[0]->SetPlayer(0, mpPlayerIcons[0]);
    mpPlayerDatas[1]->SetPlayer(1, mpPlayerIcons[1]);
    mpPlayerDatas[2]->SetPlayer(2, mpPlayerIcons[2]);
    mpPlayerDatas[3]->SetPlayer(3, mpPlayerIcons[3]);

    int i = cGroupNum - 1;
    do {
        int j = cPlayerNum - 1;
        do {
            if (mpPlayerAvatars[i][j] != NULL) {
                mpPlayerAvatars[i][j]->Reset();
            }
        } while (--j >= 0);
    } while (--i >= 0);

    i = cCpuMax - 1;
    do {
        if (mpCpuAvatars[i] != NULL) {
            mpCpuAvatars[i]->Reset();
        }
    } while (--i >= 0);
}

/**
 * @brief Gets the CPU of this match that is one step weaker than the given one
 * @details The weakest CPU of all gets the one that is one step stronger. When
 * none of the eight CPUs has that rank, the result is the same CPU again.
 *
 * @param[out] pSet Avatar, data and icons of the CPU
 * @param cpu Number of the CPU, 0 to 7
 */
void RPTnsMiiManager::GetNextCpu(CpuSet* pSet, int cpu) {
    int num = RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();

    const RPTnsPlayerData* pData = GetCpuData(cpu);
    if (pData == NULL) {
        pSet->pAvatar = mpCpuAvatars[cTrainer];
        pSet->pData = mpCpuDatas[cTrainer];
        pSet->pIcon = mpCpuIcons[cTrainer];
        pSet->pColorIcon = mpCpuColorIcons[cTrainer];
        return;
    }

    int next = pData->mCpuId + 1;
    if (next >= num) {
        next = num - 2;
    }

    int i = cCpuNum - 1;
    do {
        pData = GetCpuData(i);
        if (pData == NULL) {
            pSet->pAvatar = mpCpuAvatars[cTrainer];
            pSet->pData = mpCpuDatas[cTrainer];
            pSet->pIcon = mpCpuIcons[cTrainer];
            pSet->pColorIcon = mpCpuColorIcons[cTrainer];
            return;
        }

        if (next == pData->mCpuId) {
            pSet->pAvatar = GetCpuAvatar(i);
            pSet->pData = GetCpuData(i);
            pSet->pIcon = GetCpuIcon(i);
            pSet->pColorIcon = GetCpuColorIcon(i);
            return;
        }
    } while (--i >= 0);

    pSet->pAvatar = GetCpuAvatar(cpu);
    pSet->pData = GetCpuData(cpu);
    pSet->pIcon = GetCpuIcon(cpu);
    pSet->pColorIcon = GetCpuColorIcon(cpu);
}

/**
 * @brief Gets an avatar of a player
 * @details In a training game, only the avatars for player 0 exist, and no
 * shades. In place of a missing one, the result is the avatar that looks like
 * player 0.
 *
 * @param group Player that the avatar looks like, or 4 for a shade
 * @param player Player that uses the avatar
 */
RPTnsAvatar* RPTnsMiiManager::GetPlayerAvatar(int group, int player) const {
    if (mpPlayerAvatars[group][player] != NULL) {
        return mpPlayerAvatars[group][player];
    }

    return mpPlayerAvatars[0][0];
}

RPTnsAvatar* RPTnsMiiManager::GetCpuAvatar(int cpu) const {
    if (mpCpuAvatars[cpu] != NULL) {
        return mpCpuAvatars[cpu];
    }

    return mpCpuAvatars[cTrainer];
}

RPTnsPlayerData* RPTnsMiiManager::GetPlayerData(int player) const {
    return mpPlayerDatas[player];
}

RPTnsPlayerData* RPTnsMiiManager::GetCpuData(int cpu) const {
    if (mpCpuDatas[cpu] != NULL) {
        return mpCpuDatas[cpu];
    }

    return mpCpuDatas[cTrainer];
}

RPSysKokeshiIcon* RPTnsMiiManager::GetPlayerIcon(int player) const {
    return mpPlayerIcons[player];
}

RPSysKokeshiIcon* RPTnsMiiManager::GetCpuIcon(int cpu) const {
    if (mpCpuIcons[cpu] != NULL) {
        return mpCpuIcons[cpu];
    }

    return mpCpuIcons[cTrainer];
}

RPSysKokeshiIcon* RPTnsMiiManager::GetPlayerColorIcon(int player) const {
    return mpPlayerColorIcons[player];
}

RPSysKokeshiIcon* RPTnsMiiManager::GetCpuColorIcon(int cpu) const {
    if (mpCpuColorIcons[cpu] != NULL) {
        return mpCpuColorIcons[cpu];
    }

    return mpCpuColorIcons[cTrainer];
}
