#ifndef RP_SPORTS_COMMON_PLAYER_H
#define RP_SPORTS_COMMON_PLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSportsPlayerData.h>
#include <Pack/RPSystem/RPSysPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsScore.h>

class RPSysKokeshiIcon;

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief One player's records for the sport being played
 * (RPSportsPlayer.cpp)
 *
 * RPSportsPlayerList (0x801F704C) builds two arrays of four: saved players
 * that point at an RPSysPlayer, and current-game records with guest data.
 * Most getters and setters forward to the RPSportsPlayerData from GetData():
 * the RPSysPlayer's data if there is one, otherwise the guest data.
 *
 * The sport at 0x4 is not RPSportsPlayerData::ESport: here Boxing is 3 and
 * Bowling is 4 (Baseball 0, Tennis 1, Golf 2). The game is
 * RPSportsStaticMem::mUnkC.
 *
 * Functions are listed in address order; the source defines them in reverse.
 */
class RPSportsPlayer {
public:
    // 0x801F7150: sets a training medal and records in mNewMedalLevel which
    // medal levels became complete for every sport and game.
    void SetTrainingMedal(u8 medal, int sport, int game);
    // 0x801F72D4: the "Pro" message (0x74E0) for skill >= 1000, else "".
    static const wchar_t* GetProString(f32 skill);
    // 0x801F7308: the best score in pData for the current sport and game.
    RPSportsScore GetBestScore(const RPSportsPlayerData* pData) const;
    // 0x801F7558: binds a system player (or makes guest data) and the index.
    void Init(RPSysPlayer* pPlayer, int idx);
    // 0x801F7AB0 to 0x801F7AC8: read the data copied at Init (mpInitData).
    s8 GetInitGolStandardBest(RPSportsPlayerData::ECourse course) const;
    u16 GetInitBowStandardBest() const;
    RPSportsScore GetInitBestScore() const;
    bool IsInitPro() const;
    // 0x801F7B08: sets the training best of the current sport and game.
    void SetTrainingBest(u16 score) DECOMP_DONT_INLINE;
    // 0x801F7B80: stores a score as the best score.
    void SetScore(const RPSportsScore& rScore);
    // 0x801F7D58
    RPSportsScore GetBestScore() const;
    // 0x801F7D74, 0x801F7D80
    void SetUnk2A(int idx, u8 value);
    u8 GetUnk2A(int idx) const;
    // 0x801F7D8C to 0x801F7F18: forwarders to GetData().
    void SetGolAceCount(u8 count);
    u8 GetGolAceCount() const;
    void SetGolStandardBest(s8 score, RPSportsPlayerData::ECourse course);
    s8 GetGolStandardBest(RPSportsPlayerData::ECourse course) const;
    void SetBowPerfectCount(u8 count);
    u8 GetBowPerfectCount() const;
    void SetBowStandardBest(u16 score);
    u16 GetBowStandardBest() const;
    u8 GetBsbRenzokuBest() const;
    u8 GetBsbUchiwakeBest() const;
    u8 GetBsbHomerunRunsBest() const;
    void SetTnsSuccess(f32 success);
    f32 GetTnsSuccess() const;
    void SetTnsDifficulty(f32 difficulty);
    f32 GetTnsDifficulty() const;
    // 0x801F7F34: sets mFirstChampion if not yet beaten, then marks it.
    void SetDefeatChampion();
    bool IsDefeatChampion() const;
    // 0x801F7FD4 onwards: current sport and game.
    void SetTrainingMedal(u8 medal);
    u8 GetTrainingMedal() const;
    u16 GetTrainingPlayCount() const;
    // 0x801F803C: sets the first date on the first play, then counts.
    void IncTrainingPlayCount();
    u16 GetStandardPlayCount() const;
    // 0x801F813C: like IncTrainingPlayCount, adding num (capped at 0xFFFF).
    void AddStandardPlayCount(int num);
    RPTime16 GetTrainingFirstDate() const;
    RPTime16 GetStandardFirstDate() const;
    // 0x801F8268: shifts the skill graph and stores the new level.
    void SetSkillLevel(f32 level);
    // 0x801F8360: the skill level `back` graph points ago.
    f32 GetSkillLevel(int back) const;
    // 0x801F841C: skill >= 1000.
    bool IsPro() const;
    RPSportsPlayerData::EHand GetHandSecondary() const;
    RPSportsPlayerData::EHand GetHandPrimary() const;
    RPSysKokeshiIcon* GetIcon() const;
    // 0x801F84C0: GetProString of the current skill level.
    const wchar_t* GetProString() const;
    // 0x801F8534: the Mii name (icon + 0x68).
    const wchar_t* GetName() const;

    virtual ~RPSportsPlayer(); // at 0x8 (0x801F8684)
    virtual void CreateIcon(); // at 0xC (0x801F8558)
    virtual void LoadIcon();   // at 0x10 (0x801F8540)
    RPSportsPlayer();          // 0x801F86C4

    RPSportsPlayerData* GetData() const {
        return mpSysPlayer != NULL ? mpSysPlayer->getSportsPlayerData()
                                   : mpGuestData;
    }

public:
    s32 mSport;                       // at 0x4
    RPSysPlayer* mpSysPlayer;         // at 0x8
    RPSysKokeshiIcon* mpIcon;         // at 0xC
    s32 mIndex;                       // at 0x10
    s32 mUnk14;                       // at 0x14
    RPSportsPlayerData* mpInitData;   // at 0x18
    RPSportsPlayerData* mpGuestData;  // at 0x1C
    s32 mBoxValue1;                   // at 0x20
    s32 mBoxValue2;                   // at 0x24
    u8 mIsNewMedal;                   // at 0x28
    u8 mIsNewRecord;                  // at 0x29
    u8 mUnk2A[10];                    // at 0x2A
    u8 mNewMedalLevel[5];             // at 0x34
    u8 mFirstChampion;                // at 0x39
    bool mIsPerfectGame;              // at 0x3A (set by Bowling)
};

//! @}

#endif
