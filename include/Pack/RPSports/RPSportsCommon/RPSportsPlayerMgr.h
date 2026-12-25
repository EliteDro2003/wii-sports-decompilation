#ifndef RP_SPORTS_COMMON_PLAYER_MGR_H
#define RP_SPORTS_COMMON_PLAYER_MGR_H
#include <Pack/types_pack.h>

#include <RPSports/RPSportsCommon/RPSportsScore.h>

class RPSportsPlayer;
class RPSportsPlayerList;

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The other names
// are guesses.

/**
 * @brief Gives the sports access to their players and scores
 * @details RPSportsBaseScene creates the only instance for each sport scene.
 * The class wraps an RPSportsPlayerList. For each player number the list has a
 * player with the save data (GetPlayer) and a record with the score of the game
 * being played (GetRecord).
 *
 * In GetPlayer, SetScore and GetBestScore a negative number means the current
 * player. A number from the player count on becomes 0.
 */
class RPSportsPlayerMgr {
public:
    bool IsSaveFinish();
    void Save();
    void SetCurrentPlayer(int idx);
    void SetSport(int sport);
    RPSportsScore GetBestScore(int idx);
    void SetScore(const RPSportsScore& rScore, int idx);
    void IncTrainingPlayCount();
    const wchar_t* GetProString(f32 skill);
    RPSportsPlayer* GetPlayer(int idx);
    s32 GetChannel(int idx);
    s32 GetCurrentPlayer();
    s32 GetRemoteNum();
    s32 GetPlayerNum();
    void LoadIcons();
    void CreateIcons();
    virtual ~RPSportsPlayerMgr(); // at 0x8
    static void DestroyInstance();
    static void CreateInstance();

    static RPSportsPlayerMgr* GetInstance() {
        return spInstance;
    }

private:
    RPSportsPlayerMgr();

private:
    RPSportsPlayerList* mpList; // at 0x4
    s32 mCurrentPlayer;         // at 0x8

    static RPSportsPlayerMgr* spInstance;
};

//! @}

#endif
