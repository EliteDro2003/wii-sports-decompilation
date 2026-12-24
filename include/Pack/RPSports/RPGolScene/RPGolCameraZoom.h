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
 * @brief Camera that watches the ball from the place of the shot
 * @details It takes over from RPGolCameraShot when the ball is far away. It
 * only moves up and down, turns to the ball and zooms in. RPGolCameraManager
 * can then change to RPGolCameraPlace, before or after the ball lands.
 */
class RPGolCameraZoom : public RPGolCameraBase {
public:
    RPGolCameraZoom();
    virtual ~RPGolCameraZoom(); // at 0x8

    virtual f32 GetBallScaleDepth(const RPGolBall* pBall);  // at 0xC
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc();                                    // at 0x1C

private:
    f32 mTurnRate;                   // at 0x48, how fast it turns, grows
    f32 mHeight;                     // at 0x4C, Y position to move to
    f32 mEndHeight;                  // at 0x50, last value of mHeight
    f32 mHeightSpeed;                // at 0x54, units per frame
    RPGolVec3 mTarget;               // at 0x58, point to look at
    RPGolViewClipper* mpViewClipper; // at 0x64
};

//! @}

#endif
