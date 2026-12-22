#ifndef RP_SPORTS_COMMON_PLAYER_LIST_H
#define RP_SPORTS_COMMON_PLAYER_LIST_H
#include <Pack/types_pack.h>

//! @addtogroup rp_sports
//! @{

// Forward declarations
class RPSportsPlayer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses based on behavior.

/**
 * @brief The saved players and the records of the game being played
 * (RPSportsPlayerList.cpp)
 */
class RPSportsPlayerList {
public:
    //! Number of players
    static const int PLAYER_NUM = 4;

public:
    /**
     * @brief Constructor
     */
    RPSportsPlayerList();

    /**
     * @brief Destructor
     */
    virtual ~RPSportsPlayerList(); // at 0x8

    /**
     * @brief Creates the icons of the saved players
     */
    virtual void CreateIcons(); // at 0xC

    /**
     * @brief Loads the icons of the saved players
     */
    virtual void LoadIcons(); // at 0x10

    /**
     * @brief Gets a saved player
     *
     * @param idx Player index
     */
    RPSportsPlayer* GetPlayer(int idx);

    /**
     * @brief Gets a player's record for the current game
     *
     * @param idx Player index
     */
    RPSportsPlayer* GetRecord(int idx);

    /**
     * @brief Sets the sport of every player and record
     *
     * @param sport Sport (see RPSportsPlayer::mSport)
     */
    void SetSport(int sport);

    /**
     * @brief Copies the players' data to the save data
     */
    void SaveAllData();

    /**
     * @brief Starts writing the save file
     */
    bool SaveAsync();

    /**
     * @brief Tests whether the save file has been written
     */
    bool IsSaveFinish();

private:
    //! Current sport
    s32 mSport; // at 0x4
    //! Saved players
    RPSportsPlayer* mpPlayers; // at 0x8
    //! Records for the current game
    RPSportsPlayer* mpRecords; // at 0xC
};

//! @}

#endif
