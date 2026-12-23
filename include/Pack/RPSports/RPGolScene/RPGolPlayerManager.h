#ifndef RP_SPORTS_GOL_PLAYER_MANAGER_H
#define RP_SPORTS_GOL_PLAYER_MANAGER_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolPlayer.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolModel;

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
     * @param retry Whether the last shot does not count
     */
    void SetupShot(BOOL retry);
    /**
     * @brief Draws in the opaque pass of the main view
     */
    void DrawOpa();
    /**
     * @brief Updates the current player after a change of the club
     */
    void OnChangeClub();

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
        // only one that keeps the address of the array for IsGiveUp. About 130
        // more forms with inline helpers for each test did not help.
        const RPGolPlayer* pPlayers = mPlayers;
        if (i == mpCurrentPlayer - pPlayers && !unk33C) {
            return TRUE;
        }
        if (mPlayers[i].mIsHoleOut || pPlayers[i].IsGiveUp()) {
            return FALSE;
        }
        return TRUE;
    }

    // NOTE: The next five have no symbols. Names are guesses.
    /**
     * @brief Tests whether the player has not hit the ball yet
     */
    bool IsReady() const {
        return unk33C;
    }
    /**
     * @brief Lets the player hit the ball
     */
    void EnableShot() {
        mpCurrentPlayer->EndStance(false);
        unk33D = true;
    }
    /**
     * @brief Keeps the player from hitting the ball
     */
    void DisableShot() {
        unk33D = false;
    }
    /**
     * @brief Shows the gauge of the shot
     */
    void ShowGauge() {
        unk344 = true;
    }
    int GetPracticeNum() const {
        return mPracticeNum;
    }

    // NOTE: Name is a guess (RPGolFieldManager)
    bool IsExplain() const {
        return unk4F0;
    }

    int GetScore(int player) const {
        return mPlayers[player].mScore;
    }

    /**
     * @brief Blocks the address for half a second
     */
    void StartWait();
    /**
     * @brief Stops the explanation of the controls
     */
    void EndExplain();
    /**
     * @brief Decides whether to explain the controls
     */
    void SetupExplain();
    /**
     * @brief Ends the hole for the current player
     */
    static void SetHoleOut();
    /**
     * @brief Tests whether every player has finished the hole
     */
    BOOL IsAllHoleOut() const;
    /**
     * @brief Shows the state of the shot in the layout
     */
    void UpdateLayout();
    /**
     * @brief Tests whether the gauge of the shot is hidden
     */
    static BOOL IsGaugeHidden();

private:
    virtual ~RPGolPlayerManager(); // at 0x8

    /**
     * @brief Sorts the players by their scores on the holes before one
     */
    void SetupOrder(int hole);
    /**
     * @brief Selects the player that is farthest from the pin
     */
    void SelectPlayer();

    /**
     * @brief Tests whether the current player aims on the green
     */
    BOOL IsAimGreen() const {
        return mpCurrentPlayer->IsOnGreen() && !mpCurrentPlayer->IsUnk74();
    }
    /**
     * @brief Tests whether the line of the shot is shown
     */
    BOOL IsLineVisible() const {
        return IsAimGreen() && unk33D;
    }

    RPGolPlayerManager();

    RPGolPlayer mPlayers[4];      // at 0x4
    RPGolPlayer* mpCurrentPlayer; // at 0x334
    int mPlayerNum;               // at 0x338
    bool unk33C;                  // at 0x33C
    bool unk33D;                  // at 0x33D
    int mAddressTimer;            // at 0x340, frames the address is held
    bool unk344;                  // at 0x344
    int mPracticeNum;             // at 0x348, practice swings
    int mOrder[4];                // at 0x34C, players in the order of the tee
    RPGolVec3 mLine[33];          // at 0x35C, line of the shot on the ground
    RPGolModel* mpLineModels;     // at 0x4E8, array of three
    RPGolModel* mpSquareModel;    // at 0x4EC, end of the line
    bool unk4F0;                  // at 0x4F0, whether to explain the controls
    int unk4F4;                   // at 0x4F4

    static RPGolPlayerManager* spInstance;
};

//! @}

#endif
