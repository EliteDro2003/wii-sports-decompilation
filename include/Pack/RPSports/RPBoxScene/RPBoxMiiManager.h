#ifndef RP_SPORTS_BOX_MII_MANAGER_H
#define RP_SPORTS_BOX_MII_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_6.h>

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
 */
class RPBoxMiiManager : public RP_DEBUG_STUB_6 {
public:
    //! Number of characters
    static const int ENTRY_MAX = 6;
    //! CPU opponent of a single player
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
    struct Entry {
        RPSysKokeshi* pKokeshi;  // at 0x0
        RPSysKokeshiIcon* pIcon; // at 0x4
        u32 flags;               // at 0x8
        s16 cpu;                 // at 0xC, see GetCpu
    };

public:
    RPBoxMiiManager();
    // Implicit destructor, at 0x8

    /**
     * @brief Destructor
     */
    virtual ~RPBoxMiiManager(); // at 0x8
    /**
     * @brief Chooses the characters and creates their models and icons
     */
    virtual void VF_0xC(); // at 0xC
    /**
     * @brief Loads the models and the animations
     */
    virtual void VF_0x10(); // at 0x10
    /**
     * @brief Clears the records of the bodies
     */
    virtual void VF_0x14(); // at 0x14

    /**
     * @brief Tests whether a character is the champion
     */
    bool IsChampion(u8 i);

    /**
     * @brief Gets the Boxing number of a CPU character
     * @details Looks up the CPU player of GetCpu in RPSportsCpuData and
     * returns its Boxing number.
     *
     * @param i Index of the character
     * @return Number, or -1 for a player
     */
    s16 GetBoxId(u8 i);

    /**
     * @brief Gets the index of a CPU character in RPSportsCpuData
     * @details This is the raw value of the entry. GetBoxId turns it into the
     * Boxing number.
     *
     * @param i Index of the character
     * @return Index, or -1 for a player
     */
    s16 GetCpu(u8 i);

    /**
     * @brief Gets the name of a character
     */
    const wchar_t* GetName(u8 i);

    /**
     * @brief Gets the skill level that the skill graph shows for a player
     */
    f32 GetSkillLevel(int player);

    /**
     * @brief Tests whether a character uses the left hand (guess)
     */
    BOOL IsLeftHanded(u8 i);
    /**
     * @brief Gets the models of a character
     *
     * @param i Index of the character
     * @param[out] ppModels Models: head, body, two gloves or mitts, two hands
     */
    void GetModels(u8 i, RPGrpModel** ppModels);

    RPSysKokeshi* GetKokeshi(u8 i) const {
        return mEntries[i].pKokeshi;
    }
    RPSysKokeshiIcon* GetIcon(u8 i) const {
        return mEntries[i].pIcon;
    }

public:
    RPSysMiddleDB* mpMiddleDB;     // at 0x10, Miis of the CPU characters
    Entry mEntries[ENTRY_MAX];     // at 0x14
    RPGrpModelRecord* mpRecords[2]; // at 0x74, guess
    u8 unk7C;                      // at 0x7C, next entry of mpRecords
    f32 unk80; // at 0x80, skill of the opponent, from 0 to 1
    u16 unk84; // at 0x84, Boxing number of the opponent, 0 is the best
};

//! @}

#endif
