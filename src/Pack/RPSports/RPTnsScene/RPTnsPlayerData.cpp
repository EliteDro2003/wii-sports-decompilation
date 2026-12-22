#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPSportsCommon.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsCpuData.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsLytSkillGraph.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPlayerMgr.h>
#include <Pack/RPSports/RPTnsScene/RPTnsConfig.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerData.h>
#include <Pack/RPUtility/RPUtlRand.h>

#include <nw4r/math.h>

/**
 * @brief Rounds a CPU skill level to the nearest ten, or hundred for a pro
 */
static inline int RoundSkill(int skill) {
    if (skill >= 1000) {
        skill += 50;
        skill -= skill % 100;
    } else if (skill >= 100) {
        skill += 5;
        skill -= skill % 10;
    }

    return skill;
}

/**
 * @brief Gets the skill level of a CPU from its difficulty (0-1)
 */
static inline int GetCpuSkill(f32 difficulty) {
    return RoundSkill(
        0.5f + 2000.0f * nw4r::math::FSqrt(difficulty *
                                           (difficulty * difficulty)));
}

RPTnsPlayerData::~RPTnsPlayerData() {}

RPTnsPlayerData::RPTnsPlayerData()
    : mPlayer(0),
      mpName(L"\x306A\x306A\x3057"),
      mpPro(L""),
      mHand(0),
      mSkill(0.0f),
      mDifficulty(0.0f),
      mSuccess(0.0f),
      mStartDifficulty(0.0f),
      mIsChangeDifficulty(FALSE),
      mIsChangeSkill(FALSE) {
    mChannel = -1;
    mCpuId = 0;
    mCpuIndex = 0;
}

void RPTnsPlayerData::SetPlayer(int player, RPSysKokeshiIcon* pIcon) {
    mPlayer = player;
    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(player);

    mpName = pIcon->GetName();
    mpPro = pPlayer->GetProString();
    mHand = pPlayer->GetHandPrimary();

    if (mPlayer < RPTnsConfig::GetInstance()->GetPlayerNum()) {
        RPSportsLytSkillGraph* pSkillGraph =
            RPSportsBaseScene::GetInstance()->GetLytSkillGraph();
        if (pSkillGraph != NULL) {
            mSkill = pSkillGraph->GetSkillLevel(mPlayer);
        }

        mSuccess = pPlayer->GetTnsSuccess();
        mDifficulty = pPlayer->GetTnsDifficulty();
        mStartDifficulty = mDifficulty;
        mChannel = RPSportsPlayerMgr::GetInstance()->GetChannel(mPlayer);
    } else {
        mStartDifficulty = mDifficulty = mSuccess = mSkill =
            2400.0f * RPUtlRand::GetFloat();
        mChannel = -1;
    }
}

void RPTnsPlayerData::SetCpu(int index) {
    SetCpuId(RPSportsBaseScene::GetInstance()
                 ->GetCpuData()
                 ->GetCpu(index)
                 ->GetTnsId());
}

void RPTnsPlayerData::SetCpuDifficulty(f32 difficulty) {
    int num = RPSportsBaseScene::GetInstance()->GetCpuData()->GetNum();
    int id = difficulty * num;
    if (id > num - 1) {
        id = num - 1;
    }

    SetCpuId(num - 1 - id);

    mSkill = GetCpuSkill(difficulty);
    mpPro = RPSportsPlayerMgr::GetInstance()->GetProString(mSkill);
}

void RPTnsPlayerData::SetCpuId(int id) {
    RPSportsCpuData* pCpuData = RPSportsBaseScene::GetInstance()->GetCpuData();
    int num = pCpuData->GetNum();

    mCpuId = id;
    RPSportsCpuData::Cpu* pCpu = pCpuData->FindTns(id);
    mCpuIndex = pCpu->GetIndex();
    mpName = pCpu->GetName();

    f32 difficulty = 1.0f - static_cast<f32>(id) / (num - 1);
    mSkill = GetCpuSkill(difficulty);
    mpPro = RPSportsPlayerMgr::GetInstance()->GetProString(mSkill);
    mHand = pCpu->GetTnsHand() == 1;
}

int RPTnsPlayerData::GetSkillInt(f32 skill) const {
    return skill;
}

const wchar_t* RPTnsPlayerData::GetProString() const {
    return mpPro;
}

void RPTnsPlayerData::SetPlayed() {
    mIsChangeDifficulty = TRUE;
    mIsChangeSkill = TRUE;
}

void RPTnsPlayerData::UpdateDifficulty(f32 result) {
    if (!mIsChangeDifficulty) {
        return;
    }

    mIsChangeDifficulty = FALSE;

    mSuccess += 0.1f * result;
    if (mSuccess > 1.1f) {
        mSuccess = 1.1f;
    } else if (mSuccess < 0.0f) {
        mSuccess = 0.0f;
    }

    mDifficulty += 0.2f * (mSuccess - mDifficulty);
    if (mDifficulty > 1.0f) {
        mDifficulty = 1.0f;
    }

    RPSportsPlayer* pPlayer =
        RPSportsPlayerMgr::GetInstance()->GetPlayer(mPlayer);
    pPlayer->SetTnsDifficulty(mDifficulty);
    pPlayer->SetTnsSuccess(mSuccess);
}

void RPTnsPlayerData::UpdateSkill() {
    if (mIsChangeSkill) {
        mIsChangeSkill = FALSE;
        mSkill *= 0.95f;
    }
}

void RPTnsPlayerData::AddSkill(f32 value) {
    mSkill += value;
}

u32 RPTnsPlayerData::GetChannelMask() const {
    return mChannel >= 0 ? 1 << mChannel : 0;
}
