#ifndef RP_SPORTS_TNS_PLAYER_DATA_H
#define RP_SPORTS_TNS_PLAYER_DATA_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPSysKokeshiIcon;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Name, skill and controller of a human or a CPU
 *
 * @details RPTnsMiiManager owns them, and RPTnsPlayer uses one. One human can
 * control two players, and both then share the data.
 *
 * The skill is the number that the game shows. The difficulty (0-1) is not
 * shown: it decides how strong the CPUs are for this human.
 */
class RPTnsPlayerData : public RP_DEBUG_STUB_2 {
public:
    RPTnsPlayerData();
    virtual ~RPTnsPlayerData(); // at 0x8

    void SetPlayer(int player, RPSysKokeshiIcon* pIcon);
    void SetCpu(int index);
    void SetCpuDifficulty(f32 difficulty);
    void SetCpuId(int id) DECOMP_DONT_INLINE;

    int GetSkillInt(f32 skill) const;
    const wchar_t* GetProString() const;

    void SetPlayed();
    void UpdateDifficulty(f32 result);
    void UpdateSkill();
    void AddSkill(f32 value);

    u32 GetChannelMask() const;

    int GetPlayer() const {
        return mPlayer;
    }
    int GetChannel() const {
        return mChannel;
    }

public:
    int mPlayer;               // at 0x4, 0 for a CPU
    int mChannel;              // at 0x8, -1 for a CPU
    const wchar_t* mpName;     // at 0xC
    const wchar_t* mpPro;      // at 0x10, text for a pro
    int mHand;                 // at 0x14, 0 for right, 1 for left
    f32 mSkill;                // at 0x18
    f32 mDifficulty;           // at 0x1C, 0-1, follows mSuccess
    f32 mSuccess;              // at 0x20, 0-1.1, from the last results
    f32 mStartDifficulty;      // at 0x24, difficulty when the scene started
    int mCpuId;                // at 0x28, rank of the CPU, 0 is the strongest
    int mCpuIndex;             // at 0x2C, place of the CPU in RPSportsCpuData
    // These allow one update per game, also when one human has two players.
    // AddSkill does not check them, so it then counts twice
    BOOL mIsChangeDifficulty;  // at 0x30
    BOOL mIsChangeSkill;       // at 0x34
};

//! @}

#endif
