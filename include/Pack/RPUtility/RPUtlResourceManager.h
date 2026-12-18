#ifndef RP_UTILITY_RESOURCE_MANAGER_H
#define RP_UTILITY_RESOURCE_MANAGER_H
#include <Pack/types_pack.h>

#include <egg/core.h>

//! @addtogroup rp_utility
//! @{

// NOTE: No official symbols exist for this class. Names are guesses.

/**
 * @brief Holds the archives a scene loads its assets from
 */
class RPUtlResourceManager {
public:
    /**
     * @brief Archive type
     */
    enum EArchive {
        EArchive_GameCommon,   //!< Scene common archive
        EArchive_GameLocal,    //!< Scene local archive
        EArchive_GameStage,    //!< Scene stage archive
        EArchive_StaticCommon, //!< Static common archive
        EArchive_StaticLocal,  //!< Static local archive

        EArchive_Max
    };

public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPUtlResourceManager* instance() {
        return spInstance;
    }

    /**
     * @brief Loads the current scene's common archive
     */
    void LoadGameCommonArchive();
    /**
     * @brief Loads the current scene's local archive
     */
    void LoadGameLocalArchive();
    /**
     * @brief Loads the specified stage archive
     *
     * @param pName Stage archive name
     */
    void LoadGameStageArchive(const char* pName);

    /**
     * @brief Gets a file from one of the archives
     *
     * @param pName File name
     * @param archive Archive type
     */
    void* GetFile(const char* pName, EArchive archive);

    /**
     * @brief Gets one of the archives
     *
     * @param archive Archive type
     */
    EGG::Archive* GetArchive(EArchive archive);

private:
    RPUtlResourceManager();
    virtual ~RPUtlResourceManager(); // at 0x8

private:
    EGG::Archive* mpArchives[EArchive_Max]; // at 0x4

    static RPUtlResourceManager* spInstance;
};

//! @}

#endif
