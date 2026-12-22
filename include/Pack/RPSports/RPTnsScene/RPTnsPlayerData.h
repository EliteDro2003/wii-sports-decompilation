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
 * @brief Name, skill and controller of a player or a CPU
 */
class RPTnsPlayerData : public RP_DEBUG_STUB_2 {
public:
    RPTnsPlayerData();
    virtual ~RPTnsPlayerData(); // at 0x8

    /**
     * @brief Sets the data from a player of RPSportsPlayerMgr
     */
    void SetPlayer(int player, RPSysKokeshiIcon* pIcon);
    /**
     * @brief Sets the data from an index in RPSportsCpuData
     */
    void SetCpu(int index);
    /**
     * @brief Sets the CPU for a difficulty (0-1)
     */
    void SetCpuDifficulty(f32 difficulty);
    /**
     * @brief Sets the CPU with a tennis ID
     */
    void SetCpuId(int id) DECOMP_DONT_INLINE;

    int GetSkillInt(f32 skill) const;
    const wchar_t* GetProString() const;

    /**
     * @brief Marks the data as changed by a game
     */
    void SetPlayed();
    /**
     * @brief Updates the difficulty of the player after a game
     */
    void UpdateDifficulty(f32 result);
    /**
     * @brief Scales the skill once after a game
     */
    void UpdateSkill();
    void AddSkill(f32 value);

    /**
     * @brief Gets the bit of the player's controller, or 0 for a CPU
     */
    u32 GetChannelMask() const;

    int GetPlayer() const {
        return mPlayer;
    }
    int GetChannel() const {
        return mChannel;
    }

public:
    int mPlayer;               // at 0x4
    int mChannel;              // at 0x8, -1 for a CPU
    const wchar_t* mpName;     // at 0xC
    const wchar_t* mpPro;      // at 0x10
    int mHand;                 // at 0x14
    f32 mSkill;                // at 0x18
    f32 mDifficulty;           // at 0x1C
    f32 mSuccess;              // at 0x20
    f32 mStartDifficulty;      // at 0x24
    int mCpuId;                // at 0x28
    int mCpuIndex;             // at 0x2C
    BOOL mIsChangeDifficulty;  // at 0x30
    BOOL mIsChangeSkill;       // at 0x34
};

//! @}

#endif
