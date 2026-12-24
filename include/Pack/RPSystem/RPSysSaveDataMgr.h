#ifndef RP_SYSTEM_SAVE_DATA_MGR_H
#define RP_SYSTEM_SAVE_DATA_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSingleton.h>
#include <Pack/RPSystem/RPPartyPlayerData.h>
#include <Pack/RPSystem/RPPartySystemData.h>
#include <Pack/RPSystem/RPSportsPlayerData.h>
#include <Pack/RPSystem/RPSportsSystemData.h>

#include <egg/core.h>

#include <revolution/OS.h>

//! @addtogroup rp_system
//! @{

// Forward declarations
class RPSysSaveData;

/**
 * @brief Loads and saves the save file and its banner, and holds the save data
 *
 * RPSysSystem creates it. The boot scene prepares the banner. Then
 * RPUtlLoadSaveDataScene looks for the files, creates them when they are
 * missing, and loads the save data. After that, the game reads and writes the
 * copy in memory, and asks for a save when something has changed.
 *
 * The "Sync" functions do their work at once. The "Async" functions leave it to
 * the NAND thread; wait for isAsyncFinish after them. The return value of a
 * request says whether it started, not whether it succeeded: use isErrorOccured
 * for that.
 *
 * When a save fails, update() asks the player whether to go on without saving.
 */
class RPSysSaveDataMgr : public IRPSysHostIOSocket {
    RP_SINGLETON_DECL_EX(RPSysSaveDataMgr);

public:
    /**
     * @brief Banner file type
     */
    enum EBannerType {
        EBannerType_Real, //!< Banner file in the home directory
        EBannerType_Temp, //!< Banner file in the temporary directory

        EBannerType_Max
    };

public:
    /**
     * @name Access save data
     */
    /**@{*/
    RPSportsPlayerData getSportsPlayerData(s32 idx) const;
    void setSportsPlayerData(const RPSportsPlayerData& rPlayerData, s32 idx);

    RPSportsSystemData getSportsSystemData() const;
    void setSportsSystemData(const RPSportsSystemData& rSystemData);

    RPPartyPlayerData getPartyPlayerData(s32 idx) const;
    void setPartyPlayerData(const RPPartyPlayerData& rPlayerData, s32 idx);

    RPPartySystemData getPartySystemData() const;
    void setPartySystemData(const RPPartySystemData& rSystemData);
    /**@}*/

    /**
     * @name Prepare save data
     */
    /**@{*/
    bool existPackFileSync();
    bool existPackFileAsync();
    bool existNandMemoryAsync();

    bool createPackFileSync();
    bool createPackFileAsync();
    bool deletePackFileSync();
    bool savePackFileSync();

    bool loadAsync();
    bool saveAsync();

    void loadSync();
    void saveSync();
    /**@}*/

    /**
     * @name State checking
     */
    /**@{*/
    bool isAsyncFinish() const;
    bool isNandAccessFinish() const;

    bool isPackFileExist() const;
    bool isNandMemoryExist() const;

    bool isSaveFileBroken() const;
    bool isErrorOccured() const;

    /**
     * @brief Inline copy of isErrorOccured, used by update. The name is a guess
     */
    bool isSaveError() const {
        bool error = false;

        if (!mFlags.onBit(EFlag_DisableSave) &&
            (mFlags.onBit(EFlag_NandError) || mFlags.onBit(EFlag_13))) {
            error = true;
        }

        return error;
    }
    /**@}*/

    void setSaveDisable(bool disable);

    /**
     * @name NAND
     */
    /**@{*/
    u32 getNandCheckAnswer() const;
    s32 getErrorCode() const;

    u32 getUserBlockSize() const;
    u32 getSaveFileNum() const;

    void finishNandAccess();
    /**@}*/

    void update(bool display);

    void initBanner();

private:
    /**
     * @brief Bitflag indices
     */
    enum {
        EFlag_NandMemoryExist, //!< The NAND has enough room for both files
        EFlag_BannerFileExist, //!< The banner file exists on the NAND
        EFlag_SaveFileExist,   //!< The save file exists on the NAND
        EFlag_3,
        EFlag_DisableSave, //!< Saving is disabled
        EFlag_5,
        EFlag_6,
        EFlag_7,
        EFlag_NandAccess,  //!< The NAND thread has a request of this class
        EFlag_AsyncSave,   //!< A save of saveAsync is not finished (see update)
        EFlag_ErrorWindow, //!< The error window of a failed save is open
        EFlag_11,
        EFlag_NandError, //!< A NAND operation failed since the last request
        EFlag_13,        //!< Handled like EFlag_NandError, but never set
        EFlag_14,
    };

    /**
     * @brief banner.tpl file indices
     */
    enum ETplIndex {
        ETplIndex_BannerTexture, //!< Banner texture
        ETplIndex_IconTexture,   //!< Icon texture
    };

    //! VF work memory size
    static const u32 VF_WORK_SIZE = OS_MEM_KB_TO_B(16);

    //! NAND save file banner size
    static const u32 SAVE_BANNER_SIZE = NAND_BANNER_SIZE(1);

    //! Number of files written when saving
#if defined(PACK_SPORTS)
    static const u32 SAVE_FILE_NUM = 2; // RPSports.dat, banner.bin
#elif defined(PACK_PARTY)
    static const u32 SAVE_FILE_NUM = 2; // RPParty.dat, banner.bin
#endif

    //! Number of icon texture frames in the save banner
    static const u32 BANNER_ICON_FRAME_NUM = 1;

private:
    void checkContinueReject();

    void existNandMemorySync() DECOMP_DONT_INLINE;

    void existSaveFile();
    void createBannerFile();
    void deleteBannerFile();
    void saveBannerFile(EBannerType type);

    void existBannerFile();
    void deleteSaveFile();

    /**
     * @name Thread functions
     */
    /**@{*/
    static void existPackFileFunc(void* pArg);
    static void existNandMemoryFunc(void* pArg);

    static void createPackFileFunc(void* pArg);

    static void loadDataFunc(void* pArg);
    static void saveDataFunc(void* pArg);
    /**@}*/

private:
    //! Banner file names
    static const char* BANNER_FILE_NAMES[EBannerType_Max];
    //! Save file name
    static const char* SAVE_FILE_NAME;

    //! Status flags
    EGG::TBitFlag<u32> mFlags; // at 0x8

    //! Last NAND operation result
    s32 mNandErrorCode; // at 0xC
    //! The constructor sets it to 0, and nothing else uses it
    u32 unk10; // at 0x10
    //! Answer of NANDCheck (NAND_CHECK_* flags). 0 when there is enough room
    u32 mNandCheckAnswer; // at 0x14

    //! Save file (`RPSports.dat`) size
    u32 mSaveFileSize; // at 0x18
    //! Save banner (`banner.bin`) size
    u32 mBannerFileSize; // at 0x1C
    //! Size of both files together, each rounded up to whole NAND clusters
    u32 mClusterFileSize; // at 0x20

    //! Banner file binary
    NANDBanner* mpBannerFile; // at 0x24
    //! Save file binary
    u8* mpSaveFile; // at 0x28

    //! Game save data
    RPSysSaveData* mpSaveData; // at 0x2C
};

//! @}

#endif
