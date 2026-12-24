#ifndef RP_SPORTS_GOL_CLUB_H
#define RP_SPORTS_GOL_CLUB_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolDebugObject.h>
#include <Pack/RPSports/RPGolScene/RPGolTypes.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolModel;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Base class of the golf clubs
 * @details RPGolClubManager owns one club of each type. A subclass has the
 * numbers of its club: speed, launch angle, distance and power curves.
 *
 * There are two kinds of power. RPGolSwing measures the swing power from the
 * controller. ToShotPower turns it into the shot power: 1 is a full shot. Power
 * above GetPowerLimit, which is lower on bad ground, makes the ball curve to a
 * side (CalcOverPower, CalcSideSpin). The putter has no side spin.
 */
class RPGolClub : public RPGolDebugObject {
public:
    explicit RPGolClub(int type);
    virtual ~RPGolClub() = 0; // at 0x8

    /**
     * @brief Makes the launch velocity and the spin of a shot
     *
     * @param power Shot power
     * @param rDir Shot direction on the ground
     * @param attr Ground attribute under the ball (not used by any club)
     * @param[out] pVel Launch velocity
     * @param[out] pSpin Spin that lifts the ball
     */
    virtual void Shoot(f32 power, const RPGolVec2& rDir, u16 attr,
                       RPGolVec3* pVel, f32* pSpin) = 0; // at 0xC
    /**
     * @brief Turns the excess power of a shot into side spin
     *
     * @param over Result of CalcOverPower, negative to curve to the right
     * @param[out] pSideSpin Side spin of the ball
     */
    virtual void CalcSideSpin(f32 over, f32* pSideSpin) = 0; // at 0x10
    /**
     * @brief Gets the excess power of a shot
     *
     * @param limit Result of GetPowerLimit
     * @param power Shot power
     * @param attr Ground attribute under the ball (not used by any club)
     * @return 0 without excess, and always 0 for the putter. RPGolSwing limits
     * the result to sOverMax
     */
    virtual f32 CalcOverPower(f32 limit, f32 power, u16 attr) = 0; // at 0x14
    /**
     * @brief Converts the swing power to the shot power
     *
     * @param power Swing power
     * @param attr Ground attribute under the ball
     */
    virtual f32 ToShotPower(f32 power, u16 attr) = 0; // at 0x18
    /**
     * @brief Converts the shot power to the swing power
     *
     * @param power Shot power
     * @param attr Ground attribute under the ball
     */
    virtual f32 ToSwingPower(f32 power, u16 attr) = 0; // at 0x1C
    /**
     * @brief Gets the strength of the sound when the club swings down
     *
     * @param power Swing power
     * @param attr Ground attribute under the ball
     */
    virtual f32 GetSwingVolume(f32 power, u16 attr) = 0; // at 0x20
    /**
     * @brief Gets the strength of the sounds, the rumble and the effects when
     * the club hits the ball
     *
     * @param power Swing power
     * @param attr Ground attribute under the ball
     */
    virtual f32 GetImpactPower(f32 power, u16 attr) = 0; // at 0x24
    /**
     * @brief Gets the longest distance that decides which club a shot starts
     * with, in yards
     */
    virtual int GetMaxDistance() const = 0; // at 0x28
    /**
     * @brief Gets the length of the aim line on the course and of the bar on
     * the map, in yards
     */
    virtual int GetDistance() const = 0; // at 0x2C
    /**
     * @brief Gets the distance from the ball to the feet of the player
     */
    virtual f32 GetStanceDistance() const = 0; // at 0x30
    /**
     * @brief Gets the angle that the club adds to the posture of the player, in
     * degrees
     */
    virtual f32 GetPostureAngle() const = 0; // at 0x34
    /**
     * @brief Gets the factor from the motion of the controller to the swing
     * power
     */
    virtual f32 GetSpeedScale() const = 0; // at 0x38
    /**
     * @brief Gets the highest shot power without side spin, on the ground under
     * the current player
     */
    virtual f32 GetPowerLimit() const = 0; // at 0x3C

    RPGolModel* GetModel() const;

    int GetType() const {
        return mType;
    }
    RPGolModel* GetLeftModel() const {
        return mpLeftModel;
    }
    RPGolModel* GetRightModel() const {
        return mpRightModel;
    }

protected:
    void CalcShot(f32 power, f32 minSpeed, f32 maxSpeed, f32 angle, f32 spin,
                  const RPGolVec2& rDir, RPGolVec3* pVel, f32* pSpin);

    static const f32 LOW_BIAS; // Bias of the power curve of a weak swing

    enum { ATTR_NUM = 17 }; // Size of RPGolKColManager::EAttribute

    int mType;                // at 0x4, see RPGolClubManager::EClub
    RPGolModel* mpLeftModel;  // at 0x8, for left-handed players
    RPGolModel* mpRightModel; // at 0xC, for right-handed players
};

//! @}

#endif
