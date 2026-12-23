#include <Pack/RPKernel/RPSysKokeshiGenInfo.h>
#include <Pack/RPKernel/RPSysKokeshiIcon.h>
#include <Pack/RPKernel/RPSysMessage.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsBaseScene.h>
#include <Pack/RPSystem/RPSysSystem.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <egg/gfxe/eggDrawGX.h>

// The functions are written in reverse address order (-inline deferred).

//! Shown when a player is not a pro
static wchar_t sEmptyString[4];

typedef RPSportsPlayerData::ESport ESport;
typedef RPSportsPlayerData::EGame EGame;

static inline EGame GetGame() {
    return static_cast<EGame>(RPSportsStaticMem::instance()->mUnkC);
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
        mUnk2A[i] = 0;
    }

    for (int i = 0; i < 5; i++) {
        mNewMedalLevel[i] = 0;
    }
}

RPSportsPlayer::~RPSportsPlayer() {}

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

    if (pMem->GetMode() == 2) {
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
    return GetData()->getSkillLevel(static_cast<ESport>(mSport)) >= 1000.0f;
}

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

void RPSportsPlayer::SetSkillLevel(f32 level) {
    RPSportsPlayerData* pData = GetData();
    f32 old = pData->getSkillLevel(static_cast<ESport>(mSport));

    int newI = (int)(10.0f * level);
    int oldI = (int)(10.0f * old);
    s16 diff = oldI - newI;

    u32 j = 48;
    for (int i = 0; i < 48; i++, j--) {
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
    return GetData()->getTrainingFirstDate(static_cast<ESport>(mSport),
                                           GetGame());
}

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

void RPSportsPlayer::IncTrainingPlayCount() {
    u16 count = GetData()->getTrainingPlayCount(static_cast<ESport>(mSport),
                                                GetGame());

    if (count == 0) {
        RPTime16 date = RPSysSystem::GetInstance()->getCalendarTime16();
        GetData()->setTrainingFirstDate(date, static_cast<ESport>(mSport),
                                        GetGame());
    }

    if (count < 0xFFFF) {
        count++;
    }

    GetData()->setTrainingPlayCount(count, static_cast<ESport>(mSport),
                                    GetGame());
}

u16 RPSportsPlayer::GetTrainingPlayCount() const {
    return GetData()->getTrainingPlayCount(static_cast<ESport>(mSport),
                                           GetGame());
}

u8 RPSportsPlayer::GetTrainingMedal() const {
    return GetData()->getTrainingMedal(static_cast<ESport>(mSport), GetGame());
}

void RPSportsPlayer::SetTrainingMedal(u8 medal) {
    SetTrainingMedal(medal, mSport, GetGame());
}

bool RPSportsPlayer::IsDefeatChampion() const {
    return GetData()->isDefeatChampion(static_cast<ESport>(mSport));
}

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

BOOL RPSportsPlayer::GetUnk2A(int idx) const {
    return mUnk2A[idx];
}

void RPSportsPlayer::SetUnk2A(int idx, u8 value) {
    mUnk2A[idx] = value;
}

RPSportsScore RPSportsPlayer::GetBestScore() {
    return GetBestScore(GetData());
}

void RPSportsPlayer::SetScore(const RPSportsScore& rScore) {
    RPSportsScore score = rScore;
    int game = GetGame();

    switch (mSport) {
    case 0:
        switch (game) {
        case 0: {
            u8 runs = score.GetValue(0);
            GetData()->setBsbHomerunRunsBest(runs);
            u16 dist = score.GetValue(1);
            GetData()->setBsbHomerunDistBest(dist);
            break;
        }
        case 1: {
            u8 best = score.GetValue(0);
            GetData()->setBsbUchiwakeBest(best);
            break;
        }
        case 2: {
            u8 best = score.GetValue(0);
            GetData()->setBsbRenzokuBest(best);
            break;
        }
        }
        break;
    case 3:
        SetTrainingBest(score.GetValue(0));
        mBoxValue1 = score.GetValue(1);
        mBoxValue2 = score.GetValue(2);
        break;
    default:
        SetTrainingBest(score.GetValue(0));
        break;
    }
}

void RPSportsPlayer::SetTrainingBest(u16 score) {
    EGame game = GetGame();
    RPSportsPlayerData* pData = GetData();

    switch (mSport) {
    case 0:
        break;
    case 1:
        pData->setTnsTrainingBest(score, game);
        break;
    case 2:
        pData->setGolTrainingBest(score, game);
        break;
    case 3:
        pData->setBoxTrainingBest(score, game);
        break;
    case 4:
        pData->setBowTrainingBest(score, game);
        break;
    }
}

bool RPSportsPlayer::IsInitPro() {
    return mpInitData->getSkillLevel(static_cast<ESport>(mSport)) >= 1000.0f;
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

static inline u16 GetTrainingBest(const RPSportsPlayerData* pData,
                                  int sport) {
    EGame game = GetGame();
    u16 best = 0;

    switch (sport) {
    case 0:
        break;
    case 1:
        best = pData->getTnsTrainingBest(game);
        break;
    case 2:
        best = pData->getGolTrainingBest(game);
        break;
    case 3:
        best = pData->getBoxTrainingBest(game);
        break;
    case 4:
        best = pData->getBowTrainingBest(game);
        break;
    }

    return best;
}

RPSportsScore
RPSportsPlayer::GetBestScore(const RPSportsPlayerData* pData) {
    int game = GetGame();

    RPSportsScore score;
    score.mSport.value = mSport;
    score.mMode.value = 0;
    score.mGame.value = game;

    switch (mSport) {
    case 0:
        switch (game) {
        case 0: {
            u8 runs = pData->getBsbHomerunRunsBest();
            score.SetValue(0, runs);
            u16 dist = pData->getBsbHomerunDistBest();
            score.SetValue(1, dist);
            break;
        }
        case 1: {
            u8 best = pData->getBsbUchiwakeBest();
            score.SetValue(0, best);
            break;
        }
        case 2: {
            u8 best = pData->getBsbRenzokuBest();
            score.SetValue(0, best);
            break;
        }
        }
        break;
    case 3:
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

const wchar_t* RPSportsPlayer::GetProString(f32 skill) {
    if (skill >= 1000.0f &&
        RPSportsBaseScene::GetInstance()->GetMessage() != NULL) {
        return RPSportsBaseScene::GetInstance()->GetMessage()->GetMsg(0x74E0,
                                                                    0);
    }

    return sEmptyString;
}

static inline bool IsAllMedal(const RPSportsPlayer* pPlayer, int level) {
    RPSportsPlayerData* pData = pPlayer->GetData();
    int game;
    int sport;

    for (sport = 0; sport < 5; sport++) {
        for (game = 0; game < 3; game++) {
            if (pData->getTrainingMedal(static_cast<ESport>(sport),
                                        static_cast<EGame>(game)) < level) {
                return false;
            }
        }
    }

    return true;
}

// TODO: 20 lines differ, saved registers only (the first data pointer should be
// r29, the ones of the first loop r27 and r28). Tried: declaration orders here and
// in IsAllMedal, every loop form, GetData written out, and inline helpers for the
// first loop, the data pointer and the setter. Also tried: each loop and the setter
// at every inline depth (MWCC expands inline calls breadth first and that sets the
// colouring order). The first data pointer always stays next to "level".
void RPSportsPlayer::SetTrainingMedal(u8 medal, int sport, int game) {
    RPSportsPlayerData* pData = GetData();

    bool before[5];
    int level = 0;
    do {
        before[level] = IsAllMedal(this, level);
        level++;
    } while (level < 5);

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
