#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>
#include <RPSports/RPSportsCommon/RPSportsNwc24Manager.h>

#include <stdarg.h>

//! Posts allowed per day, by mail kind
static const u16 sMailLimits[] = {20, 30, 0xFFFF};

/**
 * @brief Constructor
 *
 * @param pHeap Heap to use for allocations
 */
RPSportsNwc24Manager::RPSportsNwc24Manager(EGG::Heap* pHeap)
    : RPSysNwc24Manager(pHeap) {}

/**
 * @brief Destructor
 */
RPSportsNwc24Manager::~RPSportsNwc24Manager() {}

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
void RPSportsNwc24Manager::CommitMail(const wchar_t* pAltName,
                                      const wchar_t* pMsg, RPTime16 date,
                                      const RPSysAvatar* pAvatar, int type,
                                      int argc, ...) {
    va_list list;
    va_start(list, argc);
    CommitMailV(pAltName, pMsg, date, pAvatar, type, argc, list);
    va_end(list);
}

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
void RPSportsNwc24Manager::CommitMailV(const wchar_t* pAltName,
                                       const wchar_t* pMsg, RPTime16 date,
                                       const RPSysAvatar* pAvatar, int type,
                                       int argc, va_list argv) {
    RPSysSaveDataMgr* pSaveMgr = RPSysSaveDataMgr::GetInstance();
    RPSportsSystemData data = pSaveMgr->getSportsSystemData();

    u8 count;
    if (date == data.getPhysicalEndLastDate()) {
        count = data.getPhysicalEndCount();
    } else {
        count = 0;
    }

    bool success = false;
    if (sMailLimits[type] > count || type == EMailType_Unlimited) {
        success =
            commitMail(pAltName, pMsg, date, pAvatar, argc, argv);
    }

    if (count < 0xFF && success) {
        data.setPhysicalEndLastDate(date);
        data.setPhysicalEndCount(count + 1);
        pSaveMgr->setSportsSystemData(data);
    }
}

/**
 * @brief Tests whether the player has played before
 * @details True after the first game or fitness test, in spite of the name.
 *
 * @param player Player index
 */
bool RPSportsNwc24Manager::IsFirstPlay(s32 player) {
    return RPSysPlayerMgr::GetInstance()
        ->getPlayer(player)
        ->getSportsPlayerData()
        ->isFirstPlay();
}

/**
 * @brief Records that the player has played
 *
 * @param player Player index
 */
void RPSportsNwc24Manager::SetFirstPlay(s32 player) {
    RPSysPlayerMgr::GetInstance()
        ->getPlayer(player)
        ->getSportsPlayerData()
        ->setFirstPlay();
}
