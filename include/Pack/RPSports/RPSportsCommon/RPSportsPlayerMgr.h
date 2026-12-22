#ifndef RP_SPORTS_COMMON_PLAYER_MGR_H
#define RP_SPORTS_COMMON_PLAYER_MGR_H
#include <Pack/types_pack.h>

#include <RPSports/RPSportsCommon/RPSportsScore.h>

class RPSportsPlayer;
class RPSportsPlayerList;

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Sports Pack player manager singleton
 * (RPSportsPlayerMgr.cpp)
 *
 * Wraps an RPSportsPlayerList. A negative player index means the current
 * player; an index at or past RPSysPlayerMgr's player count becomes 0.
 * The list's saved players (array at 0x8, fn_801F6F2C) are returned by
 * GetPlayer; its current-game records (array at 0xC, fn_801F6F1C) hold the
 * score of the game being played.
 *
 * Functions are listed in address order; the source defines them in reverse.
 */
class RPSportsPlayerMgr {
public:
    bool IsSaveFinish();                  // 0x801F9090
    void Save();                          // 0x801F9098
    void SetCurrentPlayer(int idx);       // 0x801F90D0
    void SetSport(int sport);             // 0x801F90D8
    // 0x801F90E0: best score of the current-game record.
    RPSportsScore GetBestScore(int idx);
    // 0x801F9150: stores a score in the current-game record, compares it with
    // the saved best, and sets the saved player's new-record and new-medal
    // flags.
    void SetScore(const RPSportsScore& rScore, int idx);
    void IncTrainingPlayCount();          // 0x801F935C
    static const wchar_t* GetProString(f32 skill); // 0x801F938C
    RPSportsPlayer* GetPlayer(int idx);   // 0x801F9390
    s32 GetChannel(int idx);              // 0x801F93C4
    s32 GetCurrentPlayer();               // 0x801F93FC
    s32 GetRemoteNum();                   // 0x801F9404
    s32 GetPlayerNum();                   // 0x801F9410
    void LoadIcons();                     // 0x801F941C
    void CreateIcons();                   // 0x801F9430
    virtual ~RPSportsPlayerMgr();         // at 0x8 (0x801F9444)
    static void DestroyInstance();        // 0x801F9484
    static void CreateInstance();         // 0x801F94C8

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
