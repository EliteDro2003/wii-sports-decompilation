#ifndef RP_SPORTS_GOL_CAMERA_ZOOM_H
#define RP_SPORTS_GOL_CAMERA_ZOOM_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// Forward declarations
class RPGolViewClipper;

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera that turns towards the flying ball and zooms in
 */
class RPGolCameraZoom : public RPGolCameraBase {
public:
    RPGolCameraZoom();
    virtual ~RPGolCameraZoom(); // at 0x8

    virtual f32 GetBallScaleDepth(const RPGolBall* pBall);  // at 0xC
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc();                                    // at 0x1C

private:
    f32 mTurnRate;                   // at 0x48
    f32 mHeight;                     // at 0x4C
    f32 mEndHeight;                  // at 0x50
    f32 mHeightSpeed;                // at 0x54
    RPGolVec3 mTarget;               // at 0x58
    RPGolViewClipper* mpViewClipper; // at 0x64
};

//! @}

#endif
