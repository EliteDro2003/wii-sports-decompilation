#ifndef RP_SPORTS_COMMON_STATIC_MEM_H
#define RP_SPORTS_COMMON_STATIC_MEM_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief State that the Sports Pack keeps between scenes
 * @details RPSysSystem creates the only instance at startup. The menus store
 * here what the player has chosen, and the sport scene reads it. Golf also
 * keeps its scores here, because it loads the scene again for each hole. The
 * Wii Fitness (physical) test keeps its three events and their scores here.
 *
 * The main menu, the fitness test menu and the Golf course selection reset it.
 *
 * The class name is official. Most member names are guesses from use.
 */
class RPSportsStaticMem {
public:
    //! Number of events in a fitness test
    static const int PHYSICAL_EVENT_NUM = 3;
    //! Number of holes in Golf
    static const int GOL_HOLE_NUM = 9;
    //! Largest number of players in Golf
    static const int GOL_PLAYER_NUM = 4;

public:
    static void CreateInstance();

    /**
     * @brief Accesses the singleton instance
     */
    static RPSportsStaticMem* instance() {
        return spInstance;
    }

    /**
     * @brief Gets the Golf course (RPSportsPlayerData::ECourse)
     */
    u32 GetGolCourse() const {
        return mGolCourse;
    }

    void SetGolCourse(u32 course) {
        mGolCourse = course;
    }

    /**
     * @brief Gets the game mode (RPSportsBaseScene::EMode)
     */
    s32 GetMode() const {
        return mMode;
    }

    /**
     * @brief Gets the number of fitness test events started so far
     */
    u32 GetPhysicalNo() const {
        return mPhysicalNo;
    }

    /**
     * @brief Selects the next fitness test event
     * @details RPSportsPhysicalPreviewScene calls it before each event.
     *
     * @return Number of the event, starting from one
     */
    s32 StartPhysicalEvent() {
        mSport = mPhysicalSport[mPhysicalNo];
        mGame = mPhysicalGame[mPhysicalNo];
        return ++mPhysicalNo;
    }

    void SetFlagCC();
    void GetPhysicalEvent(s32* pSport, s32* pGame, int idx);
    u16 GetPhysicalScore(int idx) const;
    void SetPhysicalScore(u16 score, int idx);
    u8 GetPhysicalEventIndex(int sport, int game) const;
    void SetPhysicalEvents(s32* pSports, s32* pGames);
    void ChangePhysicalScene();
    void SetCurrentPhysicalScore(u16 score);
    u32 GetGolScore(int hole, int player) const;
    void SetGolScore(u32 score, int hole, int player);

    void Reset();

private:
    RPSportsStaticMem() {
        Reset();
    }
    virtual ~RPSportsStaticMem(); // at 0x8

public:
    //! Sport of the training game or fitness test event
    //! (RPSportsBaseScene::ESport). The normal games do not set it
    s32 mSport; // at 0x4
    //! Game mode (RPSportsBaseScene::EMode)
    s32 mMode; // at 0x8
    //! Which of the three training games of the sport is played, 0 to 2. The
    //! fitness test events are the same games. The normal games do not set it
    s32 mGame; // at 0xC
    //! Next hole in Golf plus 4 (see RPGolConfig), or 0 at the start of a game
    s32 mNextHole; // at 0x10

private:
    //! Strokes in Golf
    u32 mGolScores[GOL_HOLE_NUM][GOL_PLAYER_NUM]; // at 0x14

    //! Score of each fitness test event
    u16 mPhysicalScore[PHYSICAL_EVENT_NUM]; // at 0xA4
    //! Golf course (RPSportsPlayerData::ECourse)
    u32 mGolCourse; // at 0xAC
    //! Number of fitness test events started so far
    u32 mPhysicalNo; // at 0xB0
    //! Sport of each fitness test event
    s32 mPhysicalSport[PHYSICAL_EVENT_NUM]; // at 0xB4
    //! Training game of each fitness test event, 0 to 2
    s32 mPhysicalGame[PHYSICAL_EVENT_NUM]; // at 0xC0
    //! Set when a training result is shown. Nothing reads it
    bool mFlagCC; // at 0xCC

    static RPSportsStaticMem* spInstance;
};

//! @}

#endif
