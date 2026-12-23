#ifndef RP_SPORTS_GOL_PLAYER_MANAGER_H
#define RP_SPORTS_GOL_PLAYER_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayer.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Owner of the golf players
 */
class RPGolPlayerManager : public RPGolDebugObject {
public:
    static void CreateInstance();
    static void DestroyInstance();
    static RPGolPlayerManager* GetInstance() {
        return spInstance;
    }

    void LoadResource();
    void Reset();
    void PreCalc();
    void Calc();
    /**
     * @brief Updates the models (also while the game is stopped)
     */
    void CalcModel();
    /**
     * @brief Moves the players to the start of a shot
     *
     * @param player Player that takes the shot
     */
    void SetupShot(int player);
    /**
     * @brief Draws in the opaque pass of the main view
     */
    void DrawOpa();

    RPGolPlayer* GetCurrentPlayer() const {
        return mpCurrentPlayer;
    }
    int GetCurrentIndex() const {
        return mpCurrentPlayer - mPlayers;
    }
    int GetPlayerNum() const {
        return mPlayerNum;
    }
    const RPGolPlayer& GetPlayer(int i) const {
        return mPlayers[i];
    }

    /**
     * @brief Tests whether the ball of a player is on the course
     */
    BOOL IsBallVisible(int i) const {
        if (mPlayers[i].mScore <= 0) {
            return FALSE;
        }

        // NOTE: Nonmatching. The original computes the address of the player
        // only once for mScore and mIsHoleOut. About 30 forms were tried
        // (references, accessors, one test or several); a local pointer is the
        // only one that keeps the address of the array for IsGiveUp.
        const RPGolPlayer* pPlayers = mPlayers;
        if (i == mpCurrentPlayer - pPlayers && !unk33C) {
            return TRUE;
        }
        if (mPlayers[i].mIsHoleOut || pPlayers[i].IsGiveUp()) {
            return FALSE;
        }
        return TRUE;
    }

    int GetScore(int player) const {
        return mPlayers[player].mScore;
    }

private:
    virtual ~RPGolPlayerManager(); // at 0x8

    RPGolPlayerManager();

    RPGolPlayer mPlayers[4];      // at 0x4
    RPGolPlayer* mpCurrentPlayer; // at 0x334
    int mPlayerNum;               // at 0x338
    bool unk33C;                  // at 0x33C
    // TODO: not mapped yet
    char unk340[0x4F8 - 0x340]; // at 0x340

    static RPGolPlayerManager* spInstance;
};

//! @}

#endif
