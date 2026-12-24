#ifndef RP_SYSTEM_SPORTS_PLAYER_DATA_H
#define RP_SYSTEM_SPORTS_PLAYER_DATA_H
#include <Pack/types_pack.h>

#include <RVLFaceLib.h>

#include <egg/core.h>

//! @addtogroup rp_system
//! @{

/**
 * @brief Everything that Wii Sports saves about one Mii
 *
 * The save file (RPSysSaveData) has one of these for each of the 100 places in
 * the Mii list of the console. RPSysPlayer has a copy for each player of the
 * game, which it loads from RPSysSaveDataMgr and writes back there. The games
 * change that copy, mostly through RPSportsPlayer.
 *
 * read() and write() define the format of the file. The members have the same
 * order there, but without padding, and some arrays are interleaved.
 */
class RPSportsPlayerData {
public:
    /**
     * @brief Sport ID
     */
    enum ESport {
        ESport_Bsb, //!< Baseball
        ESport_Tns, //!< Tennis
        ESport_Gol, //!< Golf
        ESport_Box, //!< Boxing
        ESport_Bow, //!< Bowling

        ESport_Max
    };

    /**
     * @brief Training game of a sport
     * @details The order is the order in the training menu, where a game opens
     * the next one.
     */
    enum EGame {
        EGame_1st, //!< First of the three training games
        EGame_2nd, //!< Second of the three training games
        EGame_3rd, //!< Last of the three training games

        EGame_Max
    };

    /**
     * @brief Training game medal type
     */
    enum EMedal {
        EMedal_None,
        EMedal_Bronze,
        EMedal_Silver,
        EMedal_Gold,
        EMedal_Platinum,
    };

    /**
     * @brief Golf course ID
     */
    enum ECourse {
        ECourse_NineHole,     //!< Nine-hole
        ECourse_Beginner,     //!< Beginner (H1-H3)
        ECourse_Intermediate, //!< Intermediate (H4-H6)
        ECourse_Expert,       //!< Expert (H7-H9)

        ECourse_Max
    };

    /**
     * @brief Place of a fitness test statistic in the save data
     * @details Each statistic is saved in the place of the event that measured
     * it. The order of the events is random, so the event at the same place
     * tells which statistic it is (see RPSportsPhysicalMgr::GetLastStat).
     */
    enum EStat {
        EStat_1st, //!< Statistic of the first event
        EStat_2nd, //!< Statistic of the second event
        EStat_3rd, //!< Statistic of the third event

        EStat_Max
    };

    /**
     * @brief Handedness type
     */
    enum EHand {
        EHand_Right, //!< Right-handed
        EHand_Left,  //!< Left-handed
    };

public:
    RPSportsPlayerData();

    void reset();

    /**
     * @name Common
     */
    /**@{*/
    EHand getHandPrimary(ESport sport) const;
    EHand getHandSecondary(ESport sport) const;

    void setHandPrimary(EHand hand, ESport sport);
    void setHandSecondary(EHand hand, ESport sport);

    f32 getSkillLevel(ESport sport) const;
    void setSkillLevel(ESport sport, f32 skill);

    s16 getSkillGraphPoint(ESport sport, u32 idx) const;
    void setSkillGraphPoint(s16 value, ESport sport, u32 idx);

    RPTime16 getStandardFirstDate(ESport sport) const;
    void setStandardFirstDate(RPTime16 date, ESport sport);

    RPTime16 getTrainingFirstDate(ESport sport, EGame game) const;
    void setTrainingFirstDate(RPTime16 date, ESport sport, EGame game);

    u16 getStandardPlayCount(ESport sport) const;
    void setStandardPlayCount(u16 count, ESport sport);

    u16 getTrainingPlayCount(ESport sport, EGame game) const;
    void setTrainingPlayCount(u16 count, ESport sport, EGame game);

    u8 getTrainingMedal(ESport sport, EGame game) const;
    void setTrainingMedal(u8 medal, ESport sport, EGame game);

    bool isFirstPlay() const;
    void setFirstPlay();

    bool isDefeatChampion(ESport sport) const;
    void setDefeatChampion(ESport sport);
    /**@}*/

    /**
     * @name Tennis
     */
    /**@{*/
    f32 getTnsDifficulty() const;
    void setTnsDifficulty(f32 difficulty);

    f32 getTnsSuccess() const;
    void setTnsSuccess(f32 success);

    u8 getTnsTrainingBest(EGame game) const;
    void setTnsTrainingBest(u8 score, EGame game);
    /**@}*/

    /**
     * @name Baseball
     */
    /**@{*/
    u8 getBsbHomerunRunsBest() const;
    void setBsbHomerunRunsBest(u8 runs);

    u16 getBsbHomerunDistBest() const;
    void setBsbHomerunDistBest(u16 dist);

    u8 getBsbUchiwakeBest() const;
    void setBsbUchiwakeBest(u8 score);

    u8 getBsbRenzokuBest() const;
    void setBsbRenzokuBest(u8 score);
    /**@}*/

    /**
     * @name Bowling
     */
    /**@{*/
    u16 getBowStandardBest() const;
    void setBowStandardBest(u16 score);

    u8 getBowPerfectCount() const;
    void setBowPerfectCount(u8 count);

    u16 getBowTrainingBest(EGame game) const;
    void setBowTrainingBest(u16 score, EGame game);
    /**@}*/

    /**
     * @name Golf
     */
    /**@{*/
#if defined(VERSION_RSPE01_00)
    u8 getGolStandardBest(ECourse course) const;
#elif defined(VERSION_RSPE01_01)
    s8 getGolStandardBest(ECourse course) const;
#endif
    void setGolStandardBest(s8 score, ECourse course);

    u8 getGolAceCount() const;
    void setGolAceCount(u8 count);

    u16 getGolTrainingBest(EGame game) const;
    void setGolTrainingBest(u16 score, EGame game);
    /**@}*/

    /**
     * @name Boxing
     */
    /**@{*/
    u16 getBoxTrainingBest(EGame game) const;
    void setBoxTrainingBest(u16 score, EGame game);
    /**@}*/

    /**
     * @name Wii Fitness
     */
    /**@{*/
    RPTime16 getPhysicalEndFirstDate() const;
    void setPhysicalEndFirstDate(RPTime16 date);

    u16 getPhysicalEndCount() const;
    void setPhysicalEndCount(u16 count);

    u16 getPhysicalStat(EStat stat) const;
    void setPhysicalStat(u16 value, EStat stat);

    u8 getPhysicalEvent(u32 idx) const;
    void setPhysicalEvent(u8 event, u32 idx);

    u16 getPhysicalStatSumBest(ESport sport, EGame game) const;
    void setPhysicalStatSumBest(u16 sum, ESport sport, EGame game);

    RPTime16 getPhysicalEndLastDate() const;
    void setPhysicalEndLastDate(RPTime16 date);

    u16 getPhysicalStatSumHistory(u32 idx) const;
    void setPhysicalStatSumHistory(u16 sum, u32 idx);

    RPTime16 getPhysicalDateHistory(u32 idx) const;
    void setPhysicalDateHistory(RPTime16 date, u32 idx);

    RPTime16 getPhysicalBeginLastDate() const;
    void setPhysicalBeginLastDate(RPTime16 date);
    /**@}*/

    /**
     * @name Player list
     */
    /**@{*/
    bool isRegistered() const;
    void setRegistered(bool registered);

    void getCreateID(RFLCreateID* pCreateID) const;
    void setCreateID(const RFLCreateID* pCreateID);

    RPTime32 getDebutTime() const;
    void setDebutTime(RPTime32 time);
    /**@}*/

    void read(EGG::RamStream& rStrm);
    void write(EGG::RamStream& rStrm);

private:
    /**
     * @brief Player data flags
     */
    enum {
        EFlag_Registered = 1,            //!< Registered with the player list
        EFlag_FirstPlay = 2,             //!< Has finished a game before
        EFlag_Champion = 27 /* 27-31 */, //!< Defeated the sport champion
    };

private:
    //! Length of the skill graph history. The current skill is not in it
    static const int SKILL_HISTORY_LENGTH = 50 - 1;

    //! Number of events in a fitness test
    static const int PHYSICAL_EVENT_NUM = 3;
    //! Length of the fitness results history. The last test is not in it
    static const int PHYSICAL_HISTORY_LENGTH = 90 + 1;

private:
    /**
     * @name Common data
     */
    /**@{*/
    //! Player data flags
    EGG::TBitFlag<u32> mPlayerFlags; // at 0x0
    //! Mii create/unique ID
    RFLCreateID mCreateID; // at 0x4
    //! Last time that a player chose this Mii. 0 when nobody did. Keeping the
    //! Miis of the last game does not count
    RPTime32 mDebutTime; // at 0xC

    //! Left-handed flags, one per sport: first the primary, then the secondary.
    //! Eight bits have no room for the secondary flags of Boxing and Bowling,
    //! but only Baseball has a secondary control
    EGG::TBitFlag<u8> mHandFlags; // at 0x10

    //! Player skill levels. From 1000, the player is a pro
    f32 mSkillLevels[ESport_Max]; // at 0x14
    //! Skill after earlier games, latest first: its difference from the current
    //! skill, in tenths
    s16 mSkillGraphDelta[ESport_Max][SKILL_HISTORY_LENGTH]; // at 0x28

    //! First date playing each sport's standard mode
    RPTime16 mStandardFirstDates[ESport_Max]; // at 0x212
    //! First date playing each training game
    RPTime16 mTrainingFirstDates[ESport_Max][EGame_Max]; // at 0x21C

    //! Play count of each sport's standard mode. Golf counts holes, and Tennis
    //! counts games, not matches
    u16 mPlayCounts[ESport_Max]; // at 0x23A
    //! Play count of each training game
    u16 mTrainingPlayCounts[ESport_Max][EGame_Max]; // at 0x244

    //! Medal earned in each training game
    u8 mTrainingMedals[ESport_Max][EGame_Max]; // at 0x262
    /**@}*/

    /**
     * @name Tennis data
     */
    /**@{*/
    //! Saved, but never used
    u16 unk272; // at 0x272

    //! CPU difficulty, 0 to 1. Each update moves it 20% of the way to the
    //! success
    f32 mTnsDifficulty; // at 0x274
    //! Player success, 0 to 1.1. Won games raise it, lost games lower it
    f32 mTnsSuccess; // at 0x278

    //! Tennis training best scores
    u8 mTnsTrainingBests[EGame_Max]; // at 0x27C
    /**@}*/

    /**
     * @name Baseball data
     */
    /**@{*/
    //! Best home run count in Hitting Home Runs
    u8 mBsbHomerunRunsBest; // at 0x27F
    //! Best total distance in Hitting Home Runs
    u16 mBsbHomerunDistBest; // at 0x280

    //! Swing Control best score
    u8 mBsbUchiwakeBest; // at 0x282
    //! Batting Practice best score
    u8 mBsbRenzokuBest; // at 0x283
    /**@}*/

    /**
     * @name Bowling data
     */
    /**@{*/
    //! Saved, but never used
    u16 unk284; // at 0x284

    //! Bowling best score
    u16 mBowStandardBest; // at 0x286
    //! Number of perfect games bowled
    u8 mBowPerfectCount; // at 0x288
    //! Best scores in Bowling training games
    u16 mBowTrainingBests[EGame_Max]; // at 0x28A
    /**@}*/

    /**
     * @name Golf data
     */
    /**@{*/
    //! Best score on each course, relative to par. +99 when there is none
#if defined(VERSION_RSPE01_00)
    u8 mGolStandardBests[ECourse_Max]; // at 0x290
#elif defined(VERSION_RSPE01_01)
    s8 mGolStandardBests[ECourse_Max]; // at 0x290
#endif
    //! Number of aces hit
    u8 mGolAceCount; // at 0x294
    //! Best scores in Golf training games. Hitting the Green has a distance in
    //! centimeters, where less is better
    u16 mGolTrainingBests[EGame_Max]; // at 0x296
    /**@}*/

    /**
     * @name Boxing data
     */
    /**@{*/
    //! Best scores in Boxing training games
    u16 mBoxTrainingBests[EGame_Max]; // at 0x29C
    /**@}*/

    /**
     * @name Wii Fitness data
     */
    /**@{*/
    //! Date of the first completed fitness test
    RPTime16 mPhysicalEndFirstDate; // at 0x2A2
    //! Number of completed fitness tests
    u16 mPhysicalEndCount; // at 0x2A4

    //! Statistics of the last fitness test, in the order of its events
    u16 mPhysicalLastStats[EStat_Max]; // at 0x2A6
    //! Events of the last fitness test: ESport * EGame_Max + EGame
    u8 mPhysicalLastEvents[PHYSICAL_EVENT_NUM]; // at 0x2AC

    //! Best statistics sum of the fitness tests that had each training game
    u16 mPhysicalStatSumBests[ESport_Max][EGame_Max]; // at 0x2B0

    //! Date of the last completed fitness test
    RPTime16 mPhysicalEndLastDate; // at 0x2CE
    //! Statistics sums of the fitness tests before the last one, latest first.
    //! 0xFFFF for no test
    u16 mPhysicalStatSumHistory[PHYSICAL_HISTORY_LENGTH]; // at 0x2D0
    //! Dates of the same tests. 0 for no test
    RPTime16 mPhysicalDateHistory[PHYSICAL_HISTORY_LENGTH]; // at 0x386

    //! Start date of the last fitness test, if it was not finished. 0 after a
    //! finished test
    RPTime16 mPhysicalBeginLastDate; // at 0x43C

    //! Saved, but never used
    u16 unk43E[15]; // at 0x43E
    /**@}*/
};

//! @}

#endif
