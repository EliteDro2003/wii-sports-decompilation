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
 * @brief Parameters of the computer-controlled players (cpuData.bin)
 * (RPSportsCpuData.cpp)
 */
class RPSportsCpuData {
public:
    //! Number of computer-controlled players
    static const int CPU_NUM = 60;

    /**
     * @brief One player's entry in cpuData.bin
     */
    struct Param {
        s32 bsbBatHand;   // at 0x0
        s32 bsbPitchType; // at 0x4 (bit 0: hand, other bits: pitching form)
        s32 bsbId;        // at 0x8
        s32 boxHand;      // at 0xC
        s32 boxId;        // at 0x10
        s32 unk14;        // at 0x14
        s32 unk18;        // at 0x18
        s32 unk1C;        // at 0x1C
        s32 tnsHand;      // at 0x20
        s32 tnsId;        // at 0x24
    };

    /**
     * @brief Computer-controlled player
     */
    class Cpu {
    public:
        Cpu();

        /**
         * @brief Gets the player's index, which is also its Mii index
         */
        s32 GetIndex();

        s32 GetTnsHand();
        s32 GetBsbBatHand();
        s32 GetBsbPitchHand();
        s32 GetBsbPitchForm();
        s32 GetBoxHand();

        /**
         * @brief Gets the player's position in the Tennis opponent order
         */
        s32 GetTnsId() DECOMP_DONT_INLINE;
        /**
         * @brief Gets the player's position in the Baseball opponent order
         */
        s32 GetBsbId() DECOMP_DONT_INLINE;
        /**
         * @brief Gets the player's position in the Boxing opponent order
         */
        s32 GetBoxId() DECOMP_DONT_INLINE;

        /**
         * @brief Gets the player's name
         */
        const wchar_t* GetName();

    public:
        //! Entry in cpuData.bin
        Param* mpParam; // at 0x0
        //! Player index
        s32 mIndex; // at 0x4
    };

public:
    /**
     * @brief Constructor
     */
    RPSportsCpuData();

    /**
     * @brief Loads cpuData.bin
     *
     * @param pArchive Archive with the file
     */
    void LoadResource(EGG::Archive* pArchive);

    /**
     * @brief Gets a player by index
     */
    Cpu* GetCpu(int idx);

    /**
     * @brief Finds a player by Tennis ID
     */
    Cpu* FindTns(s32 id);
    /**
     * @brief Finds a player by Baseball ID
     */
    Cpu* FindBsb(s32 id);
    /**
     * @brief Finds a player by Boxing ID
     */
    Cpu* FindBox(s32 id);

    /**
     * @brief Gets the number of players
     */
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
