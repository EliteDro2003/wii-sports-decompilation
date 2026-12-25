#include <Pack/RPSports/RPBoxScene/RPBoxMiiManager.h>

#include <Pack/RPGraphics/RPGrpModel.h>
#include <Pack/RPGraphics/RPGrpModelAnm.h>
#include <Pack/RPGraphics/RPGrpModelRecord.h>
#include <Pack/RPGraphics/RPGrpModelResManager.h>
#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBoxScene/RPBoxMain.h>
#include <Pack/RPSports/RPBoxScene/RPBoxReplay.h>
#include <Pack/RPSports/RPBoxScene/RPBoxScene.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytSkillGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility/RPUtlRandom.h>

// NOTE: The names of the tables are guesses.

//! Animations in box_avatarC0.brres
static const char* sAvatarAnmNames[] = {
    "box_wait1R",      "box_down1R",      "box_down2R",      "box_pose_waitR",
    "box_pose_walkR",  "box_c_nobR",      "box_c_waitR",     "box_c_weaveR",
    "box_c_shadowR",   "box_c_throw1_cR", "box_c_throw1_1R", "box_c_throw1_2R",
    "box_c_throw1_1L", "box_c_throw1_2L", "box_c_throw2_L",  "box_c_throw2_R"};
//! Animations in box_punch.brres
static const char* sPunchAnmNames[] = {
    "box_punch_jab_R",        "box_punch_straight_l_R",
    "box_punch_straight_r_R", "box_punch_upper_l_R",
    "box_punch_upper_r_R",    "box_punch_hook_l_R",
    "box_punch_hook_r_R",     "box_punch_jab_L",
    "box_punch_straight_l_L", "box_punch_straight_r_L",
    "box_punch_upper_l_L",    "box_punch_upper_r_L",
    "box_punch_hook_l_L",     "box_punch_hook_r_L"};

static const int AVATAR_ANM_NUM = ARRAY_SIZE(sAvatarAnmNames);
static const int ANM_NUM = AVATAR_ANM_NUM + ARRAY_SIZE(sPunchAnmNames);

//! Skill level that meets the champion
static u16 sMaxLevel = 1500;
//! Skill level that meets any opponent, after the champion is beaten
static u16 sChampionLevel = 1600;
//! Largest random addition to the skill level
static u16 sLevelRange = 50;

// MATCH: The linker strips this function. Its place in the file sets the order
// of the constants. Its name and its body are guesses.
f32 RPBoxMiiManager_GetLevelRange() {
    return static_cast<f32>(sLevelRange) / sMaxLevel;
}

bool RPBoxMiiManager::IsChampion(u8 i) {
    return mEntries[i].cpu == CPU_CHAMPION;
}

/**
 * @brief Tests whether the left hand is the main hand of a character
 */
BOOL RPBoxMiiManager::IsLeftHanded(u8 i) {
    s16 cpu = mEntries[i].cpu;
    if (cpu == -1) {
        return RPSportsPlayerMgr::GetInstance()->GetPlayer(i)->GetHandPrimary();
    }
    return RPBoxScene::GetInstance()
               ->GetCpuData()
               ->GetCpu(static_cast<u16>(cpu))
               ->GetBoxHand() == 1;
}

/**
 * @brief Gets the Boxing number of a CPU character
 *
 * @param i Index of the character
 * @return Number, from 0 for the best one, or -1 for a player
 */
s16 RPBoxMiiManager::GetBoxId(u8 i) {
    if (mEntries[i].cpu != -1) {
        return RPBoxScene::GetInstance()
            ->GetCpuData()
            ->GetCpu(mEntries[i].cpu)
            ->GetBoxId();
    }
    return -1;
}

/**
 * @brief Gets the index of a CPU character in RPSportsCpuData
 *
 * @param i Index of the character
 * @return Index, or -1 for a player
 */
s16 RPBoxMiiManager::GetCpu(u8 i) {
    return mEntries[i].cpu;
}

const wchar_t* RPBoxMiiManager::GetName(u8 i) {
    if (mEntries[i].flags & EFlag_Player) {
        return mEntries[i].pKokeshi->GetName();
    }
    return RPBoxScene::GetInstance()
        ->GetCpuData()
        ->GetCpu(static_cast<u16>(mEntries[i].cpu))
        ->GetName();
}

/**
 * @brief Gets the skill level that the skill graph shows for a player
 */
f32 RPBoxMiiManager::GetSkillLevel(int player) {
    RPSportsLytSkillGraph* pGraph =
        RPBoxScene::GetInstance()->GetLytSkillGraph();
    if (pGraph == NULL) {
        return 0.0f;
    }
    return pGraph->GetSkillLevel(player);
}

/**
 * @brief Gives the models of a character to a boxer
 * @details The body gets one of the two records, in turn.
 *
 * @param i Index of the character
 * @param[out] ppModels RPBoxGlove::EModel. Only the head, the body and the two
 * hands are set.
 */
void RPBoxMiiManager::GetModels(u8 i, RPGrpModel** ppModels) {
    ppModels[0] = mEntries[i].pKokeshi->GetHeadModel();
    ppModels[1] = mEntries[i].pKokeshi->GetBodyModel();
    ppModels[4] = mEntries[i].pKokeshi->GetLeftHandModel();
    ppModels[5] = mEntries[i].pKokeshi->GetRightHandModel();

    ppModels[1]->SetRecord(mpRecords[mRecordIndex]);
    mpRecords[mRecordIndex]->Clear();

    mRecordIndex++;
    if (mRecordIndex >= 2) {
        mRecordIndex = 0;
    }
}

/**
 * @brief Clears the records of the bodies
 */
void RPBoxMiiManager::Reset() {
    mRecordIndex = 0;
    for (int i = 0; i < 2; i++) {
        mpRecords[i]->Clear();
    }
}

/**
 * @brief Loads the models and the animations, and creates the records
 */
void RPBoxMiiManager::LoadResource() {
    for (int i = 0; i < ENTRY_MAX; i++) {
        if (mEntries[i].flags & EFlag_Used) {
            RPSysKokeshiOverloadInfo info;
            info.SetClothesType((i == ENTRY_TRAINER) + 8);
            mEntries[i].pKokeshi->LoadResource(&info);
            mEntries[i].pKokeshi->ApplyLightTexture(0);

            mEntries[i].pKokeshi->GetHeadModel()->CreateBoundingInfo(
                RPGrpModel::BoundOption_Sphere);
            RPGrpModel* pBody = mEntries[i].pKokeshi->GetBodyModel();
            pBody->CreateBoundingInfo(RPGrpModel::BoundOption_Sphere);
            mEntries[i].pKokeshi->GetLeftHandModel()->CreateBoundingInfo(
                RPGrpModel::BoundOption_Sphere);
            mEntries[i].pKokeshi->GetRightHandModel()->CreateBoundingInfo(
                RPGrpModel::BoundOption_Sphere);

            RPGrpHandle avatarHandle =
                RPGrpModelResManager::GetCurrent()->CreateData(
                    RPGrpModelResManager::Type_ResFile,
                    RPBoxScene::GetCommonFile("G3D/box_avatarC0.brres"), 0);
            RPGrpHandle punchHandle =
                RPGrpModelResManager::GetCurrent()->CreateData(
                    RPGrpModelResManager::Type_ResFile,
                    RPBoxScene::GetCommonFile("G3D/box_punch.brres"), 0);

            pBody->GetModelAnm()->CreateBuffer(RPGrpModelAnm::Anm_Chr, ANM_NUM);
            for (int j = 0; j < AVATAR_ANM_NUM; j++) {
                pBody->GetModelAnm()->RegistFromResFile(
                    RPGrpModelAnm::Anm_Chr, j, avatarHandle,
                    sAvatarAnmNames[j]);
            }
            for (int j = AVATAR_ANM_NUM; j < ANM_NUM; j++) {
                pBody->GetModelAnm()->RegistFromResFile(
                    RPGrpModelAnm::Anm_Chr, j, punchHandle,
                    sPunchAnmNames[j - AVATAR_ANM_NUM]);
            }
        }
    }

    for (int i = 0; i < 2; i++) {
        mpRecords[i] =
            new RPGrpModelRecord(RPBoxReplay::FRAME_MAX,
                                 mEntries[0].pKokeshi->GetBodyModel());
        mpRecords[i]->Clear();
    }
}

/**
 * @brief Chooses the characters, and creates them with their icons
 */
void RPBoxMiiManager::Create() {
    RPSportsCpuData* pCpuData = RPBoxScene::GetInstance()->GetCpuData();
    int playerNum = RPSportsPlayerMgr::GetInstance()->GetPlayerNum();

    // Open the Miis of the CPU characters
    RPSysMiddleDBGenInfo dbInfo;
    RPSysAppMiiManager* pMiiManager =
        RP_GET_INSTANCE(RPSysResourceManager)->GetAppMiiManager();
    dbInfo.SetType(RFLMiddleDBType_UserSet);
    dbInfo.SetNum(pCpuData->GetNum() + 4);
    dbInfo.SetMiiManager(pMiiManager);
    mpMiddleDB = new RPSysMiddleDB(&dbInfo);

    RPSysKokeshiLocation location;
    location.SetDataSource(RFLDataSource_Middle);
    location.SetMiddleDB(mpMiddleDB);

    for (int i = 0; i < ENTRY_MAX; i++) {
        mEntries[i].flags = 0;
        mEntries[i].cpu = -1;

        RPSysKokeshiGenInfo info;
        info.SetViewNum(3);
        info.SetResolution(static_cast<RFLResolution>(0xE0));
        info.SetExpressionFlag(RFLExpFlag_Normal | RFLExpFlag_Blink);
        info.SetBodyType(7);

        // Entries that are neither a player nor the CPU stay unused
        if (i < playerNum) {
            info.SetGenType(RPSysKokeshiManager::cGenType_Player);
            info.SetPlayerNo(i);
            mEntries[i].flags |= EFlag_Player | EFlag_Used;
        } else if (i == ENTRY_OPPONENT) {
            // The opponent is as good as the player, or a little better
            mOpponentSkill = GetSkillLevel(0) / sMaxLevel;
            if (mOpponentSkill > 1.0f) {
                mOpponentSkill = 1.0f;
            }

            if (0.0f < mOpponentSkill && mOpponentSkill < 1.0f) {
                f32 skill = 0.0f;
                while (skill <= 0.0f || skill >= 1.0f) {
                    f32 range = static_cast<f32>(sLevelRange) / sMaxLevel;
                    f32 bonus = range * RPUtlRandom::getF32();
                    skill = mOpponentSkill + bonus;
                }
                mOpponentSkill = skill;
            }

            // The numbers go from 38 for the worst to 0 for the champion, who
            // needs the full skill
            mOpponentBoxId = 38.0f * (1.0f - mOpponentSkill);
            if (1.0f != mOpponentSkill && mOpponentBoxId == 0) {
                mOpponentBoxId = 1;
            }

            // Above that, a player that has beaten the champion meets anybody
            if (mOpponentBoxId == 0 && GetSkillLevel(0) >= sChampionLevel &&
                RPBoxScene::GetInstance()->GetMain()->IsDefeatChampion(0)) {
                mOpponentBoxId = 39.0f * RPUtlRandom::getF32();
            }

            mEntries[i].cpu =
                pCpuData->FindBox(static_cast<s16>(mOpponentBoxId))->GetIndex();
            mpMiddleDB->SetCurrentIndex(mEntries[i].cpu);
            info.SetGenType(RPSysKokeshiManager::cGenType_Friend);
            info.SetLocation(location);
            mEntries[i].flags |= EFlag_Used;
        } else if (i == ENTRY_TRAINER) {
            mEntries[i].cpu = CPU_CHAMPION;
            mpMiddleDB->SetCurrentIndex(mEntries[i].cpu);
            info.SetBodyType(8);
            info.SetGenType(RPSysKokeshiManager::cGenType_Friend);
            info.SetLocation(location);
            mEntries[i].flags |= EFlag_Used;
        }

        // The icon has the same Mii
        if (mEntries[i].flags & EFlag_Used) {
            mEntries[i].pKokeshi = new RPSysKokeshi(&info);

            RPSysKokeshiGenInfo iconInfo = mEntries[i].pKokeshi->GetGenInfo();
            iconInfo.SetGenType(RPSysKokeshiManager::cGenType_Direct);
            iconInfo.SetWidth(56);
            iconInfo.SetHeight(56);
            iconInfo.SetOverSampling(true);
            iconInfo.SetIconBGType(RFLIconBG_Direct);
            iconInfo.SetIconView(RPSysKokeshiManager::cIconView_Front);
            mEntries[i].pIcon = new RPSysKokeshiIcon(&iconInfo);
        }
    }

    mRecordIndex = 0;
}

RPBoxMiiManager::~RPBoxMiiManager() {}

RPBoxMiiManager::RPBoxMiiManager() : mpMiddleDB(NULL) {
    for (int i = 0; i < ENTRY_MAX; i++) {
        mEntries[i].pKokeshi = NULL;
        mEntries[i].pIcon = NULL;
    }
}
