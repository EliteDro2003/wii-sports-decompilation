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
 * @details RPTnsPlayerManager owns it. The constructor creates everything that
 * the game mode needs.
 *
 * In a match there are eight CPUs. CPU i (0 to 3) is as good as player i, or
 * random when there is no such player. CPU i + 4 is its partner. In a training
 * game there is only the trainer, and the CPU functions return the trainer for
 * every CPU.
 *
 * A CPU has an ID and an index, see RPTnsPlayerData. The ID is its rank in
 * tennis: 0 is the strongest. The index is its place in RPSportsCpuData and in
 * the Mii database.
 */
class RPTnsMiiManager : public RP_DEBUG_STUB_2 {
public:
    enum {
        cPlayerNum = 4,
        cGroupNum = 5, //!< One group per player, and the shades without icons
        cCpuNum = 8,
        //! In a training game the trainer. In a match one more CPU, the partner
        //! of a single player
        cTrainer = cCpuNum,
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
    RPTnsAvatar* GetPlayerAvatar(int group, int player) const;

    void GetNextCpu(CpuSet* pSet, int cpu);

private:
    void CreateVs();
    void CreateTraining();

    int FindCpu(int id, const int* pUsed, int num) const DECOMP_DONT_INLINE;
    int FindRandomCpu(const int* pUsed, int num) const DECOMP_DONT_INLINE;

    void LoadResourceVs();
    void LoadResourceTraining();

public:
    // The last entry of each CPU array is cTrainer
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
