#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <RPSports/RPSportsCommon/RPSportsMedalScoreData.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerList.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerMgr.h>

// MATCH: The functions are written in reverse address order (-inline deferred).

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

/**
 * @brief Stores the score of a finished training game
 * @details The record gets the score itself. The save data gets the better one
 * of the score and the old best score, and the medal for it if it is higher
 * than the old medal. This also sets or clears the player's flags for a new
 * record and a new medal.
 *
 * @param rScore Score
 * @param idx Player number, or -1 for the current player
 */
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

/**
 * @brief Gets the score of the training game being played
 * @details It comes from the record of the game, not from the save data.
 *
 * @param idx Player number, or -1 for the current player
 */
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
