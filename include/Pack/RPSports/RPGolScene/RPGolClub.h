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
 */
class RPGolClub : public RPGolDebugObject {
public:
    explicit RPGolClub(int type);
    virtual ~RPGolClub() = 0; // at 0x8

    // NOTE: The names of the virtual functions are guesses, made from their code.

    /**
     * @brief Makes the launch velocity and the spin of a shot
     *
     * @param power Shot power
     * @param rDir Shot direction on the ground
     * @param attr Ground attribute under the ball (not used by any club)
     * @param[out] pVel Launch velocity
     * @param[out] pSpin Spin
     */
    virtual void Shoot(f32 power, const RPGolVec2& rDir, u16 attr,
                       RPGolVec3* pVel, f32* pSpin) = 0; // at 0xC
    virtual void VF_0x10(f32 power, f32* pOut) = 0;      // at 0x10
    /**
     * @brief Gets the speed of a time inside the swing
     *
     * @note The caller (RPGolSwing) passes the ground attribute, but no club
     * reads it.
     */
    virtual f32 VF_0x14(f32 start, f32 time, u16 attr) = 0; // at 0x14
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
    virtual f32 VF_0x20(f32 power, u16 attr) = 0;      // at 0x20
    virtual f32 VF_0x24(f32 power, u16 attr) = 0;      // at 0x24
    virtual int GetMaxDistance() const = 0;            // at 0x28
    virtual int GetDistance() const = 0;               // at 0x2C
    virtual f32 VF_0x30() const = 0;                   // at 0x30
    virtual f32 VF_0x34() const = 0;                   // at 0x34
    virtual f32 VF_0x38() const = 0;                   // at 0x38
    /**
     * @brief Gets the power limit on the ground under the current player
     */
    virtual f32 GetPowerLimit() const = 0; // at 0x3C

    /**
     * @brief Gets the model that fits the current player
     */
    RPGolModel* GetModel() const;

    int GetType() const {
        return mType;
    }
    RPGolModel* GetModel1() const {
        return mpModel1;
    }
    RPGolModel* GetModel2() const {
        return mpModel2;
    }

protected:
    /**
     * @brief Makes the launch velocity and the spin of a shot
     *
     * @param power Shot power (0-1)
     * @param minSpeed Speed at no power
     * @param maxSpeed Speed at full power
     * @param angle Launch angle, in degrees
     * @param spin Spin at full power
     * @param rDir Shot direction on the ground
     * @param pVel Launch velocity
     * @param pSpin Spin
     */
    void CalcShot(f32 power, f32 minSpeed, f32 maxSpeed, f32 angle, f32 spin,
                  const RPGolVec2& rDir, RPGolVec3* pVel, f32* pSpin);

    static const f32 UNK_0_2; // 0.2, used by every club

    enum { ATTR_NUM = 17 };

    int mType;            // at 0x4
    RPGolModel* mpModel1; // at 0x8
    RPGolModel* mpModel2; // at 0xC
};

//! @}

#endif
