#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <Pack/RPSystem/RPSysSaveDataMgr.h>
#include <RPSports/RPSportsCommon/RPSportsPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsPlayerList.h>

// The functions are written in reverse address order (-inline deferred).

RPSportsPlayerList::RPSportsPlayerList()
    : mSport(0), mpPlayers(NULL), mpRecords(NULL) {
    mpPlayers = new RPSportsPlayer[PLAYER_NUM];
    mpRecords = new RPSportsPlayer[PLAYER_NUM];

    RPSysPlayerMgr* pPlayerMgr = RP_GET_INSTANCE(RPSysPlayerMgr);
    int playerNum = pPlayerMgr->getPlayerNum();

    for (int i = 0; i < PLAYER_NUM; i++) {
        if (i < playerNum) {
            mpPlayers[i].Init(
                const_cast<RPSysPlayer*>(pPlayerMgr->getPlayer(i)), i);
        } else {
            mpPlayers[i].Init(NULL, i);
        }

        mpRecords[i].Init(NULL, i);
    }
}

RPSportsPlayerList::~RPSportsPlayerList() {}

void RPSportsPlayerList::CreateIcons() {
    for (int i = 0; i < PLAYER_NUM; i++) {
        mpPlayers[i].CreateIcon();
    }
}

void RPSportsPlayerList::LoadIcons() {
    for (int i = 0; i < PLAYER_NUM; i++) {
        mpPlayers[i].LoadIcon();
    }
}

RPSportsPlayer* RPSportsPlayerList::GetPlayer(int idx) {
    return &mpPlayers[idx];
}

RPSportsPlayer* RPSportsPlayerList::GetRecord(int idx) {
    return &mpRecords[idx];
}

void RPSportsPlayerList::SetSport(int sport) {
    mSport = sport;

    for (int i = 0; i < PLAYER_NUM; i++) {
        mpPlayers[i].mSport = sport;
        mpRecords[i].mSport = sport;
    }
}

void RPSportsPlayerList::SaveAllData() {
    RP_GET_INSTANCE(RPSysPlayerMgr)->saveAllData();
}

bool RPSportsPlayerList::SaveAsync() {
    return RP_GET_INSTANCE(RPSysSaveDataMgr)->saveAsync();
}

bool RPSportsPlayerList::IsSaveFinish() {
    return RP_GET_INSTANCE(RPSysSaveDataMgr)->isAsyncFinish();
}
