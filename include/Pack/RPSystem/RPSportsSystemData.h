#ifndef RP_SYSTEM_SPORTS_SYSTEM_DATA_H
#define RP_SYSTEM_SPORTS_SYSTEM_DATA_H
#include <Pack/types_pack.h>

#include <egg/core.h>

#include <revolution/WPAD.h>

//! @addtogroup rp_system
//! @{

/**
 * @brief The part of the Wii Sports save file that belongs to no single Mii
 *
 * It holds the players of the last games, the number of message board mails of
 * the day, and which training games are open. RPSysSaveData owns the only
 * lasting one. Others get a copy from RPSysSaveDataMgr, change it and set it
 * again.
 */
class RPSportsSystemData {
public:
    /**
     * @brief Training game ID
     * @details Same order as the buttons of the training menu, with the sports
     * from left to right. It is not the order of RPSportsPlayerData::ESport.
     */
    enum EGame {
        EGame_Tns_Renzoku,   //!< Returning Balls
        EGame_Tns_Neraiuchi, //!< Timing Your Swing
        EGame_Tns_Kabeuchi,  //!< Target Practice

        EGame_Bsb_Homerun,  //!< Hitting Home Runs
        EGame_Bsb_Uchiwake, //!< Swing Control
        EGame_Bsb_Renzoku,  //!< Batting Practice

        EGame_Bow_Spareget,   //!< Picking Up Spares
        EGame_Bow_Nagitaoshi, //!< Power Throws
        EGame_Bow_Gatetoshi,  //!< Spin Control

        EGame_Gol_Onepat,  //!< Putting
        EGame_Gol_Nearpin, //!< Hitting the Green
        EGame_Gol_Target,  //!< Target Practice

        EGame_Box_Sandbag,  //!< Working the Bag
        EGame_Box_Tamayoke, //!< Dodging
        EGame_Box_Mituchi,  //!< Throwing Punches

        EGame_Max,
    };

    //! Old data exists for each player count
    static const int OLD_DATA_LEN = 1 + 2 + 3 + 4;

public:
    RPSportsSystemData();

    void reset();

    void getOldData(s8* pIndex, u8 pAddr[WPAD_ADDR_LEN], s32 playerNum,
                    s32 playerNo) const;
    void setOldData(s8 index, const u8 pAddr[WPAD_ADDR_LEN], s32 playerNum,
                    s32 playerNo);

    void setPhysicalEndCount(u8 count);
    u8 getPhysicalEndCount() const;

    void setPhysicalEndLastDate(RPTime16 date);
    RPTime16 getPhysicalEndLastDate() const;

    void setGameOpenDemo(u8 idx, bool open);
    bool isGameOpenDemo(u8 idx) const;

    void setGameOpen(u8 idx, bool open);
    bool isGameOpen(u8 idx) const;

    void read(EGG::RamStream& rStrm);
    void write(EGG::RamStream& rStrm);

private:
    /**
     * @name Players of the last game with each player count
     * @details First the player of a one-player game, then the two players of a
     * two-player game, and so on. A game is only stored if each player had a
     * Mii of the console and a remote of their own.
     */
    /**@{*/
    //! Index in the Mii list of the console, or -1
    s8 mOldIndex[OLD_DATA_LEN]; // at 0x0
    //! Bluetooth address of the remote
    u8 mOldAddress[OLD_DATA_LEN][WPAD_ADDR_LEN]; // at 0xA
    /**@}*/

    //! Number of mails that went to the message board on mMailDate
    u8 mMailCount; // at 0x46
    //! Date of the last mail
    RPTime16 mMailDate; // at 0x48

    //! Saved, but never used
    u16 unk4A; // at 0x4A
    //! Saved, but never used
    u8 unk4C; // at 0x4C

    //! Two flags per training game: first all "demo" flags, then all "open"
    //! flags
    EGG::TBitFlag<u32> mFlags; // at 0x50
    //! Saved, but never used
    EGG::TBitFlag<u32> unk54; // at 0x54
};

//! @}

#endif
