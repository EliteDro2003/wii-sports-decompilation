#ifndef RP_SPORTS_TNS_RULE_MATCH_H
#define RP_SPORTS_TNS_RULE_MATCH_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPTnsScene/RPTnsRuleBase.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Rule of a match
 */
class RPTnsRuleMatch : public RPTnsRuleBase {
public:
    enum { cTeamNum = 2, cSetNum = 5 };

    /**
     * @brief How the last ball ended
     */
    enum EResult {
        EResult_None,
        EResult_Out,
        EResult_Fault,
        EResult_DoubleFault,
        EResult_Let,
    };

    /**
     * @brief What the last point ended
     */
    enum EFinish {
        EFinish_None,
        EFinish_Game,
        EFinish_Set,
        EFinish_Match,
    };

    /**
     * @brief What the next point can end
     */
    enum EChance {
        EChance_None,
        EChance_Match = 2,
        EChance_Game,  //!< The server can win the game
        EChance_Break, //!< The other team can win the game
    };

public:
    RPTnsRuleMatch();
    virtual ~RPTnsRuleMatch(); // at 0x8

    virtual void OnReset() override;      // at 0xC
    virtual void Calc() override;         // at 0x10
    virtual void OnStartPoint() override; // at 0x14
    virtual void OnShot(RPTnsPlayer* pPlayer,
                        BOOL isAfter) override; // at 0x18
    virtual void OnBallEvent(RPTnsBall* pBall,
                             int event) override; // at 0x1C

    /**
     * @brief Starts the first point of the match
     */
    void StartMatch();
    /**
     * @brief Starts the first point of a game
     */
    void StartGame();

private:
    void AddPoint(RPTnsBall* pBall, int team);
    void AddGame(int team) DECOMP_DONT_INLINE;

    /**
     * @brief Gets the team of a player
     */
    int GetTeam(int player) const {
        return mIsCourtChanged ^ (mPositions[player] & 1);
    }

public:
    int mGames[cTeamNum][cSetNum]; // at 0x38, games won in each set
    int mSets[cTeamNum];           // at 0x60, sets won
    int mPoints[cTeamNum];         // at 0x68, points in this game
    int mChance;                   // at 0x70, EChance
    int unk74;                     // at 0x74
    int mSet;                      // at 0x78, current set
    int mGameCount;                // at 0x7C, games played
    int mResult;                   // at 0x80, EResult
    int mFaultNum;                 // at 0x84, -1 before the first serve
    int mFinish;                   // at 0x88, EFinish
    int unk8C;                     // at 0x8C
    int mDeuceNum;                 // at 0x90
    int mWinTeam;                  // at 0x94, team that won the last point
    int mWinPlayer;                // at 0x98, player that won the last point
    int mLastPlayer;               // at 0x9C, last player that hit the ball
    nw4r::math::VEC3 mBallPos;     // at 0xA0, where the last point ended
    int mGameNum;                  // at 0xAC, games to win a set
    int mServeTimer;               // at 0xB0, frames until the server is called
};

//! @}

#endif
