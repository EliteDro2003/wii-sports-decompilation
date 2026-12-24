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
 *
 * @details A control decides when its player swings and where a hit ball goes.
 * RPTnsPlayerManager owns one of each kind for every player (a CPU, a Wii
 * Remote and the trainer), and RPTnsPlayer calls the one that is in use.
 *
 * Directions are in the player's own half: negative Z points to the net.
 */
class RPTnsCtrl : public RP_DEBUG_STUB_2 {
public:
    enum EServe {
        EServe_Normal,   //!< To the diagonal box, in a match
        EServe_Straight, //!< Straight ahead, against the training wall

        EServe_Max
    };

    /**
     * @brief Settings for a serve
     */
    struct ServeParam {
        f32 angle;           // at 0x0, to the side, in degrees
        f32 angleRange;      // at 0x4, largest random change, in degrees
        BOOL isRocketEnable; // at 0x8, whether a fast serve is possible
    };

    /**
     * @brief Speed of a shot, in units per ball step
     */
    struct ShotSpeed {
        f32 horizontal; // at 0x0
        f32 vertical;   // at 0x4
    };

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

    virtual void OnServe(RPTnsBall* pBall); // at 0x20
    /**
     * @brief Called when the racket hits a ball that is not a serve
     */
    virtual void OnHit(RPTnsBall* /* pBall */) {} // at 0x24
    /**
     * @brief Called when a swing starts that is going to hit a ball
     */
    virtual void OnSwing(RPTnsBall* /* pBall */) {} // at 0x28
    /**
     * @brief Called when a player of the other team hits a ball
     */
    virtual void OnEnemyShot() {} // at 0x2C

    void CalcShotDir(nw4r::math::VEC3* pOut, f32 swingAngle, f32 pitch,
                     int side, const nw4r::math::VEC3* pBallPos);

    void Shot(RPTnsBall* pBall, const nw4r::math::VEC3* pDir, f32 power,
              f32 height);

    ShotSpeed CalcShotSpeed(f32 ballZ, f32 height, f32 power, f32 ballY);

public:
    RPTnsPlayer* mpPlayer; // at 0x4
    f32 mPower;            // at 0x8, power of the swing (0-1)

    static ServeParam sServeParams[EServe_Max];
    //! Parameters of the current game, set by its sequence
    static ServeParam* spServeParam;
};

//! @}

#endif
