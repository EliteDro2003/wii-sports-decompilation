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

    // NOTE: The arguments and the results are not known yet.
    virtual void VF_0xC() = 0;  // at 0xC
    virtual void VF_0x10() = 0; // at 0x10
    virtual void VF_0x14() = 0; // at 0x14
    virtual void VF_0x18() = 0; // at 0x18
    virtual void VF_0x1C() = 0; // at 0x1C
    virtual void VF_0x20() = 0; // at 0x20
    virtual void VF_0x24() = 0; // at 0x24
    virtual void VF_0x28() = 0; // at 0x28
    virtual void VF_0x2C() = 0; // at 0x2C
    virtual void VF_0x30() = 0; // at 0x30
    virtual void VF_0x34() = 0; // at 0x34
    virtual void VF_0x38() = 0; // at 0x38
    virtual void VF_0x3C() = 0; // at 0x3C

    /**
     * @brief Gets the model that fits the current player
     */
    RPGolModel* GetModel() const;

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

    int mType;            // at 0x4
    RPGolModel* mpModel1; // at 0x8
    RPGolModel* mpModel2; // at 0xC
};

//! @}

#endif
