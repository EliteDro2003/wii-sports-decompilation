#ifndef RP_SPORTS_COMMON_PLAYER_H
#define RP_SPORTS_COMMON_PLAYER_H
#include <Pack/types_pack.h>

#include <Pack/RPSystem/RPSportsPlayerData.h>
#include <Pack/RPSystem/RPSysPlayer.h>
#include <RPSports/RPSportsCommon/RPSportsScore.h>

class RPSysKokeshiIcon;

//! @addtogroup rp_sports
//! @{

// NOTE: Only the class name is official (from the unit name). The other names
// are guesses.

/**
 * @brief Player of the current sport scene, with the records of the sport
 * @details RPSportsPlayerList owns the objects and creates them for each sport
 * scene. It has two for each player number: one uses the save data of the
 * RPSysPlayer, if there is one. The other is a record of the game being played
 * and has guest data.
 *
 * Most getters and setters forward to the RPSportsPlayerData of GetData. The
 * training functions use the training game of RPSportsStaticMem.
 */
class RPSportsPlayer {
public:
    void SetTrainingMedal(u8 medal, int sport, int game);
    static const wchar_t* GetProString(f32 skill);
    RPSportsScore GetBestScore(const RPSportsPlayerData* pData);
    void Init(RPSysPlayer* pPlayer, int idx);

    // These read the copy of Init. Guests do not have it.
    s8 GetInitGolStandardBest(RPSportsPlayerData::ECourse course) const;
    u16 GetInitBowStandardBest() const;
    RPSportsScore GetInitBestScore();
    bool IsInitPro();

    void SetTrainingBest(u16 score) DECOMP_DONT_INLINE;
    void SetScore(const RPSportsScore& rScore);
    RPSportsScore GetBestScore();
    void SetHoleInOne(int hole, u8 value);
    BOOL HasHoleInOne(int hole) const;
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
    void SetDefeatChampion();
    bool IsDefeatChampion() const;
    void SetTrainingMedal(u8 medal);
    u8 GetTrainingMedal() const;
    u16 GetTrainingPlayCount() const;
    void IncTrainingPlayCount();
    u16 GetStandardPlayCount() const;
    void AddStandardPlayCount(int num);
    RPTime16 GetTrainingFirstDate() const;
    RPTime16 GetStandardFirstDate() const;
    void SetSkillLevel(f32 level);
    f32 GetSkillLevel(int back);
    bool IsPro();
    RPSportsPlayerData::EHand GetHandSecondary() const;
    RPSportsPlayerData::EHand GetHandPrimary() const;
    RPSysKokeshiIcon* GetIcon() const;
    const wchar_t* GetProString();
    const wchar_t* GetName() const;

    virtual ~RPSportsPlayer(); // at 0x8
    virtual void CreateIcon(); // at 0xC
    virtual void LoadIcon();   // at 0x10
    RPSportsPlayer();

    /**
     * @brief Gets the save data of the player, or the data of the guest
     */
    RPSportsPlayerData* GetData() const {
        if (mpSysPlayer != NULL) {
            return mpSysPlayer->getSportsPlayerData();
        }

        return mpGuestData;
    }

public:
    s32 mSport;               // at 0x4, RPSportsPlayerData::ESport
    RPSysPlayer* mpSysPlayer; // at 0x8, NULL for a guest
    RPSysKokeshiIcon* mpIcon; // at 0xC
    s32 mIndex;               // at 0x10, player number
    s32 mUnk14;               // at 0x14, set to 0 and not used

    //! Copy of the save data from before the game. NULL for a guest
    RPSportsPlayerData* mpInitData; // at 0x18
    //! Own data of a guest, otherwise NULL
    RPSportsPlayerData* mpGuestData; // at 0x1C

    // Values 1 and 2 of the stored Boxing score. The save data has no place for
    // them
    s32 mBoxValue1; // at 0x20
    s32 mBoxValue2; // at 0x24

    //! Whether the last training game gave a higher medal than before
    u8 mIsNewMedal; // at 0x28
    //! Whether the last training game beat the best score
    u8 mIsNewRecord; // at 0x29
    //! Holes that the player made in one stroke in this game of Golf. The
    //! index is the hole number (1 to 9), entry 0 is not used
    u8 mHasHoleInOne[10]; // at 0x2A
    //! For each medal: whether the last change of a medal completed it, so that
    //! every training game now has this medal or a higher one
    u8 mNewMedalLevel[5]; // at 0x34
    //! Whether the player beat the champion for the first time
    u8 mFirstChampion; // at 0x39
    //! Whether the player bowled a perfect game. Set by Bowling
    bool mIsPerfectGame; // at 0x3A
};

//! @}

#endif
