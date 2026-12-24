#ifndef RP_SPORTS_COMMON_MAIL_MGR_H
#define RP_SPORTS_COMMON_MAIL_MGR_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel/IRPSysHostIOSocket.h>
#include <Pack/RPSports/RPSportsCommon/RPSportsPhysicalMgr.h>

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
 * @details The game scenes and the fitness test result layout create the only
 * instance. For a result, the manager lists the mails that it calls for (new
 * record, new medal, first win against the champion and so on), and then builds
 * and posts the text of each one.
 *
 * Only Miis from the Mii Channel get mails. The texts are in
 * sports_message.bmg. A mail looks like a newspaper: title, "Wii Sports News",
 * headline, date, body text and some statistics. The fitness test mail leaves
 * out the name of the paper, the headline and the date.
 *
 * Functions are listed in address order; the source defines them in reverse.
 */
class RPSportsMailMgr : public IRPSysHostIOSocket {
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
     * @brief Game mode (not the order of RPSportsBaseScene::EMode)
     */
    enum EMode {
        EMode_Normal,   //!< Normal game
        EMode_Training, //!< Training
        EMode_Physical, //!< Fitness test
    };

    /**
     * @brief Mail, which selects the title, the headline, the body text and the
     * statistics
     */
    enum EMail {
        EMail_None = -1, //!< No headline

        EMail_Debut = 0,         //!< First game or fitness test of the player
        EMail_Pro = 10,          //!< Became a pro
        EMail_ProLost = 11,      //!< No longer a pro
        EMail_Best = 12,         //!< New record in Bowling or Golf
        EMail_Champion = 13,     //!< First win against the champion
        EMail_Feat = 14,         //!< Perfect game or hole in one
        EMail_TrainingBest = 20, //!< New record in a training game
        EMail_Medal = 21,        //!< New medal in a training game
        EMail_AllGold = 22,      //!< Gold medals in all training games
        EMail_AllPlatinum = 23,  //!< Platinum medals in all training games
        EMail_Physical = 30,     //!< Result of the fitness test
    };

    /**
     * @brief Body text that has another number than its mail
     */
    enum EBody {
        EBody_AllGold = 30,     //!< Gold medals in all training games
        EBody_AllPlatinum = 31, //!< Platinum medals in all training games

        // Change of the fitness age since the last test
        EBody_AgeMuchYounger = 42, //!< Ten years younger, or more
        EBody_AgeYounger = 43,     //!< One to nine years younger
        EBody_AgeOlder = 44,       //!< One to nine years older
        EBody_AgeMuchOlder = 45,   //!< Ten years older, or more
        EBody_AgeSame = 46,        //!< No change, or the first test
    };

    /**
     * @brief Message group of sports_message.bmg
     * @details The first four take the number of the mail (EMail or EBody) on
     * top.
     */
    enum EMsgGroup {
        EMsgGroup_Title = 8100,    //!< Title
        EMsgGroup_Headline = 8200, //!< Headline
        EMsgGroup_Body = 8300,     //!< Body text
        EMsgGroup_Info = 8500,     //!< Statistics

        EMsgGroup_BodyBest = 8319,         //!< Old and new record
        EMsgGroup_BodyTrainingBest = 8329, //!< Old and new training record
        EMsgGroup_BodyPhysical = 8340,     //!< Introduces the fitness age
        EMsgGroup_BodyAge = 8341,          //!< Fitness age
        EMsgGroup_BodyAgeDiff = 8342,      //!< Change of the fitness age

        EMsgGroup_Paper = 8900,       //!< "Wii Sports News"
        EMsgGroup_Date = 8901,        //!< Date and time
        EMsgGroup_NameAmateur = 8902, //!< Goes with a name (empty)
        EMsgGroup_NamePro = 8903,     //!< Goes with the name of a pro

        // Units. The Tennis, Golf and Baseball ones are singular and plural
        EMsgGroup_UnitTimes = 8910, //!< Unit of a count (empty)
        EMsgGroup_UnitSet = 8911,   //!< Tennis sets
        EMsgGroup_UnitHole = 8912,  //!< Golf holes
        EMsgGroup_UnitHomer = 8913, //!< Home runs
        EMsgGroup_UnitFeet = 8914,  //!< Distance of the home runs
        EMsgGroup_UnitAge = 8915,   //!< Fitness age (empty)
        EMsgGroup_UnitYear = 8916,  //!< Years, plural first

        EMsgGroup_WeekDay = 27021, //!< Day of the week
    };

    /**
     * @brief Parts of one mail
     */
    struct Mail {
        s16 hole;     // at 0x0 (Golf hole of a hole in one, from 0)
        s16 count;    // at 0x2 (holes in one so far, this one included)
        s32 title;    // at 0x4 (EMail, also selects the statistics)
        s32 headline; // at 0x8 (EMail)
        s32 body;     // at 0xC (EMail or EBody)
    };

    /**
     * @brief Mails to post for a result
     */
    struct MailList {
        //! Maximum number of mails
        static const int MAIL_MAX = 64;

        s32 num;              // at 0x0
        s32 medal;            // at 0x4 (0 = platinum, 3 = bronze, 4 = none)
        Mail mails[MAIL_MAX]; // at 0x8

        void Clear() {
            num = 0;
            medal = 0;
        }

        void Add(s16 hole, s16 count, s32 title, s32 headline, s32 body) {
            mails[num].hole = hole;
            mails[num].count = count;
            mails[num].title = title;
            mails[num].headline = headline;
            mails[num].body = body;
            num++;
        }
    };

    /**
     * @brief Values that a mail's messages can refer to
     */
    struct MsgArg {
        RPSportsPlayer* pPlayer;       // at 0x0 (NULL in the fitness test)
        s32 course;                    // at 0x4 (0 to 2, or 3 = nine holes)
        s32 sport;                     // at 0x8 (ESport)
        const RPSysAvatar* pAvatar;    // at 0xC
        const RPSportsPhysicalMgr::Result*
            pPhysical;                 // at 0x10 (only in the fitness test)
        const wchar_t* pDate;          // at 0x14 (current date and time)
        RPSportsStaticMem* pStaticMem; // at 0x18
        s16 hole;                      // at 0x1C (see Mail)
        s16 count;                     // at 0x1E (see Mail)
    };

public:
    void Post(void* pArg, int sport, int mode, int game, BOOL all)
        DECOMP_DONT_INLINE;
    void PostPhysical(const RPSportsPhysicalMgr::Result* pResult);
    void PostResult(RPSportsPlayer* pPlayer);

    void Calc();
    void Exit();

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

    void GetDateString(wchar_t* pBuffer, u32 size, RPTime16 date,
                       RPTime32 time) DECOMP_DONT_INLINE;
    void GetString(u32 group, u32 idx, wchar_t* pBuffer, u32 size,
                   MsgArg* pArg) DECOMP_DONT_INLINE;
    void PostList(MailList* pList, RPSportsPlayer* pPlayer, int sport,
                  int mode, int game, RPSportsStaticMem* pStaticMem,
                  const RPSportsPhysicalMgr::Result* pPhysical)
        DECOMP_DONT_INLINE;
    void ListTraining(MailList* pList, RPSportsPlayer* pPlayer, int sport,
                      RPSportsStaticMem* pStaticMem,
                      BOOL all) DECOMP_DONT_INLINE;
    void ListNormal(MailList* pList, RPSportsPlayer* pPlayer, int sport,
                    RPSportsStaticMem* pStaticMem,
                    BOOL all) DECOMP_DONT_INLINE;

    void AppendDate(wchar_t* pBuffer, RPTime16 date);

private:
    static RPSportsMailMgr* spInstance;

    //! Message board manager
    RPSportsNwc24Manager* mpNwc24Mgr; // at 0x4
    //! Sports Pack messages
    RPSysMessage* mpMessage; // at 0x8
    //! Whether to ignore the daily limit. Nothing sets it
    bool mIsUnlimited; // at 0xC
    //! Mails of the current result
    MailList mMailList; // at 0x10
};

//! @}

#endif
