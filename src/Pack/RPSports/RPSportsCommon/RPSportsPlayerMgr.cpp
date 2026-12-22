#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

// The functions are written in reverse address order (-inline deferred).

// TODO: Use RPSportsPlayerList.h once its unit is written. Until then this
// declares only its virtual functions, and the rest is reached through the
// placeholder names.
class RPSportsPlayerList {
public:
    virtual ~RPSportsPlayerList(); // at 0x8
    virtual void CreateIcons();    // at 0xC
    virtual void LoadIcons();      // at 0x10
};

extern "C" {
bool fn_801F6EBC(RPSportsPlayerList* pList);
void fn_801F6EC4(RPSportsPlayerList* pList);
void fn_801F6ECC(RPSportsPlayerList* pList);
void fn_801F6ED4(RPSportsPlayerList* pList, int sport);
RPSportsPlayer* fn_801F6F1C(RPSportsPlayerList* pList, int idx);
RPSportsPlayer* fn_801F6F2C(RPSportsPlayerList* pList, int idx);
RPSportsPlayerList* fn_801F704C(void* pMem);
s32 fn_80206E1C(const RPSportsScore* pScore);
}

RPSportsPlayerMgr* RPSportsPlayerMgr::spInstance;

RPSportsPlayerMgr::RPSportsPlayerMgr() : mpList(NULL), mCurrentPlayer(0) {
    RPSportsPlayerList* pList =
        static_cast<RPSportsPlayerList*>(operator new(0x10));
    if (pList != NULL) {
        pList = fn_801F704C(pList);
    }
    mpList = pList;
}

void RPSportsPlayerMgr::CreateInstance() {
    spInstance = new RPSportsPlayerMgr();
}

void RPSportsPlayerMgr::DestroyInstance() {
    delete spInstance;
    spInstance = NULL;
}

RPSportsPlayerMgr::~RPSportsPlayerMgr() {}

void RPSportsPlayerMgr::CreateIcons() {
    mpList->CreateIcons();
}

void RPSportsPlayerMgr::LoadIcons() {
    mpList->LoadIcons();
}

s32 RPSportsPlayerMgr::GetPlayerNum() {
    return RPSysPlayerMgr::GetInstance()->getPlayerNum();
}

s32 RPSportsPlayerMgr::GetRemoteNum() {
    return RPSysPlayerMgr::GetInstance()->getRemoteNum();
}

s32 RPSportsPlayerMgr::GetCurrentPlayer() {
    return mCurrentPlayer;
}

s32 RPSportsPlayerMgr::GetChannel(int idx) {
    RPSysPlayerMgr* pSysMgr = RPSysPlayerMgr::GetInstance();
    if (pSysMgr->getPlayerNum() <= idx) {
        idx = 0;
    }
    return pSysMgr->getChannel(idx);
}

RPSportsPlayer* RPSportsPlayerMgr::GetPlayer(int idx) {
    if (idx < 0) {
        return fn_801F6F2C(mpList, mCurrentPlayer);
    }

    if (RPSysPlayerMgr::GetInstance()->getPlayerNum() <= idx) {
        idx = 0;
    }
    return fn_801F6F2C(mpList, idx);
}

const wchar_t* RPSportsPlayerMgr::GetProString(f32 skill) {
    return RPSportsPlayer::GetProString(skill);
}

void RPSportsPlayerMgr::IncTrainingPlayCount() {
    fn_801F6F2C(mpList, mCurrentPlayer)->IncTrainingPlayCount();
}

void RPSportsPlayerMgr::SetScore(const RPSportsScore& rScore, int idx) {
    RPSportsPlayer* pRecord;
    int i = idx;
    if (idx < 0) {
        pRecord = fn_801F6F1C(mpList, mCurrentPlayer);
    } else {
        if (RPSysPlayerMgr::GetInstance()->getPlayerNum() <= i) {
            i = 0;
        }
        pRecord = fn_801F6F1C(mpList, i);
    }

    RPSportsPlayer* pPlayer;
    if (idx < 0) {
        pPlayer = fn_801F6F2C(mpList, mCurrentPlayer);
    } else {
        if (RPSysPlayerMgr::GetInstance()->getPlayerNum() <= idx) {
            idx = 0;
        }
        pPlayer = fn_801F6F2C(mpList, idx);
    }

    RPSportsScore score = rScore;
    pRecord->SetScore(score);

    RPSportsScore best;
    best = pPlayer->GetBestScore();

    RPSportsScore result;
    pPlayer->mIsNewRecord = RPSportsScore::Compare(best, score, &result);
    pPlayer->SetScore(result);

    s32 medal = fn_80206E1C(&result);
    if (medal > pPlayer->GetTrainingMedal()) {
        pPlayer->mIsNewMedal = true;
        pPlayer->SetTrainingMedal(medal);
    } else {
        pPlayer->mIsNewMedal = false;
    }
}

RPSportsScore RPSportsPlayerMgr::GetBestScore(int idx) {
    RPSportsPlayer* pRecord;
    if (idx < 0) {
        pRecord = fn_801F6F1C(mpList, mCurrentPlayer);
    } else {
        if (RPSysPlayerMgr::GetInstance()->getPlayerNum() <= idx) {
            idx = 0;
        }
        pRecord = fn_801F6F1C(mpList, idx);
    }
    return pRecord->GetBestScore();
}

void RPSportsPlayerMgr::SetSport(int sport) {
    fn_801F6ED4(mpList, sport);
}

void RPSportsPlayerMgr::SetCurrentPlayer(int idx) {
    mCurrentPlayer = idx;
}

void RPSportsPlayerMgr::Save() {
    fn_801F6ECC(mpList);
    fn_801F6EC4(mpList);
}

bool RPSportsPlayerMgr::IsSaveFinish() {
    return fn_801F6EBC(mpList);
}
