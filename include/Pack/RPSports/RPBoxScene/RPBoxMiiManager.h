#ifndef RP_SPORTS_BOX_MII_MANAGER_H
#define RP_SPORTS_BOX_MII_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDohObjBase.h>

//! @addtogroup rp_box
//! @{

// Forward declarations
class RPGrpModel;
class RPGrpModelRecord;
class RPSysKokeshi;
class RPSysKokeshiIcon;
class RPSysMiddleDB;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owns the Mii characters of the scene
 * @details RPBoxObjManager owns it. When the scene starts, it picks the
 * characters: the Miis of the players, the opponent for one player, and the
 * trainer. The better the player, the better the opponent. RPBoxGlove takes the
 * models of its boxer from here.
 */
class RPBoxMiiManager : public RPUtlDohObjBase {
public:
    //! Number of characters, the first ones are the players
    static const int ENTRY_MAX = 6;
    //! CPU opponent of a single player, created in all modes
    static const int ENTRY_OPPONENT = 4;
    //! Character of the trainer
    static const int ENTRY_TRAINER = 5;
    //! CPU character who is the champion
    static const int CPU_CHAMPION = 24;

    enum {
        EFlag_Player = 1 << 0, //!< The Mii of a player
        EFlag_Used = 1 << 1,   //!< Has models and an icon
    };

    /**
     * @brief One character
     */
    struct Character {
        RPSysKokeshi* pKokeshi;  // at 0x0
        RPSysKokeshiIcon* pIcon; // at 0x4
        u32 flags;               // at 0x8
        s16 cpu;                 // at 0xC, see GetCpu
    };

public:
    RPBoxMiiManager();

    virtual ~RPBoxMiiManager();  // at 0x8
    virtual void Create();       // at 0xC
    virtual void LoadResource(); // at 0x10
    virtual void Reset();        // at 0x14

    bool IsChampion(u8 i);
    s16 GetBoxId(u8 i);
    s16 GetCpu(u8 i);
    const wchar_t* GetName(u8 i);
    f32 GetSkillLevel(int player);
    BOOL IsLeftHanded(u8 i);
    void GetModels(u8 i, RPGrpModel** ppModels);

    RPSysKokeshi* GetKokeshi(u8 i) const {
        return mEntries[i].pKokeshi;
    }
    RPSysKokeshiIcon* GetIcon(u8 i) const {
        return mEntries[i].pIcon;
    }

public:
    RPSysMiddleDB* mpMiddleDB;     // at 0x10, Miis of the CPU characters
    Character mEntries[ENTRY_MAX]; // at 0x14
    //! Motion of two bodies for the replay
    RPGrpModelRecord* mpRecords[2]; // at 0x74
    u8 mRecordIndex;                // at 0x7C, next one for GetModels
    f32 mOpponentSkill;             // at 0x80, from 0 to 1, for RPBoxCtrlCpu
    u16 mOpponentBoxId;             // at 0x84, see GetBoxId, 0 is the champion
};

//! @}

#endif
