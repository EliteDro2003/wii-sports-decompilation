#ifndef RP_UTILITY_GAME_RESOURCE_MGR_H
#define RP_UTILITY_GAME_RESOURCE_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

#include <egg/core.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Holds the archives a sport scene loads its assets from
 */
class RPUtlGameResourceMgr : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief Archive type
     */
    enum EArchive {
        EArchive_GameCommon,   //!< Scene common archive
        EArchive_GameLocal,    //!< Scene local archive
        EArchive_GameStage,    //!< Scene stage archive (optional)
        EArchive_StaticCommon, //!< Static common archive
        EArchive_StaticLocal,  //!< Static local archive

        EArchive_Max
    };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPUtlGameResourceMgr* instance() {
        return spInstance;
    }

    /**
     * @brief Gets a file from one of the archives
     *
     * @param pName File name
     * @param archive Archive type
     */
    void* GetFile(const char* pName, EArchive archive);

    /**
     * @brief Loads the current scene's archives
     *
     * @param pStageName Stage archive name (optional)
     */
    void Load(const char* pStageName);

    /**
     * @brief Accesses one of the archives
     *
     * @param archive Archive type
     */
    EGG::Archive* GetArchive(EArchive archive) const {
        return mpArchives[archive];
    }

private:
    RPUtlGameResourceMgr() {
        int i = EArchive_Max - 1;
        do {
            mpArchives[i] = NULL;
        } while (--i >= 0);
    }
    virtual ~RPUtlGameResourceMgr(); // at 0x8

private:
    EGG::Archive* mpArchives[EArchive_Max]; // at 0x4

    static RPUtlGameResourceMgr* spInstance;
};

//! @}

#endif
