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
 *
 * RPGolMain creates it. It selects whose turn it is, reads the buttons of that
 * player and lets the ball fly when the club hits it. On the green it also
 * draws the line of the shot on the ground.
 *
 * The sequence of the game decides when a player may hit the ball
 * (EnableShot). A swing is only for practice if the club gets to the ball
 * without the address, or too early in it.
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
    void CalcModel();
    void SetupShot(BOOL retry);
    void DrawOpa();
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
     *
     * There is no ball before the first stroke. A ball in the hole and a lost
     * ball only count during the shot of the current player.
     */
    BOOL IsBallVisible(int i) const {
        // MATCH: The player is read through the instance, and its address has
        // two forms below. Otherwise the registers change.
        const RPGolPlayer* pPlayer = &GetInstance()->mPlayers[i];
        if (pPlayer->mScore <= 0) {
            return FALSE;
        }

        const RPGolPlayer* pPlayers = mPlayers;
        if (i == mpCurrentPlayer - pPlayers && !mIsReady) {
            return TRUE;
        }
        if (pPlayer->mIsHoleOut || pPlayers[i].HasPenalty()) {
            return FALSE;
        }
        return TRUE;
    }

    // NOTE: The next five have no symbols. Names are guesses.
    /**
     * @brief Tests whether the player has not hit the ball yet
     */
    bool IsReady() const {
        return mIsReady;
    }
    /**
     * @brief Lets the player address and hit the ball
     */
    void EnableShot() {
        mpCurrentPlayer->EndStance(false);
        mIsShotEnabled = true;
    }
    /**
     * @brief Keeps the player from hitting the ball
     */
    void DisableShot() {
        mIsShotEnabled = false;
    }
    /**
     * @brief Shows the gauge of the shot
     */
    void ShowGauge() {
        mIsGaugeVisible = true;
    }
    int GetPracticeNum() const {
        return mPracticeNum;
    }

    /**
     * @brief Tests whether the explanation of the controls is on
     */
    bool IsExplain() const {
        return mIsExplain;
    }

    int GetScore(int player) const {
        return mPlayers[player].mScore;
    }

    void StartWait();
    void EndExplain();
    void SetupExplain();
    static void SetHoleOut();
    BOOL IsAllHoleOut() const;
    void UpdateLayout();
    static BOOL IsGaugeHidden();

private:
    enum {
        PLAYER_MAX = 4,

        LINE_STEP = 8,                //!< Points for a quarter of the line
        LINE_NUM = 4 * LINE_STEP + 1, //!< Points of the line
    };

    virtual ~RPGolPlayerManager(); // at 0x8

    void SetupOrder(int hole);
    void SelectPlayer();

    /**
     * @brief Tests whether the current player aims on the green, before the
     * address
     */
    BOOL IsAimGreen() const {
        return mpCurrentPlayer->IsOnGreen() && !mpCurrentPlayer->IsAddress();
    }
    /**
     * @brief Tests whether the line of the shot is shown
     */
    BOOL IsLineVisible() const {
        return IsAimGreen() && mIsShotEnabled;
    }

    RPGolPlayerManager();

    RPGolPlayer mPlayers[PLAYER_MAX]; // at 0x4
    RPGolPlayer* mpCurrentPlayer;     // at 0x334
    int mPlayerNum;                   // at 0x338
    bool mIsReady;                    // at 0x33C, the ball is not hit yet
    bool mIsShotEnabled;              // at 0x33D, player may hit the ball
    int mAddressTimer;                // at 0x340, frames the address is held
    bool mIsGaugeVisible;             // at 0x344
    int mPracticeNum;                 // at 0x348, practice swings since Reset
    int mOrder[PLAYER_MAX];           // at 0x34C, player numbers in tee order
    RPGolVec3 mLine[LINE_NUM];        // at 0x35C, line of the shot
    RPGolModel* mpLineModels;         // at 0x4E8, array of three
    RPGolModel* mpSquareModel;        // at 0x4EC, end of the line
    bool mIsExplain;                  // at 0x4F0, the controls are explained
    int mWaitTimer;                   // at 0x4F4, until A works again

    static RPGolPlayerManager* spInstance;
};

//! @}

#endif
