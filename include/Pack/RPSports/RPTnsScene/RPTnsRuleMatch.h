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
 *
 * @details RPTnsSequenceManager owns it. It counts the points and the games,
 * and gives the four players their places for each serve. When a ball is lost,
 * it decides which team gets the point. RPTnsSequenceVs then shows the replay
 * and starts the next point.
 *
 * A match has one set (RPTnsConfig::mSetNum), and the team that first wins
 * mGameNum games wins it. The points of a game count like in RPTnsLytVsScore:
 * 3 is 40, and 4 after a deuce is the advantage.
 */
class RPTnsRuleMatch : public RPTnsRuleBase {
public:
    enum { cTeamNum = 2, cSetNum = 5 };

    /**
     * @brief How the last ball ended. Nothing reads it
     */
    enum EBallResult {
        EBallResult_None, //!< In play, in the net or after two bounces
        EBallResult_Out,
        EBallResult_Fault,
        EBallResult_DoubleFault,
        EBallResult_Let, //!< Never happens, see RPTnsRuleBase::EEvent
    };

    /**
     * @brief What the last ball ended
     */
    enum EResult {
        EResult_Point, //!< Only a point, or nothing yet
        EResult_Game,
        EResult_Set, //!< Never happens, because a match has only one set
        EResult_Match,
    };

    /**
     * @brief Caption for the next point: what it can end
     */
    enum EText {
        EText_None,
        EText_Match = 2, //!< One of the teams can win the match
        EText_Game,  //!< The server can win the game
        EText_Break, //!< The other team can win the game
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

    void StartMatch();
    void StartGame();

    /**
     * @brief Tests whether the last point ended a game
     */
    BOOL IsGameEnd() const {
        return (mResult == EResult_Game) | (mResult == EResult_Set) |
               (mResult == EResult_Match);
    }
    int GetWinner() const {
        return mWinner;
    }
    BOOL IsScore(int score0, int score1) const {
        return mScores[0] == score0 && mScores[1] == score1;
    }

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
    int mScores[cTeamNum];         // at 0x68, points in this game
    int mText;                     // at 0x70, EText
    int unk74;                     // at 0x74, set to 0 and never read
    int mSet;                      // at 0x78, current set, always 0
    int mGameCount;                // at 0x7C, games played
    int mBallResult;               // at 0x80, EBallResult
    int mFaultNum;                 // at 0x84, in this point, -1 before a fault
    int mResult;                   // at 0x88, EResult
    int unk8C;                     // at 0x8C, never used
    int mDeuceNum;                 // at 0x90, in the whole match
    int mWinner;                   // at 0x94, team that won the last point
    // Player that made the last point, see OnShot. After a fault or a double
    // fault it is the server
    int mPointPlayer;          // at 0x98
    int mLastPlayer;           // at 0x9C, last player that hit the ball
    nw4r::math::VEC3 mBallPos; // at 0xA0, where the last point ended
    int mGameNum;              // at 0xAC, games to win the set
    int mServeTimer;           // at 0xB0, frames until the audience murmurs
};

//! @}

#endif
