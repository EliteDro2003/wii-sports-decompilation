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
 * @brief Rounds the skill of a CPU: to hundreds from 1000 on, to tens from 100
 * on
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
 * @brief Gets the skill of a CPU (0-2000) from its difficulty (0-1)
 */
static inline int GetCpuSkill(f32 difficulty) {
    return RoundSkill(
        0.5f + 2000.0f * nw4r::math::FSqrt(difficulty *
                                           (difficulty * difficulty)));
}

RPTnsPlayerData::~RPTnsPlayerData() {}

RPTnsPlayerData::RPTnsPlayerData()
    : mPlayer(0),
      mpName(L"\x306A\x306A\x3057"), // "Nanashi" (no name)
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

/**
 * @brief Loads the data of a human from RPSportsPlayerMgr
 *
 * @details A player number that does not take part gets random values.
 *
 * @param player Player number (0-3)
 * @param pIcon Icon of the player's Mii, for the name
 */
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
            2400.0f * RPUtlRand::RandF();
        mChannel = -1;
    }
}

/**
 * @brief Makes this the data of a CPU
 *
 * @param index Index in RPSportsCpuData
 */
void RPTnsPlayerData::SetCpu(int index) {
    SetCpuId(RPSportsBaseScene::GetInstance()
                 ->GetCpuData()
                 ->GetCpu(index)
                 ->GetTnsId());
}

/**
 * @brief Makes this the data of the CPU that suits a difficulty
 *
 * @details The skill comes from the exact difficulty, not from the rank of the
 * CPU.
 *
 * @param difficulty Difficulty (0-1), where 1 is the strongest CPU
 */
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

/**
 * @brief Makes this the data of the CPU with a rank
 *
 * @param id Rank in tennis. 0 is the strongest CPU
 */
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

/**
 * @brief Allows one update of the difficulty and the skill, after a game
 */
void RPTnsPlayerData::SetPlayed() {
    mIsChangeDifficulty = TRUE;
    mIsChangeSkill = TRUE;
}

/**
 * @brief Updates the difficulty after a game, and saves it for the player
 *
 * @details The result changes the success rate, and the difficulty goes 20% of
 * the way to it.
 *
 * @param result 1/3 to 1 for a won game, where 1 is a game without a point for
 * the losers. Negative for a lost game
 */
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

/**
 * @brief Takes 5% of the skill away after a game, before AddSkill adds the
 * result
 */
void RPTnsPlayerData::UpdateSkill() {
    if (mIsChangeSkill) {
        mIsChangeSkill = FALSE;
        mSkill *= 0.95f;
    }
}

void RPTnsPlayerData::AddSkill(f32 value) {
    mSkill += value;
}

/**
 * @brief Gets the bit of the player's controller, or 0 for a CPU
 */
u32 RPTnsPlayerData::GetChannelMask() const {
    return mChannel >= 0 ? 1 << mChannel : 0;
}
