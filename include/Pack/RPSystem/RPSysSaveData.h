#ifndef RP_SYSTEM_SAVE_DATA_H
#define RP_SYSTEM_SAVE_DATA_H
#include <Pack/types_pack.h>

#include <egg/core.h>

//! @addtogroup rp_system
//! @{

// Forward declarations
class RPPartyPlayerData;
class RPPartySystemData;
class RPSportsPlayerData;
class RPSportsSystemData;

/**
 * @brief The contents of the save file, as objects in memory
 *
 * RPSysSaveDataMgr owns the only one, and moves its data between the buffer of
 * the file and the objects here. The file has a signature, a version, the
 * system data, the data of 100 players and a checksum, in this order.
 *
 * Each player belongs to the Mii at the same place in the Mii list of the
 * console. Only the objects of the current pack exist.
 */
class RPSysSaveData {
public:
    //! Length of the player list
    static const int PLAYER_LIST_SIZE = 100;

public:
    RPSysSaveData();

    void reset();

    bool isErrorOccured() const;

    RPSportsPlayerData* getSportsPlayerData(u32 idx) const;
    void setSportsPlayerData(const RPSportsPlayerData* pPlayerData, u32 idx);

    RPSportsSystemData* getSportsSystemData() const;
    void setSportsSystemData(const RPSportsSystemData* pSystemData);

    RPPartyPlayerData* getPartyPlayerData(u32 idx) const;
    void setPartyPlayerData(const RPPartyPlayerData* pPlayerData, u32 idx);

    RPPartySystemData* getPartySystemData() const;
    void setPartySystemData(const RPPartySystemData* pSystemData);

    void read(EGG::RamStream& rStrm, const void* pRawSave);
    void write(EGG::RamStream& rStrm, const void* pRawSave) const;

    static u32 getSaveFileSize();

private:
    /**
     * @brief Errors of the last read
     */
    enum {
        EFlag_BadPack,    //!< The save file is not for this pack
        EFlag_BadVersion, //!< The save file is not for this version
        EFlag_BadCrc,     //!< The save file checksum is invalid
    };

    //! Name of the Pack Project game this save file is intended for
#if defined(PACK_SPORTS)
    static const u32 SIGNATURE_PACK = FOURCC('R', 'P', 'S', 'P');
#elif defined(PACK_PARTY)
    static const u32 SIGNATURE_PACK = FOURCC('R', 'P', 'P', 'T');
#endif

    //! Version of this save file
    static const u32 SIGNATURE_VERSION = FOURCC('0', '0', '0', '0');

private:
    static u32 calcCrc(const void* pData, u32 size);

private:
    //! Errors of the last read
    EGG::TBitFlag<u32> mFlags; // at 0x0

    //! Sports Pack system data
    RPSportsSystemData* mpSportsSystemData; // at 0x4
    //! Sports Pack player save data list
    RPSportsPlayerData* mpSportsPlayerList; // at 0x8

    //! Party Pack system save data
    RPPartySystemData* mpPartySystemData; // at 0xC
    //! Party Pack player save data list
    RPPartyPlayerData* mpPartyPlayerList; // at 0x10

    // The constructor sets these five to 0, and nothing else uses them
    u32 unk14;
    u32 unk18;
    u32 unk1C;
    u32 unk20;
    u32 unk24;
};

//! @}

#endif
