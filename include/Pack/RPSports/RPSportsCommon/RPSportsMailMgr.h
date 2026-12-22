#ifndef RP_SPORTS_COMMON_MAIL_MGR_H
#define RP_SPORTS_COMMON_MAIL_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>

#include <egg/core.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsNwc24Manager;
class RPSportsPlayer;
class RPSportsStaticMem;
class RPSysAvatar;
class RPSysMessage;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief Posts the results of a game to the Wii Message Board
 * (RPSportsMailMgr.cpp)
 *
 * @details After a game, the manager lists the mails that the player's result
 * calls for (new record, new medal, first win against the champion and so on),
 * and then builds and posts the text of each one.
 *
 * Functions are listed in address order; the source defines them in reverse.
 */
class RPSportsMailMgr : public IRPSysHostIOSocket {
public:
    /**
     * @brief Finished fitness test
     */
    struct PhysicalResult {
        s32 age;             // at 0x0
        s32 prevAge;         // at 0x4
        RPTime16 firstDate;  // at 0x8
        RPTime16 date;       // at 0xA
        s32 count;           // at 0xC
        RPSysAvatar* pAvatar; // at 0x10
    };

private:
    /**
     * @brief Sport, in the order of the mail messages
     */
    enum ESport {
        ESport_Tns, //!< Tennis
        ESport_Bsb, //!< Baseball
        ESport_Bow, //!< Bowling
        ESport_Gol, //!< Golf
        ESport_Box, //!< Boxing
    };

    /**
     * @brief Game mode
     */
    enum EMode {
        EMode_Normal,   //!< Normal game
        EMode_Training, //!< Training
        EMode_Physical, //!< Fitness test
    };

    /**
     * @brief Parts of one mail
     */
    struct Mail {
        s16 hole;    // at 0x0 (hole in one only)
        s16 count;   // at 0x2 (hole in one only)
        s32 title;   // at 0x4
        s32 text;    // at 0x8 (-1 for none)
        s32 comment; // at 0xC
    };

    /**
     * @brief Mails to post for a result
     */
    struct MailList {
        //! Maximum number of mails
        static const int MAIL_MAX = 64;

        s32 num;              // at 0x0
        s32 medal;            // at 0x4 (0 = platinum, 4 = none)
        Mail mails[MAIL_MAX]; // at 0x8

        void Clear() {
            num = 0;
            medal = 0;
        }

        void Add(s16 hole, s16 count, s32 title, s32 text, s32 comment) {
            mails[num].hole = hole;
            mails[num].count = count;
            mails[num].title = title;
            mails[num].text = text;
            mails[num].comment = comment;
            num++;
        }
    };

    /**
     * @brief Values that a mail's messages can refer to
     */
    struct MsgArg {
        RPSportsPlayer* pPlayer;         // at 0x0
        s32 course;                      // at 0x4
        s32 sport;                       // at 0x8
        const RPSysAvatar* pAvatar;      // at 0xC
        const PhysicalResult* pPhysical; // at 0x10
        const wchar_t* pDate;            // at 0x14
        RPSportsStaticMem* pStaticMem;   // at 0x18
        s16 hole;                        // at 0x1C
        s16 count;                       // at 0x1E
    };

public:
    /**
     * @brief Posts the mails of a player's game
     * @details The type of the first parameter is a guess: the generated code
     * only matches when the player pointer goes through a cast.
     *
     * @param pArg Player (RPSportsPlayer)
     * @param sport Sport (mail message order)
     * @param mode Game mode
     * @param game Training game (mail message order)
     * @param all Whether to post every mail of the mode, for testing
     */
    void Post(void* pArg, int sport, int mode, int game, BOOL all)
        DECOMP_DONT_INLINE;
    /**
     * @brief Posts the mails of a finished fitness test
     *
     * @param pResult Test result
     */
    void PostPhysical(const PhysicalResult* pResult);
    /**
     * @brief Posts the mails of the game that has just ended
     *
     * @param pPlayer Player
     */
    void PostResult(RPSportsPlayer* pPlayer);

    /**
     * @brief Updates the manager (does nothing)
     */
    void Calc();
    /**
     * @brief Cleans up the manager (does nothing)
     */
    void Exit();

    /**
     * @brief Prepares the manager for posting
     *
     * @param pMessage Sports Pack messages
     * @param pHeap Heap to use for allocations
     */
    void Init(RPSysMessage* pMessage, EGG::Heap* pHeap);

    virtual ~RPSportsMailMgr(); // at 0x8

    static void DestroyInstance();
    static void CreateInstance();

    /**
     * @brief Accesses the singleton instance
     */
    static RPSportsMailMgr* GetInstance() {
        return spInstance;
    }

private:
    RPSportsMailMgr() : mpNwc24Mgr(NULL) {}

    /**
     * @brief Writes a date and time
     */
    void GetDateString(wchar_t* pBuffer, u32 size, RPTime16 date,
                       RPTime32 time) DECOMP_DONT_INLINE;
    /**
     * @brief Writes a message with its arguments filled in
     *
     * @param group Message group ID
     * @param idx Message index
     * @param[out] pBuffer Text buffer
     * @param size Text buffer size, in characters
     * @param pArg Values for the message
     */
    void GetString(u32 group, u32 idx, wchar_t* pBuffer, u32 size,
                   MsgArg* pArg) DECOMP_DONT_INLINE;
    /**
     * @brief Builds and posts the listed mails
     */
    void PostList(MailList* pList, RPSportsPlayer* pPlayer, int sport,
                  int mode, int game, RPSportsStaticMem* pStaticMem,
                  const PhysicalResult* pPhysical) DECOMP_DONT_INLINE;
    /**
     * @brief Lists the mails of a training game
     */
    void ListTraining(MailList* pList, RPSportsPlayer* pPlayer, int sport,
                      RPSportsStaticMem* pStaticMem,
                      BOOL all) DECOMP_DONT_INLINE;
    /**
     * @brief Lists the mails of a normal game
     */
    void ListNormal(MailList* pList, RPSportsPlayer* pPlayer, int sport,
                    RPSportsStaticMem* pStaticMem,
                    BOOL all) DECOMP_DONT_INLINE;

    /**
     * @brief Appends a 16-bit date and its day of the week to a string
     */
    void AppendDate(wchar_t* pBuffer, RPTime16 date);

private:
    static RPSportsMailMgr* spInstance;

    //! Message board manager
    RPSportsNwc24Manager* mpNwc24Mgr; // at 0x4
    //! Sports Pack messages
    RPSysMessage* mpMessage; // at 0x8
    //! Whether to ignore the daily limit
    bool mIsUnlimited; // at 0xC
    //! Mails of the current result
    MailList mMailList; // at 0x10
};

//! @}

#endif
