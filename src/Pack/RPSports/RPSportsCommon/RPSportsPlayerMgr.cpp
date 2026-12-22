#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <RPSports/RPSportsCommon/RPSportsMedalScoreData.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerList.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

// The functions are written in reverse address order (-inline deferred).

RPSportsPlayerMgr* RPSportsPlayerMgr::spInstance;

RPSportsPlayerMgr::RPSportsPlayerMgr() : mpList(NULL), mCurrentPlayer(0) {
    mpList = new RPSportsPlayerList();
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
        return mpList->GetPlayer(mCurrentPlayer);
    }

    if (RPSysPlayerMgr::GetInstance()->getPlayerNum() <= idx) {
        idx = 0;
    }
    return mpList->GetPlayer(idx);
}

const wchar_t* RPSportsPlayerMgr::GetProString(f32 skill) {
    return RPSportsPlayer::GetProString(skill);
}

void RPSportsPlayerMgr::IncTrainingPlayCount() {
    mpList->GetPlayer(mCurrentPlayer)->IncTrainingPlayCount();
}

void RPSportsPlayerMgr::SetScore(const RPSportsScore& rScore, int idx) {
    RPSportsPlayer* pRecord;
    int i = idx;
    if (idx < 0) {
        pRecord = mpList->GetRecord(mCurrentPlayer);
    } else {
        if (RPSysPlayerMgr::GetInstance()->getPlayerNum() <= i) {
            i = 0;
        }
        pRecord = mpList->GetRecord(i);
    }

    RPSportsPlayer* pPlayer;
    if (idx < 0) {
        pPlayer = mpList->GetPlayer(mCurrentPlayer);
    } else {
        if (RPSysPlayerMgr::GetInstance()->getPlayerNum() <= idx) {
            idx = 0;
        }
        pPlayer = mpList->GetPlayer(idx);
    }

    RPSportsScore score = rScore;
    pRecord->SetScore(score);

    RPSportsScore best;
    best = pPlayer->GetBestScore();

    RPSportsScore result;
    pPlayer->mIsNewRecord = RPSportsScore::Compare(best, score, &result);
    pPlayer->SetScore(result);

    s32 medal = RPSportsMedalScoreData::GetMedal(result);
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
        pRecord = mpList->GetRecord(mCurrentPlayer);
    } else {
        if (RPSysPlayerMgr::GetInstance()->getPlayerNum() <= idx) {
            idx = 0;
        }
        pRecord = mpList->GetRecord(idx);
    }
    return pRecord->GetBestScore();
}

void RPSportsPlayerMgr::SetSport(int sport) {
    mpList->SetSport(sport);
}

void RPSportsPlayerMgr::SetCurrentPlayer(int idx) {
    mCurrentPlayer = idx;
}

void RPSportsPlayerMgr::Save() {
    mpList->SaveAllData();
    mpList->SaveAsync();
}

bool RPSportsPlayerMgr::IsSaveFinish() {
    return mpList->IsSaveFinish();
}
