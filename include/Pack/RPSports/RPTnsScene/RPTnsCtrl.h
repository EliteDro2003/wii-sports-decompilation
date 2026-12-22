#ifndef RP_SPORTS_TNS_CTRL_H
#define RP_SPORTS_TNS_CTRL_H
#include <Pack/types_pack.h>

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
 * @brief Base class for the control of a player
 */
class RPTnsCtrl : public RP_DEBUG_STUB_2 {
public:
    RPTnsCtrl();
    virtual ~RPTnsCtrl() {} // at 0x8

    virtual void Reset() {} // at 0xC
    /**
     * @brief Resets the control for a new point
     */
    virtual void OnStartPoint() {
        Reset();
    } // at 0x10

    virtual void PreCalc() {} // at 0x14
    virtual void SubCalc() {} // at 0x18
    virtual void Calc() {}    // at 0x1C

    /**
     * @brief Serves a ball
     */
    virtual void OnServe(RPTnsBall* pBall); // at 0x20
    /**
     * @brief Hits a ball
     */
    virtual void OnHit(RPTnsBall* /* pBall */) {} // at 0x24
    /**
     * @brief Called when a swing starts with a ball in reach
     */
    virtual void OnSwing(RPTnsBall* /* pBall */) {} // at 0x28
    /**
     * @brief Called when a player of the other team hits a ball
     */
    virtual void OnEnemyShot(RPTnsBall* /* pBall */) {} // at 0x2C

public:
    RPTnsPlayer* mpPlayer; // at 0x4
    f32 unk8;              // at 0x8
};

//! @}

#endif
