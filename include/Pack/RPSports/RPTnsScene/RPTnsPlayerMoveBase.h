#ifndef RP_SPORTS_TNS_PLAYER_MOVE_BASE_H
#define RP_SPORTS_TNS_PLAYER_MOVE_BASE_H
#include <Pack/types_pack.h>

#include <Pack/RPUtility/RPUtlDirMath.h>
#include <Pack/RPUtility/RP_DEBUG_STUB_2.h>
#include <nw4r/math.h>

//! @addtogroup rp_tns
//! @{

// Forward declarations
class RPTnsBall;
class RPTnsPlayer;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class for the movement of a player
 *
 * @details RPTnsPlayerManager creates one movement of each kind for every
 * player, and gives the one in use to RPTnsPlayer. The derived classes move the
 * player to the ball (RPTnsPlayerMoveWalkBase), or keep it at one place: the
 * trainer, or everyone in a menu and at the end of a match.
 *
 * Positions are in the player's own half: 10 units are about a meter, the net
 * is at Z = 0, and the player looks to -Z with +X on its right. RPTnsPlayer
 * mirrors them for the far end of the court.
 */
class RPTnsPlayerMoveBase : public RP_DEBUG_STUB_2 {
public:
    /**
     * @brief What ended in the match, for SetMode
     */
    enum EMode {
        EMode_GameEnd,  //!< A game ended
        EMode_PointEnd, //!< A point ended
    };

public:
    RPTnsPlayerMoveBase();
    virtual ~RPTnsPlayerMoveBase() {} // at 0x8

    virtual void OnReset(); // at 0xC

    /**
     * @brief Updates the movement once per frame, before the ball steps
     */
    virtual void PreCalc() {} // at 0x10
    /**
     * @brief Updates the movement for one ball step (there are four per frame)
     */
    virtual void SubCalc() {} // at 0x14
    /**
     * @brief Updates the movement once per frame, after the ball steps
     */
    virtual void Calc() {} // at 0x18
    /**
     * @brief Puts the player at the start position of a point
     */
    virtual void OnStartPoint() {} // at 0x1C

    /**
     * @brief Called when a player of the other team hits a ball
     */
    virtual void OnEnemyShot(RPTnsBall* /* pBall */) {} // at 0x20
    /**
     * @brief Moves the player by one ball step
     *
     * @param isReal FALSE when a swing is only simulated
     */
    virtual void Step(int /* isReal */) {} // at 0x24
    /**
     * @brief Called when this player or the partner hits a ball
     */
    virtual void OnTeamShot(RPTnsBall* /* pBall */) {} // at 0x28
    /**
     * @brief Saves the movement before a swing is simulated
     */
    virtual void SaveState() {} // at 0x2C
    /**
     * @brief Goes back to the movement of SaveState
     */
    virtual void LoadState() {} // at 0x30
    /**
     * @brief Called when a swing starts, also when it is only simulated
     */
    virtual void OnSwing() {} // at 0x34
    /**
     * @brief Called when the control sets the spin of a ball of the other team
     * after the shot, which can change its path
     */
    virtual void OnEnemyBallPath(RPTnsBall* /* pBall */) {} // at 0x38
    /**
     * @brief Called when the control sets the spin of a ball that this player
     * hit after the shot, which can change its path
     */
    virtual void OnTeamBallPath(RPTnsBall* /* pBall */) {} // at 0x3C
    /**
     * @brief Gets the side of the body that the ball will be on
     *
     * @return RPTnsPlayer::ESide. RPTnsPlayerMoveWalkBase also returns 3, when
     * the player does not walk to a ball. The others always return ESide_Right
     */
    virtual int GetSide() {
        return 0;
    } // at 0x40
    /**
     * @brief Called at the end of a point and of a game in a match
     *
     * @param mode EMode
     */
    virtual void SetMode(int /* mode */) {} // at 0x44

    void Reset();

public:
    RPTnsPlayer* mpPlayer;      // at 0x4
    nw4r::math::VEC3 mPos;      // at 0x8
    nw4r::math::VEC3 mVelocity; // at 0x14, per ball step
    RPUtlDir mDir;              // at 0x20

    //! Horizontal distance to the place where the ball is 20 ball steps after
    //! the start of a forehand or a backhand: 0 at 10 units, 1 at 30 units or
    //! more, negative when it is closer. It is 0 for the other swings, and when
    //! the ball is not near or on the wrong side
    f32 mSwingDistRate; // at 0x44
    //! From 0 (exhausted) to 1 (fresh). A tired player is slower. Only a CPU
    //! gets tired in a rally, and the losers of a match are set to 0
    f32 mStamina; // at 0x48
};

//! @}

#endif
