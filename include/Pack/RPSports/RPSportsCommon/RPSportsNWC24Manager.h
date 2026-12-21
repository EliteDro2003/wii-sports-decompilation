#ifndef RP_SPORTS_COMMON_NWC24_MANAGER_H
#define RP_SPORTS_COMMON_NWC24_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

#include <egg/core.h>

#include <stdarg.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief Sports Pack message board (NWC24) manager
 * @details Posts results to the Wii Message Board, with a daily limit for
 * fitness test results. It also wraps a few per-player and renderer queries
 * that the sports scenes share.
 */
class RPSportsNWC24Manager : public RPSysNwc24Manager {
public:
    /**
     * @brief Mail kind, which selects the daily limit
     */
    enum EMailType {
        EMailType_0,
        EMailType_1,
        EMailType_Unlimited, //!< Always posted
    };

public:
    /**
     * @brief Constructor
     *
     * @param pHeap Heap to use for allocations
     */
    explicit RPSportsNWC24Manager(EGG::Heap* pHeap);

    /**
     * @brief Destructor
     */
    virtual ~RPSportsNWC24Manager(); // at 0x8

    /**
     * @brief Posts a message board mail, within the daily limit
     *
     * @param pAltName Sender name
     * @param pMsg Message format string
     * @param date Post date
     * @param pAvatar Mii to attach
     * @param type Mail kind
     * @param argc Number of format arguments
     * @param ... Format arguments
     */
    void CommitMail(const wchar_t* pAltName, const wchar_t* pMsg,
                    RPTime16 date, const RPSysAvatar* pAvatar, int type,
                    int argc, ...);

    /**
     * @brief Posts a message board mail, within the daily limit
     *
     * @param pAltName Sender name
     * @param pMsg Message format string
     * @param date Post date
     * @param pAvatar Mii to attach
     * @param type Mail kind
     * @param argc Number of format arguments
     * @param argv Format arguments
     */
    void CommitMailV(const wchar_t* pAltName, const wchar_t* pMsg,
                     RPTime16 date, const RPSysAvatar* pAvatar, int type,
                     int argc, va_list argv);

    /**
     * @brief Tests whether the player has not played before
     *
     * @param player Player index
     */
    bool IsFirstPlay(s32 player);

    /**
     * @brief Records that the player has played
     *
     * @param player Player index
     */
    void SetFirstPlay(s32 player);

    /**
     * @brief Gets the renderer's current draw pass
     */
    static s32 GetDrawPass();

    /**
     * @brief Gets the renderer's current view
     */
    static u8 GetCurrentViewID();
};

//! @}

#endif
