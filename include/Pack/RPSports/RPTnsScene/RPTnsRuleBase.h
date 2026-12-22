#ifndef RP_SPORTS_TNS_RULE_BASE_H
#define RP_SPORTS_TNS_RULE_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBall;
class RPTnsPlayer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class for the rules of a game mode
 *
 * @details Court positions: bit 0 is the end of the court and bit 1 picks one
 * of the two players of that end.
 */
class RPTnsRuleBase : public RP_DEBUG_STUB_2 {
public:
    enum { cPositionNum = 4 };

    /**
     * @brief Events of a ball
     */
    enum EEvent {
        EEvent_Out,       //!< The ball bounced outside the court
        EEvent_Net,       //!< The ball bounced before it crossed the net
        EEvent_TwoBounce, //!< The ball bounced twice
        EEvent_Fault,     //!< The serve missed
        EEvent_Let,       //!< The serve touched the net
        EEvent_In,        //!< The ball bounced inside the court
        EEvent_End,       //!< The ball is not in play anymore
        EEvent_Serve,
        EEvent_Hit,
        EEvent_Toss,
        EEvent_10,
        EEvent_Target,     //!< The ball hit the target
        EEvent_MissTarget, //!< The ball missed the target
    };

    enum EState {
        EState_None,
        EState_Ready, //!< Before the first shot
        EState_Play,
        EState_End,
    };

public:
    RPTnsRuleBase();
    virtual ~RPTnsRuleBase() {} // at 0x8

    virtual void OnReset();                                 // at 0xC
    virtual void Calc();                                    // at 0x10
    virtual void OnStartPoint();                            // at 0x14
    virtual void OnShot(RPTnsPlayer* pPlayer, BOOL isAfter); // at 0x18
    virtual void OnBallEvent(RPTnsBall* pBall, int event);  // at 0x1C

    /**
     * @brief Resets the rule and puts the players at their first positions
     */
    void Reset();
    /**
     * @brief Calls Calc
     */
    void Update();
    /**
     * @brief Starts a point: resets the players and the balls
     */
    void StartPoint();

    /**
     * @brief Tests whether a player is the server
     */
    BOOL IsServer(int player) const;
    /**
     * @brief Gets the player that serves
     */
    int GetServer() const;
    /**
     * @brief Rebuilds the position to player table
     */
    void UpdatePlayers();

    /**
     * @brief Calls OnShot
     */
    void NotifyShot(RPTnsPlayer* pPlayer, BOOL isAfter);
    /**
     * @brief Records a shot for the replay and calls OnBallEvent
     */
    void NotifyBallEvent(RPTnsBall* pBall, int event);

    /**
     * @brief Plays a system sound effect
     */
    void PlaySystemSe(u32 id);
    /**
     * @brief Gets the player at the other end, opposite a player
     */
    int GetOpponent(int player) const;
    /**
     * @brief Shows a miss message at a ball
     *
     * @param pBall Ball
     * @param type Message
     * @param time Frames to show the message, or -1
     */
    void ShowMiss(RPTnsBall* pBall, int type, int time);

    int GetPosition(int player) const {
        return mPositions[player];
    }
    int GetPlayerAt(int position) const {
        return mPlayers[position];
    }

public:
    int mState;                   // at 0x4
    int mServerPosition;          // at 0x8
    int unkC;                     // at 0xC
    int unk10;                    // at 0x10
    int mIsCourtChanged;          // at 0x14
    int mPositions[cPositionNum]; // at 0x18, by player
    int mPlayers[cPositionNum];   // at 0x28, by position
};

//! @}

#endif
