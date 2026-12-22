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
    enum EServe { EServe_Normal, EServe_Straight, EServe_Max };

    /**
     * @brief Settings for a serve
     */
    struct ServeParam {
        f32 angle;           // at 0x0, in degrees
        f32 angleRange;      // at 0x4, in degrees
        BOOL isRocketEnable; // at 0x8
    };

    /**
     * @brief Speed of a shot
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

    /**
     * @brief Gets the direction of a shot
     *
     * @param[out] pOut Direction in the player's own half
     * @param swingAngle Angle of the racket, in radians
     * @param aimAngle Angle of the aim, in radians
     * @param side Side of the body, RPTnsPlayer::ESide
     * @param pBallPos Position of the ball
     */
    void CalcShotDir(nw4r::math::VEC3* pOut, f32 swingAngle, f32 aimAngle,
                     int side, const nw4r::math::VEC3* pBallPos);

    /**
     * @brief Shoots a ball at a speed that suits its position
     *
     * @param pBall Ball
     * @param pDir Direction in the player's own half
     * @param power Power (0-1)
     * @param height Height of the shot (0-1)
     */
    void Shot(RPTnsBall* pBall, const nw4r::math::VEC3* pDir, f32 power,
              f32 height);

    /**
     * @brief Interpolates the table of shot speeds
     *
     * @param ballZ Distance of the ball from the net (0-1)
     * @param height Height of the shot (0-1)
     * @param power Power (0-1)
     * @param ballY Height of the ball (0-1)
     * @return Horizontal and vertical speed
     */
    ShotSpeed CalcShotSpeed(f32 ballZ, f32 height, f32 power, f32 ballY);

public:
    RPTnsPlayer* mpPlayer; // at 0x4
    f32 mPower;            // at 0x8, power of the swing (0-1)

    static ServeParam sServeParams[EServe_Max];
    static ServeParam* spServeParam;
};

//! @}

#endif
