#include <Pack/RPSports/RPSportsCommon/RPSportsMailMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalMgr.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsStaticMem.h>
#include <Pack/RPSystem/RPSportsPlayerData.h>
#include <Pack/RPSystem/RPSysPlayerMgr.h>
#include <Pack/RPSystem/RPSysProjectLocal.h>
#include <Pack/RPSystem/RPSysSaveDataMgr.h>
#include <Pack/RPSystem/RPSysSystem.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <revolution/OS.h>

// MATCH: The functions are written in reverse address order (-inline deferred).

typedef RPSportsPlayerData::ESport ESport;
typedef RPSportsPlayerData::EGame EGame;
typedef RPSportsPlayerData::EStat EStat;

//! Largest value of one statistic
static const int STAT_VALUE_MAX = 1000;
//! Number of tests in the history of the save data, without the last one
static const int HISTORY_NUM = 91;

//! Scale from each training game's score to its statistic
static const f32 sScoreScales[RPSportsPlayerData::ESport_Max]
                             [RPSportsPlayerData::EGame_Max] = {
                                 {1.356f, 1.97f, 1.157f},
                                 {1.147f, 1.076f, 1.0f},
                                 {1.977f, 1.386f, 2.246f},
                                 {1.656f, 1.566f, 2.601f},
                                 {1.989f, 1.605f, 1.762f},
};

//! Events that measure the speed
static const RPSportsPhysicalMgr::Event sSpeedEvents[] = {
    {0, 0, 1}, // Baseball: Hitting Home Runs
    {1, 2, 1}, // Tennis: Target Practice
    {4, 1, 1}, // Bowling: Power Throws
    {3, 2, 1}, // Boxing: Throwing Punches
};

//! Events that measure the balance
static const RPSportsPhysicalMgr::Event sBalanceEvents[] = {
    {0, 1, 1}, // Baseball: Swing Control
    {1, 1, 1}, // Tennis: Timing Your Swing
    {2, 0, 1}, // Golf: Putting
    {2, 1, 1}, // Golf: Hitting the Green
    {2, 2, 1}, // Golf: Target Practice
    {4, 0, 1}, // Bowling: Picking Up Spares
    {4, 2, 1}, // Bowling: Spin Control
    {3, 1, 1}, // Boxing: Dodging
};

//! Events that measure the stamina
static const RPSportsPhysicalMgr::Event sStaminaEvents[] = {
    {0, 2, 1}, // Baseball: Batting Practice
    {1, 0, 1}, // Tennis: Returning Balls
    {3, 0, 1}, // Boxing: Working the Bag
};

//! Every order of the three events
static const u16 sEventOrders[6][RPSportsPhysicalMgr::STAT_NUM] = {
    {0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0},
};

//! Events of each statistic
static const RPSportsPhysicalMgr::Event*
    sEventLists[RPSportsPhysicalMgr::STAT_NUM] = {sSpeedEvents, sBalanceEvents,
                                                  sStaminaEvents};

//! Number of events of each statistic
static const u16 sEventNums[RPSportsPhysicalMgr::STAT_NUM] = {4, 8, 3};
//! Event of each statistic for the first test, or when no other event is found
static const u16 sDefaultEvents[RPSportsPhysicalMgr::STAT_NUM] = {0, 5, 1};

/**
 * @brief Converts the score of an event to a statistic (0 to STAT_VALUE_MAX)
 */
static inline u16 CalcStat(u16 score, s32 sport, s32 game) {
    u16 stat = score * sScoreScales[sport][game];

    if (stat > STAT_VALUE_MAX) {
        stat = STAT_VALUE_MAX;
    }

    return stat;
}

/**
 * @brief Gets one of the six orders of the three events
 */
static inline const u16* GetOrder(int i) {
    return sEventOrders[i];
}

/**
 * @brief Gets the save data of the first player
 */
static inline RPSportsPlayerData* GetPlayerData() {
    return RP_GET_INSTANCE(RPSysPlayerMgr)->getPlayer(0)->getSportsPlayerData();
}

/**
 * @brief Chooses the three events of a test, one for each statistic
 * @details The order of the events is random too.
 *
 * @param[out] pSports Sport of each event
 * @param[out] pGames Training game of each event
 * @param allowBoxing Whether boxing events can be chosen
 */
void RPSportsPhysicalMgr::SelectEvents(s32* pSports, s32* pGames,
                                       BOOL allowBoxing) {
    u16 order = RPUtlRandom::getU32(ARRAY_SIZE(sEventOrders));
    Event event = SelectEvent(sEventNums[0], sDefaultEvents[0], sEventLists[0],
                        allowBoxing);
    pSports[GetOrder(order)[0]] = event.sport;
    pGames[GetOrder(order)[0]] = event.game;
    event = SelectEvent(sEventNums[1], sDefaultEvents[1], sEventLists[1],
                        allowBoxing);
    pSports[GetOrder(order)[1]] = event.sport;
    pGames[GetOrder(order)[1]] = event.game;
    event = SelectEvent(sEventNums[2], sDefaultEvents[2], sEventLists[2],
                        allowBoxing);
    pSports[GetOrder(order)[2]] = event.sport;
    pGames[GetOrder(order)[2]] = event.game;
}

/**
 * @brief Tests whether any of the three events is a boxing event
 *
 * @param pSports Sport of each event
 */
BOOL RPSportsPhysicalMgr::HasBoxing(s32* pSports) {
    for (int i = 0; i < STAT_NUM; i++) {
        if (pSports[i] == RPSportsPlayerData::ESport_Box) {
            return TRUE;
        }
    }

    return FALSE;
}

/**
 * @brief Lists the test results of one month
 * @details The last test comes first, then the history from new to old. Tests
 * after the current date are left out.
 *
 * @param today Current date
 * @param monthsAgo How many months to go back (at most 12)
 * @param[out] pResult Dates and sums of the statistics
 */
void RPSportsPhysicalMgr::GetMonthResult(RPTime16 today, int monthsAgo,
                                         MonthResult* pResult) {
    pResult->num = 0;

    RPSportsPlayerData* pData = GetPlayerData();

    OSCalendarTime cal = GetCalendarTime(today);

    int year = cal.year;
    int month = cal.month - monthsAgo;
    if (month < 0) {
        month += 12;
        year--;
    }

    RPTime16 date = pData->getPhysicalEndLastDate();
    if (date != 0 && today >= date) {
        OSCalendarTime endCal;
        endCal = GetCalendarTime(date);

        if (year == endCal.year && month == endCal.month) {
            u16 sum = 0;
            for (int i = 0; i < STAT_NUM; i++) {
                sum += pData->getPhysicalStat(static_cast<EStat>(i));
            }

            MonthResult::Entry* pEntry = &pResult->entries[pResult->num];
            pEntry->date = date;
            pEntry->sum = sum;
            pResult->num++;
        }
    }

    for (int i = 0; i < HISTORY_NUM; i++) {
        RPTime16 date = pData->getPhysicalDateHistory(i);

        if (date != 0 && today >= date) {
            OSCalendarTime histCal;
            histCal = GetCalendarTime(date);

            if (year == histCal.year && month == histCal.month) {
                u16 sum = pData->getPhysicalStatSumHistory(i);

                MonthResult::Entry* pEntry =
                    &pResult->entries[pResult->num];
                pEntry->date = date;
                pEntry->sum = sum;
                pResult->num++;

                if (static_cast<int>(pResult->num) >= MonthResult::ENTRY_MAX) {
                    break;
                }
            }
        }
    }
}

/**
 * @brief Expands a 16-bit date
 * @details The time of day is 0. The SDK fills in the days of the week and of
 * the year.
 *
 * @return Date, with the month counted from zero
 */
OSCalendarTime RPSportsPhysicalMgr::GetCalendarTime(RPTime16 time) {
    u32 year = 0;
    u32 month = 0;
    u32 mday = 0;
    RP_GET_INSTANCE(RPSysSystem)->getCalendarTime(&time, year, month, mday);

    OSCalendarTime cal;
    cal.sec = 0;
    cal.min = 0;
    cal.hour = 0;
    cal.mday = mday;
    cal.month = month - 1;
    cal.year = year;
    cal.wday = 0;
    cal.yday = 0;
    cal.msec = 0;
    cal.usec = 0;

    OSTicksToCalendarTime(OSCalendarTimeToTicks(&cal), &cal);
    return cal;
}

/**
 * @brief Starts a test and saves in the background
 */
void RPSportsPhysicalMgr::StartAsync(s32* pSports, s32* pGames) {
    Start(pSports, pGames, TRUE);
}

/**
 * @brief Records a finished test and saves in the background
 */
void RPSportsPhysicalMgr::EndAsync(const RPSysAvatar* pAvatar) {
    End(pAvatar, TRUE);
}

/**
 * @brief Tests whether the background save has finished
 */
bool RPSportsPhysicalMgr::IsSaveFinish() {
    return RP_GET_INSTANCE(RPSysSaveDataMgr)->isAsyncFinish();
}

/**
 * @brief Converts the sum of the three statistics to a fitness age
 * @details Divides the sum by the average scale of the 15 training games (about
 * 1.63). The age is 20 from a result of 1800 and 80 below 300. Between them it
 * follows straight lines through 30 at 1200 and 40 at 900, rounded down.
 *
 * @param sum Sum of the statistics
 */
u8 RPSportsPhysicalMgr::CalcAge(u16 sum) {
    f32 total = 0.0f;
    for (int i = 0; i < RPSportsPlayerData::ESport_Max; i++) {
        for (int j = 0; j < RPSportsPlayerData::EGame_Max; j++) {
            total += sScoreScales[i][j];
        }
    }

    total /= 15.0f;
    u16 score = sum / total;

    if (score >= 1800) {
        return 20;
    } else if (score >= 1200) {
        return 30.0f + (score - 1200) * (-10.0f / 600.0f);
    } else if (score >= 900) {
        return 40.0f + (score - 900) * (-10.0f / 300.0f);
    } else if (score >= 300) {
        return 80.0f + (score - 300) * (-40.0f / 600.0f);
    } else {
        return 80;
    }
}

/**
 * @brief Tests whether the save data has no test of a date
 * @details Checks the test in progress, the last finished test and the history.
 *
 * @param date Date
 */
BOOL RPSportsPhysicalMgr::IsNewDate(RPTime16 date) {
    RPSportsPlayerData* pData = GetPlayerData();

    RPTime16 beginDate = pData->getPhysicalBeginLastDate();
    if (beginDate == date) {
        return FALSE;
    }

    RPTime16 endDate = pData->getPhysicalEndLastDate();
    if (endDate == date) {
        return FALSE;
    }

    for (int i = 0; i < HISTORY_NUM; i++) {
        RPTime16 history = pData->getPhysicalDateHistory(i);
        if (history == date) {
            return FALSE;
        }
    }

    return TRUE;
}

/**
 * @brief Gets the current date
 */
RPTime16 RPSportsPhysicalMgr::GetToday() {
    return RP_GET_INSTANCE(RPSysSystem)->getCalendarTime16();
}

/**
 * @brief Gets the date of the last finished test
 *
 * @return Date, or 0 if no test was finished
 */
RPTime16 RPSportsPhysicalMgr::GetEndLastDate() {
    return GetPlayerData()->getPhysicalEndLastDate();
}

/**
 * @brief Gets the date when the last test was started, if it is not finished
 * @details A test that the player quit keeps its date.
 *
 * @return Date, or 0 if the last test was finished or there was none
 */
RPTime16 RPSportsPhysicalMgr::GetBeginLastDate() {
    return GetPlayerData()->getPhysicalBeginLastDate();
}

/**
 * @brief Gets the number of days in the month before the specified one
 *
 * @param year Year
 * @param month Month after the wanted one (zero-indexed)
 */
u8 RPSportsPhysicalMgr::GetMonthDays(s32 year, s32 month) {
    OSCalendarTime cal;
    cal.sec = 0;
    cal.min = 0;
    cal.hour = 0;
    cal.mday = 1;
    cal.month = month;
    cal.year = year;

    if (month > 11) {
        cal.month = month - 12;
        cal.year = year + 1;
    }

    cal.wday = 0;
    cal.yday = 0;
    cal.msec = 0;
    cal.usec = 0;

    // Step back from the first of the month to the last day before it
    OSTicksToCalendarTime(OSCalendarTimeToTicks(&cal) - 1, &cal);
    return cal.mday;
}

/**
 * @brief Gets a statistic of the test in progress
 * @details It comes from the event score in the static memory.
 *
 * @param stat Statistic (EStatType)
 * @return Statistic, or 0 if no event of the test measures it
 */
u16 RPSportsPhysicalMgr::GetCurrentStat(int stat) {
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    for (int i = 0; i < STAT_NUM; i++) {
        s32 sport, game;
        pStaticMem->GetPhysicalEvent(&sport, &game, i);

        if (stat == GetEventStat(sport, game)) {
            return CalcStat(pStaticMem->GetPhysicalScore(i), sport, game);
        }
    }

    return 0;
}

/**
 * @brief Gets a statistic of the last finished test
 * @details The save data has the statistics in the order of the events, so the
 * function first looks for the event that measures the wanted one.
 *
 * @param stat Statistic (EStatType)
 * @return Statistic, or 0 if no test was finished
 */
u16 RPSportsPhysicalMgr::GetLastStat(int stat) {
    RPSportsPlayerData* pData = GetPlayerData();

    if (pData->getPhysicalEndLastDate() != 0) {
        for (int i = 0; i < STAT_NUM; i++) {
            int event = pData->getPhysicalEvent(i);

            if (stat == GetEventStat(event / 3, event % 3)) {
                return pData->getPhysicalStat(static_cast<EStat>(i));
            }
        }
    }

    return 0;
}

/**
 * @brief Tests whether the player has never started a test
 */
BOOL RPSportsPhysicalMgr::IsFirstTest() {
    RPSportsPlayerData* pData = GetPlayerData();

    if (pData->getPhysicalEndCount() == 0 &&
        pData->getPhysicalBeginLastDate() == 0) {
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief Writes a date in the order used by the console's area
 * @details Japan has "year / month / day", the USA "month / day / year" and the
 * other areas "day / month / year". Germany has dots instead of the slashes.
 *
 * @param year Year
 * @param month Month (one-indexed)
 * @param mday Day of the month
 * @param[out] pBuffer Text buffer
 * @param size Buffer size (unused)
 * @param digits Number of year digits (two or four)
 */
void RPSportsPhysicalMgr::FormatDate(u32 year, u32 month, u32 mday,
                                     wchar_t* pBuffer, u32 /* size */,
                                     int digits) {
    RPSysProjectLocal::EArea area =
        RP_GET_INSTANCE(RPSysProjectLocal)->getLocale();

    // Separators
    switch (area) {
    case RPSysProjectLocal::EArea_Japan:
        pBuffer[digits] = L' ';
        (pBuffer + digits)[1] = L'/';
        (pBuffer + digits)[2] = L' ';
        (pBuffer + digits)[5] = L' ';
        (pBuffer + digits)[6] = L'/';
        (pBuffer + digits)[7] = L' ';
        break;

    case RPSysProjectLocal::EArea_Germany:
        pBuffer[2] = L' ';
        pBuffer[3] = L'.';
        pBuffer[4] = L' ';
        pBuffer[7] = L' ';
        pBuffer[8] = L'.';
        pBuffer[9] = L' ';
        break;

    default:
        pBuffer[2] = L' ';
        pBuffer[3] = L'/';
        pBuffer[4] = L' ';
        pBuffer[7] = L' ';
        pBuffer[8] = L'/';
        pBuffer[9] = L' ';
        break;
    }

    // Year
    int pos;

    switch (area) {
    case RPSysProjectLocal::EArea_Japan:
        pos = 0;
        break;

    default:
        pos = 10;
        break;
    }

    if (digits == 4) {
        pBuffer[pos] = L'0' + year / 1000;
        pBuffer[pos + 1] = L'0' + year % 1000 / 100;
        pos += 2;
    }

    pBuffer[pos] = L'0' + year % 100 / 10;
    pBuffer[pos + 1] = L'0' + year % 10;

    // Month
    switch (area) {
    case RPSysProjectLocal::EArea_Japan:
        pos = digits + 3;
        break;

    case RPSysProjectLocal::EArea_USA:
        pos = 0;
        break;

    default:
        pos = 5;
        break;
    }

    pBuffer[pos] = L'0' + month / 10;
    pBuffer[pos + 1] = L'0' + month % 10;

    // Day
    switch (area) {
    case RPSysProjectLocal::EArea_Japan:
        pos = digits + 8;
        break;

    case RPSysProjectLocal::EArea_USA:
        pos = 5;
        break;

    default:
        pos = 0;
        break;
    }

    pBuffer[pos] = L'0' + mday / 10;
    pBuffer[pos + 1] = L'0' + mday % 10;

    (pBuffer + digits)[10] = L'\0';
}

/**
 * @brief Chooses an event for one statistic
 * @details Draws up to 30 random events. It takes the first one that the
 * player has played in training and that was not in the last test. The default
 * event is used when no draw fits, and until the player has finished a test.
 *
 * @param num Number of events
 * @param defaultIdx Index of the default event
 * @param pEvents Events of the statistic
 * @param allowBoxing Whether boxing events can be chosen
 */
RPSportsPhysicalMgr::Event
RPSportsPhysicalMgr::SelectEvent(u32 num, u16 defaultIdx, const Event* pEvents,
                                 BOOL allowBoxing) {
    RPSportsPlayerData* pData = GetPlayerData();
    // MATCH: The casts change the registers
    RPSportsStaticMem* pStaticMem = static_cast<RPSportsStaticMem*>(
        static_cast<void*>(RPSportsStaticMem::instance()));
    u16 idx = 0;
    BOOL found = FALSE;

    if (pData->getPhysicalEndCount() == 0) {
        found = FALSE;
    } else {
        for (u32 i = 0; i < 30; i++) {
            idx = RPUtlRandom::getU32(num);

            if (pData->getTrainingPlayCount(
                    static_cast<ESport>(pEvents[idx].sport),
                    static_cast<EGame>(pEvents[idx].game)) != 0) {

                u8 event = pStaticMem->GetPhysicalEventIndex(
                    pEvents[idx].sport, pEvents[idx].game);

                BOOL same = FALSE;
                for (u32 j = 0; j < STAT_NUM; j++) {
                    if (event ==
                        pData->getPhysicalEvent(static_cast<u8>(j))) {
                        same = TRUE;
                        break;
                    }
                }

                if (!same &&
                    (allowBoxing ||
                     pEvents[idx].sport != RPSportsPlayerData::ESport_Box)) {
                    found = TRUE;
                    break;
                }
            }
        }
    }

    if (!found) {
        idx = defaultIdx;
    }

    return pEvents[idx];
}

/**
 * @brief Starts a test
 * @details Stores the events in the static memory, clears their scores and
 * saves the current date as the start of the test.
 *
 * @param pSports Sport of each event
 * @param pGames Training game of each event
 * @param async Whether to save in the background
 */
void RPSportsPhysicalMgr::Start(s32* pSports, s32* pGames, BOOL async) {
    RPSysPlayerMgr* pPlayerMgr = RP_GET_INSTANCE(RPSysPlayerMgr);
    RPSportsPlayerData* pData =
        pPlayerMgr->getPlayer(0)->getSportsPlayerData();
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    pStaticMem->SetPhysicalEvents(pSports, pGames);
    for (int i = 0; i < STAT_NUM; i++) {
        pStaticMem->SetPhysicalScore(0, i);
    }

    pData->setPhysicalBeginLastDate(
        RP_GET_INSTANCE(RPSysSystem)->getCalendarTime16());
    pPlayerMgr->saveAllData();

    RPSysSaveDataMgr* pSaveDataMgr = RP_GET_INSTANCE(RPSysSaveDataMgr);
    if (async) {
        pSaveDataMgr->saveAsync();
    } else {
        pSaveDataMgr->savePackFileSync();
    }
}

/**
 * @brief Records a finished test
 * @details The test gets the date when it was started. The results also go to
 * the message board.
 *
 * @param pAvatar Player's Mii (for the message board)
 * @param async Whether to save in the background
 */
void RPSportsPhysicalMgr::End(const RPSysAvatar* pAvatar, BOOL async) {
    RPSysPlayerMgr* pPlayerMgr = RP_GET_INSTANCE(RPSysPlayerMgr);
    RPSportsPlayerData* pData =
        pPlayerMgr->getPlayer(0)->getSportsPlayerData();
    RPSportsStaticMem* pStaticMem = RPSportsStaticMem::instance();

    RPTime16 testDate = pData->getPhysicalBeginLastDate();

    u16 count = pData->getPhysicalEndCount();
    if (count == 0) {
        pData->setPhysicalEndFirstDate(testDate);
    }
    if (count < 0xFFFF) {
        pData->setPhysicalEndCount(count + 1);
    }

    u16 prevSum = 0;

    // Move the last test to the front of the history. Entry 90 replaces the
    // oldest or an empty entry (date 0), then all entries move back by one.
    if (pData->getPhysicalEndLastDate() != 0) {
        prevSum = 0;
        for (int i = 0; i < STAT_NUM; i++) {
            prevSum += pData->getPhysicalStat(static_cast<EStat>(i));
        }

        RPTime16 oldest = testDate;
        int oldestIdx = HISTORY_NUM - 1;
        for (int i = HISTORY_NUM - 1; i >= 0; i--) {
            if (pData->getPhysicalDateHistory(i) < oldest) {
                oldest = pData->getPhysicalDateHistory(i);
                oldestIdx = i;
            }
        }

        u16 sum = pData->getPhysicalStatSumHistory(HISTORY_NUM - 1);
        RPTime16 date = pData->getPhysicalDateHistory(HISTORY_NUM - 1);
        pData->setPhysicalStatSumHistory(sum, oldestIdx);
        pData->setPhysicalDateHistory(date, oldestIdx);

        for (int i = HISTORY_NUM - 2; i >= 0; i--) {
            u16 sum = pData->getPhysicalStatSumHistory(i);
            RPTime16 date = pData->getPhysicalDateHistory(i);
            pData->setPhysicalStatSumHistory(sum, i + 1);
            pData->setPhysicalDateHistory(date, i + 1);
        }

        pData->setPhysicalStatSumHistory(prevSum, 0);
        pData->setPhysicalDateHistory(pData->getPhysicalEndLastDate(), 0);
    }

    // Store the statistics and the events of this test
    s32 sport, game;
    for (int i = 0; i < STAT_NUM; i++) {
        pStaticMem->GetPhysicalEvent(&sport, &game, i);
        pData->setPhysicalStat(
            CalcStat(pStaticMem->GetPhysicalScore(i), sport, game),
            static_cast<EStat>(i));
    }

    for (int i = 0; i < STAT_NUM; i++) {
        pStaticMem->GetPhysicalEvent(&sport, &game, i);
        pData->setPhysicalEvent(pStaticMem->GetPhysicalEventIndex(sport, game),
                                i);
    }

    u16 sum = 0;
    for (int i = 0; i < STAT_NUM; i++) {
        sum += pData->getPhysicalStat(static_cast<EStat>(i));
    }

    // Store the sum as the best one of each event, if it is higher
    for (int i = 0; i < STAT_NUM; i++) {
        pStaticMem->GetPhysicalEvent(&sport, &game, i);

        if (pData->getPhysicalStatSumBest(static_cast<ESport>(sport),
                                          static_cast<EGame>(game)) <
            sum) {
            pData->setPhysicalStatSumBest(sum, static_cast<ESport>(sport),
                                          static_cast<EGame>(game));
        }
    }

    // Post the results and save
    Result result;
    result.age = CalcAge(sum);

    if (pData->getPhysicalEndLastDate() != 0) {
        result.prevAge = CalcAge(prevSum);
    } else {
        result.prevAge = result.age;
    }

    result.firstDate = pData->getPhysicalEndFirstDate();
    result.date = testDate;
    result.count = pData->getPhysicalEndCount();
    result.pAvatar = pAvatar;

    pData->setPhysicalEndLastDate(testDate);
    pData->setPhysicalBeginLastDate(0);

    RPSportsMailMgr::GetInstance()->PostPhysical(&result);
    pPlayerMgr->saveAllData();

    RPSysSaveDataMgr* pSaveDataMgr = RP_GET_INSTANCE(RPSysSaveDataMgr);
    if (async) {
        pSaveDataMgr->saveAsync();
    } else {
        pSaveDataMgr->savePackFileSync();
    }
}

/**
 * @brief Finds the statistic that an event measures
 * @details The last loop uses the number of balance events for the shorter list
 * of the stamina events. That does no harm, because each of the 15 training
 * games is in one of the lists and is found before the end.
 *
 * @param sport Sport
 * @param game Training game
 * @return Statistic (EStatType)
 */
int RPSportsPhysicalMgr::GetEventStat(int sport, int game) {
    for (int i = 0; i < sEventNums[0]; i++) {
        if (sport == sEventLists[0][i].sport &&
            game == sEventLists[0][i].game) {
            return EStatType_Speed;
        }
    }

    int num = sEventNums[1];
    for (int i = 0; i < num; i++) {
        if (sport == sEventLists[1][i].sport &&
            game == sEventLists[1][i].game) {
            return EStatType_Balance;
        }
    }

    for (int i = 0; i < num; i++) {
        if (sport == sEventLists[2][i].sport &&
            game == sEventLists[2][i].game) {
            return EStatType_Stamina;
        }
    }

    return 0;
}
