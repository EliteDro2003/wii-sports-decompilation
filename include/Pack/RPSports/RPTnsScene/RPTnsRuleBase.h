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
 * @details RPTnsSequenceManager owns one rule for each game mode. The players
 * and the balls report what happens with NotifyShot and NotifyBallEvent. The
 * rule then counts the score and ends the point.
 *
 * Every player has a position on the court, 0 to 3. Bit 0 is the end of the
 * court, 0 for the near one. Bit 1 is 0 for the player at the baseline and 1
 * for the player at the net.
 */
class RPTnsRuleBase : public RP_DEBUG_STUB_2 {
public:
    enum { cPositionNum = 4 };

    /**
     * @brief Events of a ball
     *
     * @details RPTnsBall reports only the first two bounces after a hit.
     */
    enum EEvent {
        EEvent_Out,       //!< The first bounce was outside the court
        EEvent_Net,       //!< The first bounce was on the side of the hitter
        EEvent_TwoBounce, //!< The ball bounced twice
        EEvent_Fault,     //!< The serve missed the service box
        EEvent_Let,       //!< The serve touched the net. Never sent
        EEvent_In,        //!< The first bounce was in. Not for a good serve
        EEvent_End,       //!< The ball is lost. The rules send it themselves
        EEvent_Serve,
        EEvent_Hit, //!< A player hit the ball, but not as a serve
        EEvent_Toss,
        EEvent_TossFall, //!< The tossed ball fell down. No rule uses it
        //! The ball hit the target on the wall, or went between the poles
        EEvent_Target,
        //! The ball hit the wall next to the target, or missed the poles
        EEvent_MissTarget,
    };

    /**
     * @brief State of the point
     */
    enum EState {
        EState_None,  //!< Since the reset, until the first StartPoint
        EState_Ready, //!< Waits for the serve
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

    void Reset();
    void Update();
    void StartPoint();

    BOOL IsServer(int player) const;
    int GetServer() const;
    void UpdatePlayers();

    void NotifyShot(RPTnsPlayer* pPlayer, BOOL isAfter);
    void NotifyBallEvent(RPTnsBall* pBall, int event);

    void PlaySystemSe(u32 id);
    int GetOpponent(int player) const;
    void ShowMiss(RPTnsBall* pBall, int message, int time);

    int GetPosition(int player) const {
        return mPositions[player];
    }
    int GetPlayerAt(int position) const {
        return mPlayers[position];
    }

public:
    int mState;          // at 0x4, see EState
    int mServerPosition; // at 0x8, 0 or 1, so it is also the team
    // Half of the court that the server stands in: 0 right, 1 left. Only a
    // match changes it, the trainings keep 0
    int mServeSide;      // at 0xC
    int mTurnTeam;       // at 0x10, team that has to hit next
    int mIsCourtChanged; // at 0x14, the teams changed ends. Always 0
    int mPositions[cPositionNum]; // at 0x18, by player
    int mPlayers[cPositionNum];   // at 0x28, by position
};

//! @}

#endif
