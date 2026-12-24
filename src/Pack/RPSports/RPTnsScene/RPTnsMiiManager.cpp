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
    int i = cGroupNum - 1;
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

    // TODO Not matching: the original has two counters, one for even
    // and one for odd, and reads indices[odd] again at the end of the loop. Ours
    // computes odd from even and keeps the address of indices[odd]. With int*
    // copies of both arrays for the odd entries, 13 lines differ besides the
    // registers. Tried: a header counter for odd or for both, odd from even, even
    // from odd, pointers to the even entries, and the loop body or the two
    // branches in an inline member (about 110 forms on 2026-12-23). A second
    // round (about 200 forms and a match.py permute search) showed: a counter in
    // the header gives walking pointers, and an index computed from i gives base
    // plus index. But MWCC always turns odd into even + 1 when both exist, and the
    // original keeps them apart. A third round (about 480 forms): integer types,
    // separate counters, other ways to write i * 2 + 1, inline helpers for the
    // index, the partner and the icons, and pointers to the even entries. Best:
    // int* copies for the odd entries, the even ones as pairs ([i][0]) and
    // FindRandomCpu(indices, i * 2), 185 lines and 17 with registers masked. Only
    // a 16-bit even counter keeps odd apart, but it adds an extsh.
    // A fourth round (about 110 forms) read the original loop again: i steps by
    // 1, an odd counter (1, +2) and an even counter (0, +2) are only passed to
    // FindCpu and FindRandomCpu, the even entries are walking pointers, and the
    // odd entries are base plus (odd counter * 4). MWCC replaces the second of
    // two counters with the same step by the first plus 1, whatever their type
    // or place, unless it is still read after the loop. As a test only: with
    // "i = odd - 2" after the loop, header counters "odd += 2, even += 2",
    // int* copies of both arrays and "(u32)odd" as the odd index, the loop has
    // 4 lines left with registers masked (the address of indices[odd] is kept
    // for the reads, and one addi is in another place). An enum counter acts
    // like the u32 cast. Nothing that leaves no code keeps the counter alive:
    // unused locals, empty inline calls, expressions without effect, reuse of
    // the variable in other loops, num++ twice, other ways to set the start.
    // A fifth round (2026-12-24, about 90 small test functions and 16 forms
    // here) measured the rule. Of two counters with the same step, MWCC
    // removes the one with the larger start and reads it as the other plus the
    // difference. It keeps both only if the larger one is the variable of the
    // loop test, is read after the loop, or has a start that is not a known
    // constant (a value kept across an outer loop, a call result); or if the
    // steps differ. Types, declaration order, the order and place of the
    // increments, references, const pointers and inline helpers that take the
    // counter by reference change nothing. So the original read the odd
    // counter in a way none of these explain yet. As a test only: with
    // "i = odd - 2" after the loop, pIds[(u32)odd] and pIndices[(u32)odd] for
    // the stores and pIndices[(u32)(i * 2 + 1)] for the reads, every
    // instruction in the loop body is the original's; what is left is a
    // second offset counter and the order of the increments.
    int even = 0;
    for (i = 0; i < cPlayerNum; i++, even += 2) {
        int odd = i * 2 + 1;
        RPTnsPlayerData* pData = mpCpuDatas[i];
        int partner = i + cPlayerNum;
        RPTnsPlayerData* pPartner = mpCpuDatas[partner];

        if (i < RPTnsConfig::GetInstance()->GetPlayerNum()) {
            pData->SetCpuDifficulty(RPSportsPlayerMgr::GetInstance()
                                        ->GetPlayer(i)
                                        ->GetTnsDifficulty());
            indices[even] = pData->mCpuIndex;
            ids[even] = pData->mCpuId;

            ids[odd] = FindCpu(ids[even], ids, odd);
            pPartner->SetCpuId(ids[odd]);
            indices[odd] = pPartner->mCpuIndex;
        } else {
            indices[even] = FindRandomCpu(indices, even);
            pData->SetCpu(indices[even]);
            ids[even] = pData->mCpuId;

            ids[odd] = FindCpu(ids[even], ids, odd);
            pPartner->SetCpuId(ids[odd]);
            indices[odd] = pPartner->mCpuIndex;
        }

        pMiddleDB->SetCurrentIndex(indices[even]);
        mpCpuIcons[i] = new RPSysKokeshiIcon(&info);
        pMiddleDB->SetCurrentIndex(indices[even]);
        mpCpuColorIcons[i] = new RPSysKokeshiIcon(&colorInfo);

        pMiddleDB->SetCurrentIndex(indices[odd]);
        mpCpuIcons[partner] = new RPSysKokeshiIcon(&info);
        pMiddleDB->SetCurrentIndex(indices[odd]);
        mpCpuColorIcons[partner] = new RPSysKokeshiIcon(&colorInfo);
    }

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

    int index = mpCpuDatas[cTrainer]->mCpuIndex;
    pMiddleDB->SetCurrentIndex(index);
    mpCpuIcons[cTrainer] = new RPSysKokeshiIcon(&info);
    pMiddleDB->SetCurrentIndex(index);
    mpCpuColorIcons[cTrainer] = new RPSysKokeshiIcon(&colorInfo);

    i = cGroupNum - 1;
    do {
        if (i == cGroupNum - 1) {
            int j = cPlayerNum - 1;
            do {
                RPTnsAvatar* pAvatar = new RPTnsAvatar(NULL, mpPlayerDatas[i]);
                mpPlayerAvatars[i][j] = pAvatar;
                pAvatar->mRate = 0.0f;
                pAvatar->mIsDark = TRUE;
            } while (--j >= 0);
        } else {
            SetAvatarInfo(&info, mpPlayerIcons[i]);

            int j = cPlayerNum - 1;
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
// reference the registers of the loop pointers differ: the original sets up the
// icons first, then the avatars. Tried without effect: getters, helpers for the
// avatar and the icon, const pointers, other loops and an inner loop of one step.
// Without the reference it matches if the loop also mentions an array of icons or
// data at [i] before the avatar, in a way that the compiler drops late:
// "mpPlayerIcons[i] ? 1 : 0;" or "mpPlayerIcons[i] = mpPlayerIcons[i];". An unused
// local, an empty if and other forms of the icon test do not work. The original
// line is unknown, so it is not used here.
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
