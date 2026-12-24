#ifndef RP_SPORTS_GOL_CLUB_SW_H
#define RP_SPORTS_GOL_CLUB_SW_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolClub.h>

//! @addtogroup rp_gol
//! @{

/**
 * @brief Golf club: sand wedge
 * @details RPGolClub describes the functions.
 */
class RPGolClubSW : public RPGolClub {
public:
    RPGolClubSW();
    virtual ~RPGolClubSW(); // at 0x8

    virtual void Shoot(f32 power, const RPGolVec2& rDir, u16 attr,
                       RPGolVec3* pVel, f32* pSpin); // at 0xC
    virtual void CalcSideSpin(f32 over, f32* pSideSpin); // at 0x10
    virtual f32 CalcOverPower(f32 limit, f32 power, u16 attr); // at 0x14
    virtual f32 ToShotPower(f32 power, u16 attr);    // at 0x18
    virtual f32 ToSwingPower(f32 power, u16 attr);   // at 0x1C
    virtual f32 GetSwingVolume(f32 power, u16 attr); // at 0x20
    virtual f32 GetImpactPower(f32 power, u16 attr); // at 0x24
    virtual int GetMaxDistance() const;              // at 0x28
    virtual int GetDistance() const;                 // at 0x2C
    virtual f32 GetStanceDistance() const;           // at 0x30
    virtual f32 GetPostureAngle() const;             // at 0x34
    virtual f32 GetSpeedScale() const;               // at 0x38
    virtual f32 GetPowerLimit() const;               // at 0x3C

private:
    //! Power scale of each ground attribute (RPGolKColManager::EAttribute)
    static f32 sPowerRates[ATTR_NUM];
};

//! @}

#endif
