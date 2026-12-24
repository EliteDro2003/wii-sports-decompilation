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
    pInfo->SetBodyType(2);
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
 * @brief Constructor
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

void RPTnsMiiManager::CreateVs() {
    s32 i;
    int j;
    i = cGroupNum - 1;
    do {
        mpPlayerDatas[i] = new RPTnsPlayerData();
    } while (--i >= 0);

    i = cCpuMax - 1;
    do {
        mpCpuDatas[i] = new RPTnsPlayerData();
    } while (--i >= 0);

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

    // The two CPUs of each pair are next to each other here
    int ids[cCpuMax];
    int indices[cCpuMax];

    // TODO Not matching: 4 instructions, no other difference. The original sets
    // the walking pointers to the even entries first and copies them into the
    // bases of the odd entries (pIndices, pIds). Ours sets the bases first and
    // copies them into the walking pointers: the optimizer moves the two
    // assignments out of the loop before it creates the walking pointers.
    // It does not when the block with the loop's exit test is not the last one
    // of the loop (tested with a dead statement after an "if (i >= cPlayerNum)
    // break;"). Then the start is the original's, registers included, but the
    // three ids / indices arguments become copies of pIds and pIndices. A BOOL
    // set in an if before the branches brings those back too, but costs five
    // instructions. A form that does both for free is not known.
    // Arrays of pairs are ruled out: each array has 9 ints on the stack.
    // Without the pointers there is one base per store in each branch and one
    // for the reads: five copies. No index type or operand order joins them.
    // What the rest depends on, each measured on 2026-12-24:
    // - do-while: in a for or while loop the back end merges the odd counter
    //   into the even one (see "Merged loop counters" in docs/matching.md).
    // - s32 for i: with int, the even entries get no walking pointers.
    // - num is declared before the store to ids[i * 2]: it puts the odd counter
    //   before the pointer to ids.
    // - The u32 cast: without it the address of indices[num] is kept in a
    //   register from the stores to the reads. The original type is unknown.
    int index;

    i = 0;
    do {
        RPTnsPlayerData* pData = mpCpuDatas[i];
        int partner = i + cPlayerNum;
        RPTnsPlayerData* pPartner = mpCpuDatas[partner];
        int* pIndices = indices;
        int* pIds = ids;

        if (i < RPTnsConfig::GetInstance()->GetPlayerNum()) {
            pData->SetCpuDifficulty(RPSportsPlayerMgr::GetInstance()
                                        ->GetPlayer(i)
                                        ->GetTnsDifficulty());
            indices[i * 2] = pData->mCpuIndex;

            s32 num = i * 2 + 1;
            ids[i * 2] = pData->mCpuId;

            pIds[num] = FindCpu(ids[i * 2], ids, num);
            pPartner->SetCpuId(pIds[num]);
            pIndices[num] = pPartner->mCpuIndex;
        } else {
            indices[i * 2] = FindRandomCpu(indices, i * 2);
            pData->SetCpu(indices[i * 2]);

            s32 num = i * 2 + 1;
            ids[i * 2] = pData->mCpuId;

            pIds[num] = FindCpu(ids[i * 2], ids, num);
            pPartner->SetCpuId(pIds[num]);
            pIndices[num] = pPartner->mCpuIndex;
        }

        pMiddleDB->SetCurrentIndex(indices[i * 2]);
        mpCpuIcons[i] = new RPSysKokeshiIcon(&info);
        pMiddleDB->SetCurrentIndex(indices[i * 2]);
        mpCpuColorIcons[i] = new RPSysKokeshiIcon(&colorInfo);

        pMiddleDB->SetCurrentIndex(pIndices[(u32)(i * 2 + 1)]);
        mpCpuIcons[partner] = new RPSysKokeshiIcon(&info);
        pMiddleDB->SetCurrentIndex(pIndices[(u32)(i * 2 + 1)]);
        mpCpuColorIcons[partner] = new RPSysKokeshiIcon(&colorInfo);

        i++;
    } while (i < cPlayerNum);

    // The trainer is stronger than every CPU, if possible
    int max = 0;
    i = cCpuNum - 1;
    do {
        if (mpCpuDatas[i]->mCpuId > max) {
            max = mpCpuDatas[i]->mCpuId;
        }
    } while (--i >= 0);

    int trainer;
    if (max == cpuNum - 1) {
        trainer = cpuNum - 2;
        do {
            BOOL isUsed = FALSE;
            i = cCpuNum - 1;
            do {
                if (trainer == mpCpuDatas[i]->mCpuId) {
                    isUsed = TRUE;
                    break;
                }
            } while (--i >= 0);

            if (!isUsed) {
                break;
            }
        } while (--trainer > 0);
    } else if (max == cpuNum - 2) {
        trainer = cpuNum - 1;
    } else {
        trainer = max + RPUtlRand::Rand(cpuNum - 1 - max) + 1;
    }

    mpCpuDatas[cTrainer]->SetCpuId(trainer);

    index = mpCpuDatas[cTrainer]->mCpuIndex;
    pMiddleDB->SetCurrentIndex(index);
    mpCpuIcons[cTrainer] = new RPSysKokeshiIcon(&info);
    pMiddleDB->SetCurrentIndex(index);
    mpCpuColorIcons[cTrainer] = new RPSysKokeshiIcon(&colorInfo);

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

int RPTnsMiiManager::FindCpu(int cpu, const int* pUsed, int num) const {
    int cpuNum = RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();
    const int* pEnd = pUsed + num;
    int i = cpu;

    while (Contains(pUsed, pEnd, i)) {
        i++;

        if (i >= cpuNum) {
            int weaker = cpu - 1;
            if (weaker < 0) {
                return 0;
            }

            while (Contains(pUsed, pEnd, weaker)) {
                weaker--;
                if (weaker < 0) {
                    return 0;
                }
            }

            return weaker;
        }
    }

    return i;
}

int RPTnsMiiManager::FindRandomCpu(const int* pUsed, int num) const {
    int cpuNum = RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();
    int start = RPUtlRand::Rand(cpuNum);
    const int* pEnd = pUsed + num;
    int cpu = start;

    while (Contains(pUsed, pEnd, cpu)) {
        cpu++;

        if (cpu >= cpuNum) {
            int weaker = start - 1;
            if (weaker < 0) {
                return 0;
            }

            while (Contains(pUsed, pEnd, weaker)) {
                weaker--;
                if (weaker < 0) {
                    return 0;
                }
            }

            return weaker;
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

void RPTnsMiiManager::LoadResourceVs() {
    EGG::Archive* pArchive =
        RP_GET_INSTANCE(RPSysResourceManager)->GetKokeshiArchive();
    void* pData = RPUtlGameResourceMgr::instance()->GetFile(
        "G3D/ava_head.brres", RPUtlGameResourceMgr::EArchive_GameCommon);

    // Models of the dark avatars
    RPGrpModelResManager* pModelResMgr = RPGrpModelResManager::GetCurrent();

    RPGrpHandle handle =
        pModelResMgr->CreateData(RPGrpModelResManager::Type_ResFile, pData);
    RPGrpHandle headHandle = pModelResMgr->CreateData(
        RPGrpModelResManager::Type_ResMdl,
        pModelResMgr->GetPtr(RPGrpModelResManager::Type_ResMdl, handle, 0));

    pData = RPSysResourceManager::GetFileFromArchive(
        pArchive, RP_GET_INSTANCE(RPSysKokeshiManager)
                      ->GetBodyManager()
                      ->GetBodyFileName(2, RFLSex_Male));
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
                    ->SetMatTevColorEffect(pHead, 0, 70, 70, 90);
                RP_GET_INSTANCE(RPSysKokeshiManager)
                    ->SetMatTevColorEffect(pBody, 0, 70, 70, 90);
                RP_GET_INSTANCE(RPSysKokeshiManager)
                    ->SetMatTevColorEffect(pHand, 0, 70, 70, 90);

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

// TODO Not matching, 4 lines: the original keeps this + 0xC and loads
// the icon at offset 0x78, here the pointer is this + 0x84. Without the
// reference the offset is right, but the registers of the loop pointers differ.
// The optimizer makes the pointers in the order in which this[i * 4] and the
// others first appear in the loop. The original makes the one for the icons
// first, so the loop named an array of icons or data at [i] before the avatar,
// in a way that leaves no code. Without the reference it matches with an unused
// result of an inline getter there, on the icon or on the data:
//     int player = mpPlayerDatas[i]->GetPlayer();
// The first removal of dead code takes only the local, and the value that the
// getter returned stays until after the pointers are made. The original line is
// unknown and this one does nothing, so it is not used here. Reading the member
// directly, a second counter, and references or pointers to the icon, avatar and
// data in every order do not work.
void RPTnsMiiManager::LoadResourceTraining() {
    int i = cPlayerNum - 1;
    do {
        RPSysKokeshiOverloadInfo info(
            RPSysKokeshiManager::cClothesType_Favorite);
        RPSysKokeshiIcon*& rIcon = mpPlayerIcons[i];
        mpPlayerAvatars[i][0]->mpPlayer =
            RPTnsMain::GetInstance()->GetPlayerManager()->GetPlayer(i);
        mpPlayerAvatars[i][0]->LoadResource(&info);

        if (rIcon != NULL) {
            rIcon->LoadResource();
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
