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
 * @details Positions are in the player's own half: RPTnsPlayer mirrors them for
 * the far end of the court.
 */
class RPTnsPlayerMoveBase : public RP_DEBUG_STUB_2 {
public:
    RPTnsPlayerMoveBase();
    virtual ~RPTnsPlayerMoveBase() {} // at 0x8

    /**
     * @brief Resets the state of the derived class
     */
    virtual void OnReset(); // at 0xC

    virtual void PreCalc() {} // at 0x10
    virtual void SubCalc() {} // at 0x14
    virtual void Calc() {}    // at 0x18
    /**
     * @brief Puts the player at the start position of a point
     */
    virtual void OnStartPoint() {} // at 0x1C

    /**
     * @brief Called when a player of the other team hits a ball
     */
    virtual void OnEnemyShot(RPTnsBall* /* pBall */) {} // at 0x20
    virtual void VF_0x24(const nw4r::math::VEC3* /* pArg */) {} // at 0x24
    /**
     * @brief Called when a player of the same team hits a ball
     */
    virtual void OnTeamShot(RPTnsBall* /* pBall */) {} // at 0x28
    virtual void VF_0x2C() {}                          // at 0x2C
    virtual void VF_0x30() {}                          // at 0x30
    virtual void OnSwing() {}                          // at 0x34
    /**
     * @brief Called when the path of a ball of the other team changes
     */
    virtual void OnEnemyBallPath(RPTnsBall* /* pBall */) {} // at 0x38
    /**
     * @brief Called when the path of a ball of the same team changes
     */
    virtual void OnTeamBallPath(RPTnsBall* /* pBall */) {} // at 0x3C
    virtual int VF_0x40() {
        return 0;
    } // at 0x40
    virtual void VF_0x44(int /* arg0 */) {} // at 0x44

    /**
     * @brief Resets the movement
     */
    void Reset();

public:
    RPTnsPlayer* mpPlayer;      // at 0x4
    nw4r::math::VEC3 mPos;      // at 0x8
    nw4r::math::VEC3 mVelocity; // at 0x14
    RPUtlDir mDir;              // at 0x20
    f32 unk44;                  // at 0x44
    f32 unk48;                  // at 0x48
};

//! @}

#endif
