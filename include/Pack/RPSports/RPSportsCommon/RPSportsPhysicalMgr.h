#ifndef RP_SPORTS_COMMON_PHYSICAL_MGR_H
#define RP_SPORTS_COMMON_PHYSICAL_MGR_H
#include <Pack/types_pack.h>

#include <revolution/OS.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysAvatar;

// NOTE: Only the class name is official (from upstream's unit name). The
// other names are guesses.

/**
 * @brief Rules and save data of the fitness test
 * @details A test has three events, one for each statistic. The events are
 * training games in a random order. The class chooses them, turns their scores
 * into the statistics and the fitness age, and keeps the results in the save
 * data of the first player.
 *
 * Nothing creates an instance: every function is static.
 */
class RPSportsPhysicalMgr {
public:
    //! Number of fitness test statistics
    static const int STAT_NUM = 3;

    /**
     * @brief Statistics of the fitness test
     */
    enum EStatType {
        EStatType_Speed,
        EStatType_Balance,
        EStatType_Stamina
    };

    /**
     * @brief Training game that can appear in the test
     */
    struct Event {
        s32 sport; // at 0x0, RPSportsPlayerData::ESport
        s32 game;  // at 0x4, RPSportsPlayerData::EGame
        s32 unk8;  // at 0x8, 1 in every event. Nothing reads it
    };

    /**
     * @brief Results of the tests taken in one month
     */
    struct MonthResult {
        //! Most tests listed for one month
        static const int ENTRY_MAX = 31;

        /**
         * @brief One test
         */
        struct Entry {
            RPTime16 date; // at 0x0
            u16 sum;       // at 0x2, sum of the three statistics
        };

        u16 num;                  // at 0x0
        Entry entries[ENTRY_MAX]; // at 0x2
    };

    /**
     * @brief Finished test, as sent to the message board
     */
    struct Result {
        s32 age;                    // at 0x0
        s32 prevAge;                // at 0x4, same as age in the first test
        RPTime16 firstDate;         // at 0x8, date of the first test
        RPTime16 date;              // at 0xA
        s32 count;                  // at 0xC, number of finished tests
        const RPSysAvatar* pAvatar; // at 0x10
    };

public:
    static void SelectEvents(s32* pSports, s32* pGames, BOOL allowBoxing);
    static BOOL HasBoxing(s32* pSports);
    static void GetMonthResult(RPTime16 today, int monthsAgo,
                               MonthResult* pResult);
    static OSCalendarTime GetCalendarTime(RPTime16 time) DECOMP_DONT_INLINE;

    static void StartAsync(s32* pSports, s32* pGames);
    static void EndAsync(const RPSysAvatar* pAvatar);
    static bool IsSaveFinish();
    static u8 CalcAge(u16 sum);
    static BOOL IsNewDate(RPTime16 date);
    static RPTime16 GetToday();
    static RPTime16 GetEndLastDate();
    static RPTime16 GetBeginLastDate();
    static u8 GetMonthDays(s32 year, s32 month);
    static u16 GetCurrentStat(int stat);
    static u16 GetLastStat(int stat);
    static BOOL IsFirstTest();
    static void FormatDate(u32 year, u32 month, u32 mday, wchar_t* pBuffer,
                           u32 size, int digits);

private:
    static Event SelectEvent(u32 num, u16 defaultIdx, const Event* pEvents,
                             BOOL allowBoxing);
    static void Start(s32* pSports, s32* pGames, BOOL async);
    static void End(const RPSysAvatar* pAvatar, BOOL async);
    static int GetEventStat(int sport, int game);
};

//! @}

#endif
