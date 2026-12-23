#ifndef RP_SPORTS_COMMON_STATIC_MEM_H
#define RP_SPORTS_COMMON_STATIC_MEM_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

/**
 * @brief State that the Sports Pack keeps between scenes
 * @details Holds the game mode chosen in the menus and the progress of the
 * Wii Fitness (physical) test: which of its three events comes next, their
 * scores and the sport and level of each event. Most member names are
 * guesses from use.
 */
class RPSportsStaticMem {
public:
    //! Number of events in a fitness test
    static const int PHYSICAL_EVENT_NUM = 3;

public:
    /**
     * @brief Creates the singleton instance
     */
    static void CreateInstance();

    /**
     * @brief Accesses the singleton instance
     */
    static RPSportsStaticMem* instance() {
        return spInstance;
    }

    /**
     * @brief Gets the game mode
     */
    u32 GetUnkAC() const {
        return mUnkAC;
    }

    // Guessed: the course select stores the course here
    void SetUnkAC(u32 value) {
        mUnkAC = value;
    }

    s32 GetMode() const {
        return mMode;
    }

    /**
     * @brief Gets the number of fitness test events played so far
     */
    u32 GetPhysicalNo() const {
        return mPhysicalNo;
    }

    /**
     * @brief Selects the next fitness test event
     *
     * @return Number of the event, starting from one
     */
    s32 StartPhysicalEvent() {
        mUnk4 = mPhysicalSport[mPhysicalNo];
        mUnkC = mPhysicalLevel[mPhysicalNo];
        return ++mPhysicalNo;
    }

    void SetFlagCC();
    void GetPhysicalEvent(s32* pSport, s32* pLevel, int idx);
    u16 GetPhysicalScore(int idx) const;
    void SetPhysicalScore(u16 score, int idx);
    u8 GetPhysicalEventIndex(int sport, int level) const;
    void SetPhysicalEvents(s32* pSports, s32* pLevels);
    void ChangePhysicalScene();
    void SetCurrentPhysicalScore(u16 score);
    u32 GetUnk14(int i, int j) const;
    void SetUnk14(u32 value, int i, int j);

    void Reset();

private:
    RPSportsStaticMem() {
        Reset();
    }
    virtual ~RPSportsStaticMem(); // at 0x8

public:
    s32 mUnk4;  // at 0x4
    s32 mMode;  // at 0x8
    s32 mUnkC;  // at 0xC
    s32 mUnk10; // at 0x10

private:
    u32 mUnk14[9][4]; // at 0x14

    //! Score of each fitness test event
    u16 mPhysicalScore[PHYSICAL_EVENT_NUM]; // at 0xA4
    u32 mUnkAC;                             // at 0xAC
    //! Number of fitness test events played so far
    u32 mPhysicalNo; // at 0xB0
    //! Sport of each fitness test event
    s32 mPhysicalSport[PHYSICAL_EVENT_NUM]; // at 0xB4
    //! Level of each fitness test event
    s32 mPhysicalLevel[PHYSICAL_EVENT_NUM]; // at 0xC0
    bool mFlagCC;                           // at 0xCC

    static RPSportsStaticMem* spInstance;
};

//! @}

#endif
