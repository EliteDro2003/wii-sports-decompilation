#include <Pack/RPKernel/RPSysKokeshiGenInfo.h>
#include <Pack/RPKernel/RPSysKokeshiIcon.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSystem/RPSysSystem.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <egg/gfxe/eggDrawGX.h>

// MATCH: The functions are written in reverse address order (-inline deferred).

//! Skill level from which a player is a professional
static const f32 PRO_SKILL_LEVEL = 1000.0f;
//! Number of points in the skill graph of the save data
static const int SKILL_POINT_NUM = 49;

//! Shown when a player is not a pro
static wchar_t sEmptyString[4];

typedef RPSportsPlayerData::ESport ESport;
typedef RPSportsPlayerData::EGame EGame;

/**
 * @brief Gets the training game that is being played
 */
static inline EGame GetGame() {
    return static_cast<EGame>(RPSportsStaticMem::instance()->mGame);
}

RPSportsPlayer::RPSportsPlayer()
    : mSport(0),
      mpSysPlayer(NULL),
      mpIcon(NULL),
      mIndex(0),
      mUnk14(0),
      mpInitData(NULL),
      mpGuestData(NULL),
      mIsNewMedal(0),
      mIsNewRecord(0),
      mFirstChampion(0),
      mIsPerfectGame(false) {
    mBoxValue1 = 0;
    mBoxValue2 = 0;

    for (int i = 0; i < 10; i++) {
        mHasHoleInOne[i] = 0;
    }

    for (int i = 0; i < 5; i++) {
        mNewMedalLevel[i] = 0;
    }
}

RPSportsPlayer::~RPSportsPlayer() {}

/**
 * @brief Creates the icon of the player's Mii
 * @details In a normal game it shows the Mii from the front, with an edge. In
 * the other modes it is a close-up without an edge.
 */
void RPSportsPlayer::CreateIcon() {
    RPSportsStaticMem* pMem = RPSportsStaticMem::instance();

    RPSysKokeshiGenInfo info;
    GXColor black = EGG::DrawGX::BLACK;

    info.SetWidth(128);
    info.SetHeight(128);
    info.SetOverSampling(true);
    info.SetIconBGType(RFLIconBG_Direct);
    info.SetIconBGColor(black);
    info.SetEdgeColor(black);
    info.SetEdgeWidth(3);

    if (pMem->GetMode() == RPSportsBaseScene::EMode_Normal) {
        info.SetEdge(true);
        info.SetIconView(RPSysKokeshiManager::cIconView_Front);
    } else {
        info.SetIconView(RPSysKokeshiManager::cIconView_CloseUp);
        info.SetEdge(false);
    }

    info.SetGenType(RPSysKokeshiManager::cGenType_Player);
    info.SetPlayerNo(mIndex);

    mpIcon = new RPSysKokeshiIcon(&info);
}

void RPSportsPlayer::LoadIcon() {
    mpIcon->LoadResource();
}

const wchar_t* RPSportsPlayer::GetName() const {
    return mpIcon->GetAdditionalInfo().name;
}

/**
 * @brief Gets the mark of a professional for the current skill level
 */
const wchar_t* RPSportsPlayer::GetProString() {
    return GetProString(GetData()->getSkillLevel(static_cast<ESport>(mSport)));
}

RPSysKokeshiIcon* RPSportsPlayer::GetIcon() const {
    return mpIcon;
}

RPSportsPlayerData::EHand RPSportsPlayer::GetHandPrimary() const {
    return GetData()->getHandPrimary(static_cast<ESport>(mSport));
}

RPSportsPlayerData::EHand RPSportsPlayer::GetHandSecondary() const {
    return GetData()->getHandSecondary(static_cast<ESport>(mSport));
}

bool RPSportsPlayer::IsPro() {
    return GetData()->getSkillLevel(static_cast<ESport>(mSport)) >=
           PRO_SKILL_LEVEL;
}

/**
 * @brief Gets the skill level now or in the past
 *
 * @param back How many changes of the skill level to go back (0 for the current
 * level, at most SKILL_POINT_NUM)
 */
f32 RPSportsPlayer::GetSkillLevel(int back) {
    RPSportsPlayerData* pData = GetData();
    f32 skill = pData->getSkillLevel(static_cast<ESport>(mSport));

    if (back > 0) {
        f32 delta = pData->getSkillGraphPoint(static_cast<ESport>(mSport),
                                              back - 1) *
                    0.1f;
        skill += delta;
    }

    return skill;
}

/**
 * @brief Changes the skill level and adds a point to the skill graph
 * @details A point of the graph is the difference from the current level to an
 * older one, in tenths. So all points change with the level. They move back by
 * one, and the old level becomes point 0.
 */
void RPSportsPlayer::SetSkillLevel(f32 level) {
    RPSportsPlayerData* pData = GetData();
    f32 old = pData->getSkillLevel(static_cast<ESport>(mSport));

    int newI = (int)(10.0f * level);
    int oldI = (int)(10.0f * old);
    s16 diff = oldI - newI;

    u32 j = SKILL_POINT_NUM - 1;
    for (int i = 0; i < SKILL_POINT_NUM - 1; i++, j--) {
        s16 point = diff + pData->getSkillGraphPoint(
                               static_cast<ESport>(mSport), j - 1);
        pData->setSkillGraphPoint(point, static_cast<ESport>(mSport), j);
    }

    pData->setSkillGraphPoint(diff, static_cast<ESport>(mSport), j);
    pData->setSkillLevel(static_cast<ESport>(mSport), level);
}

RPTime16 RPSportsPlayer::GetStandardFirstDate() const {
    return GetData()->getStandardFirstDate(static_cast<ESport>(mSport));
}

RPTime16 RPSportsPlayer::GetTrainingFirstDate() const {
    EGame game = GetGame();
    return GetData()->getTrainingFirstDate(static_cast<ESport>(mSport), game);
}

/**
 * @brief Adds to the play count of the normal game
 * @details The first call also saves the date. The count stays the same if the
 * sum would not fit into 16 bits.
 *
 * @param num Number to add. Golf adds the holes, Tennis the games of the match
 * and the other sports 1
 */
void RPSportsPlayer::AddStandardPlayCount(int num) {
    u16 count = GetData()->getStandardPlayCount(static_cast<ESport>(mSport));

    if (count == 0) {
        RPTime16 date = RPSysSystem::GetInstance()->getCalendarTime16();
        GetData()->setStandardFirstDate(date, static_cast<ESport>(mSport));
    }

    if (count + num <= 0xFFFF) {
        count += num;
    }

    GetData()->setStandardPlayCount(count, static_cast<ESport>(mSport));
}

u16 RPSportsPlayer::GetStandardPlayCount() const {
    return GetData()->getStandardPlayCount(static_cast<ESport>(mSport));
}

/**
 * @brief Adds one to the play count of the current training game
 * @details The first call also saves the date. The count stops at 0xFFFF.
 */
void RPSportsPlayer::IncTrainingPlayCount() {
    u16 count = GetTrainingPlayCount();

    if (count == 0) {
        RPTime16 date = RPSysSystem::GetInstance()->getCalendarTime16();
        EGame game = GetGame();
        GetData()->setTrainingFirstDate(date, static_cast<ESport>(mSport),
                                        game);
    }

    if (count < 0xFFFF) {
        count++;
    }

    EGame game = GetGame();
    GetData()->setTrainingPlayCount(count, static_cast<ESport>(mSport), game);
}

u16 RPSportsPlayer::GetTrainingPlayCount() const {
    EGame game = GetGame();
    return GetData()->getTrainingPlayCount(static_cast<ESport>(mSport), game);
}

u8 RPSportsPlayer::GetTrainingMedal() const {
    EGame game = GetGame();
    return GetData()->getTrainingMedal(static_cast<ESport>(mSport), game);
}

void RPSportsPlayer::SetTrainingMedal(u8 medal) {
    SetTrainingMedal(medal, mSport, GetGame());
}

bool RPSportsPlayer::IsDefeatChampion() const {
    return GetData()->isDefeatChampion(static_cast<ESport>(mSport));
}

/**
 * @brief Saves that the player beat the champion, and notes the first time
 */
void RPSportsPlayer::SetDefeatChampion() {
    RPSportsPlayerData* pData = GetData();

    if (!pData->isDefeatChampion(static_cast<ESport>(mSport))) {
        mFirstChampion = true;
    } else {
        mFirstChampion = false;
    }

    pData->setDefeatChampion(static_cast<ESport>(mSport));
}

f32 RPSportsPlayer::GetTnsDifficulty() const {
    return GetData()->getTnsDifficulty();
}

void RPSportsPlayer::SetTnsDifficulty(f32 difficulty) {
    GetData()->setTnsDifficulty(difficulty);
}

f32 RPSportsPlayer::GetTnsSuccess() const {
    return GetData()->getTnsSuccess();
}

void RPSportsPlayer::SetTnsSuccess(f32 success) {
    GetData()->setTnsSuccess(success);
}

u8 RPSportsPlayer::GetBsbHomerunRunsBest() const {
    return GetData()->getBsbHomerunRunsBest();
}

u8 RPSportsPlayer::GetBsbUchiwakeBest() const {
    return GetData()->getBsbUchiwakeBest();
}

u8 RPSportsPlayer::GetBsbRenzokuBest() const {
    return GetData()->getBsbRenzokuBest();
}

u16 RPSportsPlayer::GetBowStandardBest() const {
    return GetData()->getBowStandardBest();
}

void RPSportsPlayer::SetBowStandardBest(u16 score) {
    GetData()->setBowStandardBest(score);
}

u8 RPSportsPlayer::GetBowPerfectCount() const {
    return GetData()->getBowPerfectCount();
}

void RPSportsPlayer::SetBowPerfectCount(u8 count) {
    GetData()->setBowPerfectCount(count);
}

s8 RPSportsPlayer::GetGolStandardBest(
    RPSportsPlayerData::ECourse course) const {
    return GetData()->getGolStandardBest(course);
}

void RPSportsPlayer::SetGolStandardBest(s8 score,
                                        RPSportsPlayerData::ECourse course) {
    GetData()->setGolStandardBest(score, course);
}

u8 RPSportsPlayer::GetGolAceCount() const {
    return GetData()->getGolAceCount();
}

void RPSportsPlayer::SetGolAceCount(u8 count) {
    GetData()->setGolAceCount(count);
}

BOOL RPSportsPlayer::HasHoleInOne(int hole) const {
    return mHasHoleInOne[hole];
}

void RPSportsPlayer::SetHoleInOne(int hole, u8 value) {
    mHasHoleInOne[hole] = value;
}

RPSportsScore RPSportsPlayer::GetBestScore() {
    return GetBestScore(GetData());
}

/**
 * @brief Stores a score as the best score of the current training game
 * @details The caller compares it with the old one. The two extra values of a
 * Boxing score stay in this object only.
 */
void RPSportsPlayer::SetScore(const RPSportsScore& rScore) {
    RPSportsScore score = rScore;
    int game = GetGame();

    switch (mSport) {
    case RPSportsPlayerData::ESport_Bsb:
        switch (game) {
        case RPSportsPlayerData::EGame_1st: {
            u8 runs = score.GetValue(0);
            GetData()->setBsbHomerunRunsBest(runs);
            u16 dist = score.GetValue(1);
            GetData()->setBsbHomerunDistBest(dist);
            break;
        }
        case RPSportsPlayerData::EGame_2nd: {
            u8 best = score.GetValue(0);
            GetData()->setBsbUchiwakeBest(best);
            break;
        }
        case RPSportsPlayerData::EGame_3rd: {
            u8 best = score.GetValue(0);
            GetData()->setBsbRenzokuBest(best);
            break;
        }
        }
        break;
    case RPSportsPlayerData::ESport_Box:
        SetTrainingBest(score.GetValue(0));
        mBoxValue1 = score.GetValue(1);
        mBoxValue2 = score.GetValue(2);
        break;
    default:
        SetTrainingBest(score.GetValue(0));
        break;
    }
}

/**
 * @brief Stores the best score of the current training game
 * @details Does nothing for Baseball, which has a function for each game.
 */
void RPSportsPlayer::SetTrainingBest(u16 score) {
    EGame game = GetGame();
    RPSportsPlayerData* pData = GetData();

    switch (mSport) {
    case RPSportsPlayerData::ESport_Bsb:
        break;
    case RPSportsPlayerData::ESport_Tns:
        pData->setTnsTrainingBest(score, game);
        break;
    case RPSportsPlayerData::ESport_Gol:
        pData->setGolTrainingBest(score, game);
        break;
    case RPSportsPlayerData::ESport_Box:
        pData->setBoxTrainingBest(score, game);
        break;
    case RPSportsPlayerData::ESport_Bow:
        pData->setBowTrainingBest(score, game);
        break;
    }
}

bool RPSportsPlayer::IsInitPro() {
    return mpInitData->getSkillLevel(static_cast<ESport>(mSport)) >=
           PRO_SKILL_LEVEL;
}

RPSportsScore RPSportsPlayer::GetInitBestScore() {
    return GetBestScore(mpInitData);
}

u16 RPSportsPlayer::GetInitBowStandardBest() const {
    return mpInitData->getBowStandardBest();
}

s8 RPSportsPlayer::GetInitGolStandardBest(
    RPSportsPlayerData::ECourse course) const {
    return mpInitData->getGolStandardBest(course);
}

/**
 * @brief Connects the object to its data
 * @details With a system player it uses the save data, and keeps a copy to
 * compare with after the game. Without one it creates guest data with
 * the default values.
 *
 * @param pPlayer System player, or NULL for a guest
 * @param idx Player number
 */
void RPSportsPlayer::Init(RPSysPlayer* pPlayer, int idx) {
    if (pPlayer != NULL) {
        mpSysPlayer = pPlayer;
        mpInitData = new RPSportsPlayerData();
        *mpInitData = *mpSysPlayer->getSportsPlayerData();
    } else {
        mpGuestData = new RPSportsPlayerData();
        mpGuestData->reset();
    }

    mIndex = idx;
}

/**
 * @brief Reads the best score of the current training game
 *
 * @return Best score, or 0 for Baseball, which has a function for each game
 */
static inline u16 GetTrainingBest(const RPSportsPlayerData* pData,
                                  int sport) {
    EGame game = GetGame();
    u16 best = 0;

    switch (sport) {
    case RPSportsPlayerData::ESport_Bsb:
        break;
    case RPSportsPlayerData::ESport_Tns:
        best = pData->getTnsTrainingBest(game);
        break;
    case RPSportsPlayerData::ESport_Gol:
        best = pData->getGolTrainingBest(game);
        break;
    case RPSportsPlayerData::ESport_Box:
        best = pData->getBoxTrainingBest(game);
        break;
    case RPSportsPlayerData::ESport_Bow:
        best = pData->getBowTrainingBest(game);
        break;
    }

    return best;
}

/**
 * @brief Reads the best score of the current training game
 * @details The two extra values of a Boxing score come from this object, not
 * from the data.
 *
 * @param pData Data to read
 */
RPSportsScore
RPSportsPlayer::GetBestScore(const RPSportsPlayerData* pData) {
    int game = GetGame();

    RPSportsScore score;
    score.mSport.value = mSport;
    score.mMode.value = 0;
    score.mGame.value = game;

    switch (mSport) {
    case RPSportsPlayerData::ESport_Bsb:
        switch (game) {
        case RPSportsPlayerData::EGame_1st: {
            u8 runs = pData->getBsbHomerunRunsBest();
            score.SetValue(0, runs);
            u16 dist = pData->getBsbHomerunDistBest();
            score.SetValue(1, dist);
            break;
        }
        case RPSportsPlayerData::EGame_2nd: {
            u8 best = pData->getBsbUchiwakeBest();
            score.SetValue(0, best);
            break;
        }
        case RPSportsPlayerData::EGame_3rd: {
            u8 best = pData->getBsbRenzokuBest();
            score.SetValue(0, best);
            break;
        }
        }
        break;
    case RPSportsPlayerData::ESport_Box:
        score.SetValue(0, GetTrainingBest(pData, mSport));
        score.SetValue(1, mBoxValue1);
        score.SetValue(2, mBoxValue2);
        break;
    default:
        score.SetValue(0, GetTrainingBest(pData, mSport));
        break;
    }

    return score;
}

/**
 * @brief Gets the mark of a professional for a skill level
 *
 * @return Mark, or an empty string below the level of a professional and when
 * the scene has no messages
 */
const wchar_t* RPSportsPlayer::GetProString(f32 skill) {
    if (skill >= PRO_SKILL_LEVEL &&
        RPSportsBaseScene::GetInstance()->GetMessage() != NULL) {
        return RPSportsBaseScene::GetInstance()->GetMessage()->GetMsg(0x74E0,
                                                                    0);
    }

    return sEmptyString;
}

/**
 * @brief Tests whether each of the 15 training games has at least a medal
 *
 * @param level Lowest medal (RPSportsPlayerData::EMedal)
 */
static inline bool IsAllMedal(const RPSportsPlayer* pPlayer, int level) {
    RPSportsPlayerData* pData = pPlayer->GetData();

    for (int sport = 0; sport < RPSportsPlayerData::ESport_Max; sport++) {
        for (int game = 0; game < RPSportsPlayerData::EGame_Max; game++) {
            if (pData->getTrainingMedal(static_cast<ESport>(sport),
                                        static_cast<EGame>(game)) < level) {
                return false;
            }
        }
    }

    return true;
}

/**
 * @brief Stores a medal, and notes which medals every training game now has
 * @details Sets mNewMedalLevel for each medal that all games have now and did
 * not have before. The other entries are cleared.
 */
void RPSportsPlayer::SetTrainingMedal(u8 medal, int sport, int game) {
    RPSportsPlayerData* pData = GetData();
    bool before[5];

    for (int i = 0; i < 5; i++) {
        before[i] = IsAllMedal(this, i);
    }

    pData->setTrainingMedal(medal, static_cast<ESport>(sport),
                            static_cast<EGame>(game));

    for (int i = 0; i < 5; i++) {
        if (!before[i] && IsAllMedal(this, i)) {
            mNewMedalLevel[i] = true;
        } else {
            mNewMedalLevel[i] = false;
        }
    }
}
