#ifndef RP_SPORTS_COMMON_PHYSICAL_MGR_H
#define RP_SPORTS_COMMON_PHYSICAL_MGR_H
#include <Pack/types_pack.h>

#include <revolution/OS.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSysAvatar;

/**
 * @brief Rules and save data of the fitness test
 * @details The class name is from upstream's unit name. The function names are
 * guesses. Nothing creates an instance: every function is static.
 */
class RPSportsPhysicalMgr {
public:
    //! Number of fitness test statistics
    static const int STAT_NUM = 3;

    /**
     * @brief Training game that can appear in the test
     */
    struct Event {
        s32 sport; // at 0x0
        s32 game;  // at 0x4
        s32 unk8;  // at 0x8
    };

    /**
     * @brief Results of the tests taken in one month
     */
    struct MonthResult {
        //! Most tests listed for one month
        static const int ENTRY_MAX = 31;

        struct Entry {
            RPTime16 date; // at 0x0
            u16 sum;       // at 0x2
        };

        u16 num;                  // at 0x0
        Entry entries[ENTRY_MAX]; // at 0x2
    };

    /**
     * @brief Finished test, as sent to the message board
     */
    struct Result {
        s32 age;            // at 0x0
        s32 prevAge;        // at 0x4
        RPTime16 firstDate; // at 0x8
        RPTime16 date;      // at 0xA
        s32 count;          // at 0xC
        const RPSysAvatar* pAvatar; // at 0x10
    };

public:
    /**
     * @brief Chooses the three events of a test
     *
     * @param[out] pSports Sport of each event
     * @param[out] pGames Training game of each event
     * @param allowBowling Whether bowling events can be chosen
     */
    static void SelectEvents(s32* pSports, s32* pGames, BOOL allowBowling);

    /**
     * @brief Tests whether any of the three events is a bowling event
     *
     * @param pSports Sport of each event
     */
    static BOOL HasBowling(s32* pSports);

    /**
     * @brief Lists the test results of one month
     *
     * @param today Current date
     * @param monthsAgo How many months to go back
     * @param[out] pResult Dates and scores
     */
    static void GetMonthResult(RPTime16 today, int monthsAgo,
                               MonthResult* pResult);

    /**
     * @brief Expands a 16-bit date
     */
    static OSCalendarTime GetCalendarTime(RPTime16 time) DECOMP_DONT_INLINE;

    /**
     * @brief Starts a test and saves in the background
     */
    static void StartAsync(s32* pSports, s32* pGames);

    /**
     * @brief Records a finished test and saves in the background
     */
    static void EndAsync(const RPSysAvatar* pAvatar);

    /**
     * @brief Tests whether the background save has finished
     */
    static bool IsSaveFinish();

    /**
     * @brief Converts the sum of the three statistics to a fitness age
     *
     * @param sum Sum of the statistics
     */
    static u8 CalcAge(u16 sum);

    /**
     * @brief Tests whether no test was started or finished on a date
     *
     * @param date Date
     */
    static BOOL IsNewDate(RPTime16 date);

    /**
     * @brief Gets the current date
     */
    static RPTime16 GetToday();

    /**
     * @brief Gets the date of the last finished test
     */
    static RPTime16 GetEndLastDate();

    /**
     * @brief Gets the date of the test in progress
     */
    static RPTime16 GetBeginLastDate();

    /**
     * @brief Gets the number of days in the month before the specified one
     *
     * @param year Year
     * @param month Month after the wanted one (zero-indexed)
     */
    static u8 GetMonthDays(s32 year, s32 month);

    /**
     * @brief Gets a statistic of the test in progress
     *
     * @param stat Statistic
     */
    static u16 GetCurrentStat(int stat);

    /**
     * @brief Gets a statistic of the last finished test
     *
     * @param stat Statistic
     */
    static u16 GetLastStat(int stat);

    /**
     * @brief Tests whether the player has never taken a test
     */
    static BOOL IsFirstTest();

    /**
     * @brief Writes a date in the order used by the console's area
     *
     * @param year Year
     * @param month Month (one-indexed)
     * @param mday Day of the month
     * @param[out] pBuffer Text buffer
     * @param size Buffer size (unused)
     * @param digits Number of year digits (two or four)
     */
    static void FormatDate(u32 year, u32 month, u32 mday, wchar_t* pBuffer,
                           u32 size, int digits);

private:
    static Event SelectEvent(u32 num, u16 defaultIdx, const Event* pEvents,
                             BOOL allowBowling);
    static void Start(s32* pSports, s32* pGames, BOOL async);
    static void End(const RPSysAvatar* pAvatar, BOOL async);
    static int GetEventStat(int sport, int game);
};

//! @}

#endif
