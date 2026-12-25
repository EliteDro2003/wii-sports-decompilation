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
 * @details Posts results to the Wii Message Board, with a limit for each
 * day. The save data has the number of mails of the last day. The class also
 * keeps the mark of players that have played.
 */
class RPSportsNwc24Manager : public RPSysNwc24Manager {
public:
    /**
     * @brief Kind of mail, which selects the daily limit
     */
    enum EMailType {
        // All kinds count as mails of the day
        EMailType_Normal,    //!< Posted if the day has fewer than 20 mails
        EMailType_Rare,      //!< All gold medals, for example: fewer than 30
        EMailType_Unlimited, //!< Always posted
    };

public:
    explicit RPSportsNwc24Manager(EGG::Heap* pHeap);
    virtual ~RPSportsNwc24Manager(); // at 0x8

    void CommitMail(const wchar_t* pAltName, const wchar_t* pMsg,
                    RPTime16 date, const RPSysAvatar* pAvatar, int type,
                    int argc, ...);
    void CommitMailV(const wchar_t* pAltName, const wchar_t* pMsg,
                     RPTime16 date, const RPSysAvatar* pAvatar, int type,
                     int argc, va_list argv);

    bool IsFirstPlay(s32 player);
    void SetFirstPlay(s32 player);
};

//! @}

#endif
