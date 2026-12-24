#ifndef RP_SPORTS_COMMON_CPU_DATA_H
#define RP_SPORTS_COMMON_CPU_DATA_H
#include <Pack/types_pack.h>

#include <egg/core.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysMiddleDB;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief The 60 computer-controlled players and their data (cpuData.bin)
 * @details RPSportsBaseScene owns it. The CPU players are the same people in
 * tennis, baseball and boxing. Each sport has its own order of them, from
 * strong to weak: ID 0 is the champion. The Find functions turn such an ID into
 * a player.
 */
class RPSportsCpuData {
public:
    //! Number of computer-controlled players
    static const int CPU_NUM = 60;

    /**
     * @brief One player's entry in cpuData.bin
     * @details A hand is 0 for right and 1 for left. The unknown values are
     * never read.
     */
    struct Param {
        s32 bsbBatHand;   // at 0x0
        s32 bsbPitchType; // at 0x4 (bit 0: hand, other bits: pitching form)
        s32 bsbId;        // at 0x8, position in the order of baseball
        s32 boxHand;      // at 0xC
        s32 boxId;        // at 0x10, position in the order of boxing
        s32 unk14;        // at 0x14
        s32 unk18;        // at 0x18
        s32 unk1C;        // at 0x1C
        s32 tnsHand;      // at 0x20
        s32 tnsId;        // at 0x24, position in the order of tennis
    };

    /**
     * @brief Computer-controlled player
     */
    class Cpu {
    public:
        Cpu();

        s32 GetIndex();

        s32 GetTnsHand();
        s32 GetBsbBatHand();
        s32 GetBsbPitchHand();
        s32 GetBsbPitchForm();
        s32 GetBoxHand();

        s32 GetTnsId() DECOMP_DONT_INLINE;
        s32 GetBsbId() DECOMP_DONT_INLINE;
        s32 GetBoxId() DECOMP_DONT_INLINE;

        const wchar_t* GetName();

    public:
        //! Entry in cpuData.bin
        Param* mpParam; // at 0x0
        //! Index of the player, also in the Mii database
        s32 mIndex; // at 0x4
    };

public:
    RPSportsCpuData();

    void LoadResource(EGG::Archive* pArchive);

    Cpu* GetCpu(int idx);

    Cpu* FindTns(s32 id);
    Cpu* FindBsb(s32 id);
    Cpu* FindBox(s32 id);

    s32 GetNum();

    /**
     * @brief Gets the Mii database with the players' Miis
     */
    RPSysMiddleDB* GetMiddleDB() const {
        return mpMiddleDB;
    }

private:
    //! cpuData.bin
    Param* mpParams; // at 0x0
    //! Players
    Cpu* mpCpus; // at 0x4
    //! Mii database with the players' Miis
    RPSysMiddleDB* mpMiddleDB; // at 0x8
};

//! @}

#endif
