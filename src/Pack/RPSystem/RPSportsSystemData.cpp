#include <Pack/RPSystem.h>

#include <revolution/WPAD.h>

/**
 * @brief Constructor
 */
RPSportsSystemData::RPSportsSystemData() {
    reset();
}

/**
 * @brief Resets the data to a default save state
 */
void RPSportsSystemData::reset() {
    for (int i = 0; i < OLD_DATA_LEN; i++) {
        mOldIndex[i] = -1;

        for (int j = 0; j < WPAD_ADDR_LEN; j++) {
            mOldAddress[i][j] = 0;
        }
    }

    mMailCount = 0;
    mMailDate = 0;

    unk4A = 0;
    unk4C = 0;

    mFlags.makeAllZero();
    unk54.makeAllZero();
}

/**
 * @brief Gets the old data for the specified player count and player index
 *
 * @param[out] pIndex Index in the Mii list of the console, or -1
 * @param[out] pAddr Remote Bluetooth address
 * @param playerNum Player count
 * @param playerNo Player index
 */
void RPSportsSystemData::getOldData(s8* pIndex, u8 pAddr[WPAD_ADDR_LEN],
                                    s32 playerNum, s32 playerNo) const {
    u32 rel2Abs[RP_MAX_CONTROLLERS] = {
        0,             // 1 player
        0 + 1,         // 2 players
        0 + 1 + 2,     // 3 players
        0 + 1 + 2 + 3, // 4 players
    };

    u32 absIdx = rel2Abs[--playerNum] + playerNo;

    *pIndex = mOldIndex[absIdx];

    for (int i = 0; i < WPAD_ADDR_LEN; i++) {
        pAddr[i] = mOldAddress[absIdx][i];
    }
}

/**
 * @brief Sets the old data for the specified player count and player index
 *
 * @param index Index in the Mii list of the console, or -1
 * @param pAddr Remote Bluetooth address
 * @param playerNum Player count
 * @param playerNo Player index
 */
void RPSportsSystemData::setOldData(s8 index, const u8 pAddr[WPAD_ADDR_LEN],
                                    s32 playerNum, s32 playerNo) {
    u32 rel2Abs[RP_MAX_CONTROLLERS] = {
        0,             // 1 player
        0 + 1,         // 2 players
        0 + 1 + 2,     // 3 players
        0 + 1 + 2 + 3, // 4 players
    };

    u32 absIdx = rel2Abs[--playerNum] + playerNo;

    mOldIndex[absIdx] = index;

    for (int i = 0; i < WPAD_ADDR_LEN; i++) {
        mOldAddress[absIdx][i] = pAddr[i];
    }
}

/**
 * @brief Sets the number of mails that went to the message board today
 * @details The name says "number of finished fitness tests", but only
 * RPSportsNwc24Manager uses it, to limit the mails of a day.
 */
void RPSportsSystemData::setPhysicalEndCount(u8 count) {
    mMailCount = count;
}

/**
 * @brief Gets the number of mails that went to the message board on the date of
 * getPhysicalEndLastDate
 */
u8 RPSportsSystemData::getPhysicalEndCount() const {
    return mMailCount;
}

/**
 * @brief Sets the date of the last mail to the message board
 */
void RPSportsSystemData::setPhysicalEndLastDate(RPTime16 date) {
    mMailDate = date;
}

/**
 * @brief Gets the date of the last mail to the message board
 */
RPTime16 RPSportsSystemData::getPhysicalEndLastDate() const {
    return mMailDate;
}

/**
 * @brief Sets whether the specified training game can be played
 * @details RPSportsLytTrainingMenu sets this when it shows a new game, and
 * always for the first game of each sport.
 *
 * @param idx Training game index
 * @param open Whether the game can be played
 */
void RPSportsSystemData::setGameOpenDemo(u8 idx, bool open) {
    return mFlags.changeBit(idx, open);
}

/**
 * @brief Tests whether the specified training game can be played
 *
 * @param idx Training game index
 */
bool RPSportsSystemData::isGameOpenDemo(u8 idx) const {
    return mFlags.onBit(idx);
}

/**
 * @brief Sets whether the specified training game is to be unlocked
 * @details After a training game, UnlockNextGame sets this for the next game of
 * the sport, also when that one is open already. After the last game, it sets
 * it for the same game. The training menu then clears the flag and sets the
 * "demo" flag instead.
 *
 * @param idx Training game index
 * @param open Whether the menu has yet to open the game
 */
void RPSportsSystemData::setGameOpen(u8 idx, bool open) {
    // First set of EGame bits is for demo
    return mFlags.changeBit(EGame_Max + idx, open);
}

/**
 * @brief Tests whether the specified training game is to be unlocked
 *
 * @param idx Training game index
 */
bool RPSportsSystemData::isGameOpen(u8 idx) const {
    // First set of EGame bits is for demo
    return mFlags.onBit(EGame_Max + idx);
}

/**
 * @brief Deserializes this object from the specified stream
 *
 * @param rStrm Memory stream
 */
void RPSportsSystemData::read(EGG::RamStream& rStrm) {
    for (int i = 0; i < OLD_DATA_LEN; i++) {
        mOldIndex[i] = rStrm.read_s8();

        for (int j = 0; j < WPAD_ADDR_LEN; j++) {
            mOldAddress[i][j] = rStrm.read_u8();
        }
    }

    mMailCount = rStrm.read_u8();
    mMailDate = rStrm.read_u16();
    unk4A = rStrm.read_u16();
    unk4C = rStrm.read_u8();
    mFlags = rStrm.read_u32();
    unk54 = rStrm.read_u32();
}

/**
 * @brief Serializes this object to the specified stream
 *
 * @param rStrm Memory stream
 */
void RPSportsSystemData::write(EGG::RamStream& rStrm) {
    for (int i = 0; i < OLD_DATA_LEN; i++) {
        rStrm.write_s8(mOldIndex[i]);

        for (int j = 0; j < WPAD_ADDR_LEN; j++) {
            rStrm.write_u8(mOldAddress[i][j]);
        }
    }

    rStrm.write_u8(mMailCount);
    rStrm.write_u16(mMailDate);
    rStrm.write_u16(unk4A);
    rStrm.write_u8(unk4C);
    rStrm.write_u32(mFlags);
    rStrm.write_u32(unk54);
}
