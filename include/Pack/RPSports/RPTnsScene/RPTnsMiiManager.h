#ifndef RP_SPORTS_TNS_MII_MANAGER_H
#define RP_SPORTS_TNS_MII_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPSysKokeshiIcon;
class RPTnsAvatar;
class RPTnsPlayerData;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the avatars, icons and data of the players and the CPUs
 *
 * @details The CPU functions fall back to the trainer when a CPU does not
 * exist.
 */
class RPTnsMiiManager : public RP_DEBUG_STUB_2 {
public:
    enum {
        cPlayerNum = 4,
        cGroupNum = 5, // The last group is dark and has no icons
        cCpuNum = 8,
        cTrainer = cCpuNum, // Kept after the CPUs
        cCpuMax,
    };

    /**
     * @brief Everything that belongs to one CPU
     */
    struct CpuSet {
        RPTnsAvatar* pAvatar;         // at 0x0
        RPTnsPlayerData* pData;       // at 0x4
        RPSysKokeshiIcon* pIcon;      // at 0x8
        RPSysKokeshiIcon* pColorIcon; // at 0xC
    };

public:
    RPTnsMiiManager();
    virtual ~RPTnsMiiManager(); // at 0x8

    void LoadResource();
    void Reset();

    RPSysKokeshiIcon* GetCpuColorIcon(int cpu) const;
    RPSysKokeshiIcon* GetPlayerColorIcon(int player) const;
    RPSysKokeshiIcon* GetCpuIcon(int cpu) const;
    RPSysKokeshiIcon* GetPlayerIcon(int player) const;
    RPTnsPlayerData* GetCpuData(int cpu) const;
    RPTnsPlayerData* GetPlayerData(int player) const;
    RPTnsAvatar* GetCpuAvatar(int cpu) const;
    /**
     * @brief Gets an avatar of a player
     *
     * @param group Player that the avatar looks like
     * @param player Player that uses the avatar
     */
    RPTnsAvatar* GetPlayerAvatar(int group, int player) const;

    /**
     * @brief Gets the CPU that is one step stronger or weaker than another
     */
    void GetNextCpu(CpuSet* pSet, int cpu) const;

private:
    /**
     * @brief Creates everything for a game against others
     */
    void CreateVs();
    /**
     * @brief Creates everything for a training game
     */
    void CreateTraining();

    /**
     * @brief Finds a CPU that is not in use, starting at a given one
     *
     * @param cpu First CPU to try
     * @param pUsed CPUs in use
     * @param num Number of CPUs in use
     */
    int FindCpu(int cpu, const int* pUsed, int num) const DECOMP_DONT_INLINE;
    /**
     * @brief Finds a CPU that is not in use, starting at a random one
     */
    int FindRandomCpu(const int* pUsed, int num) const DECOMP_DONT_INLINE;

    void LoadResourceVs();
    void LoadResourceTraining();

public:
    // The last entry of each CPU array is the trainer
    RPTnsAvatar* mpPlayerAvatars[cGroupNum][cPlayerNum]; // at 0x4
    RPTnsAvatar* mpCpuAvatars[cCpuMax];                  // at 0x54
    RPSysKokeshiIcon* mpPlayerIcons[cGroupNum];          // at 0x78
    RPSysKokeshiIcon* mpCpuIcons[cCpuMax];               // at 0x8C
    RPSysKokeshiIcon* mpPlayerColorIcons[cGroupNum];     // at 0xB0
    RPSysKokeshiIcon* mpCpuColorIcons[cCpuMax];          // at 0xC4
    RPTnsPlayerData* mpPlayerDatas[cGroupNum];           // at 0xE8
    RPTnsPlayerData* mpCpuDatas[cCpuMax];                // at 0xFC
};

//! @}

#endif
