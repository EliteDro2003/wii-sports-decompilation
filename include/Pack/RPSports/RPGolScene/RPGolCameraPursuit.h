#ifndef RP_SPORTS_GOL_CAMERA_PURSUIT_H
#define RP_SPORTS_GOL_CAMERA_PURSUIT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera that follows a putt to the pin
 * @details RPGolCameraManager owns it. It takes over from RPGolCameraShot when
 * the ball rolls (CheckStart), and works in two parts:
 * - Approach: the closer the ball gets to the pin, the lower and closer the
 *   camera gets. It also turns from the ball to the pin and zooms in.
 * - After that, the camera slows down on its own. It zooms out again if the
 *   ball goes past the pin or was at the rim of the cup.
 */
class RPGolCameraPursuit : public RPGolCameraBase {
public:
    /**
     * @brief Result of CheckStart
     */
    enum ECheck {
        ECheck_Wait,  //!< Not yet
        ECheck_Start, //!< Start this camera
        ECheck_None,  //!< Use the other cameras
    };

public:
    RPGolCameraPursuit();
    virtual ~RPGolCameraPursuit(); // at 0x8

    virtual f32 GetBallScaleDepth(const RPGolBall* pBall);  // at 0xC
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc();                                    // at 0x1C

    static int CheckStart(const RPGolCameraBase* pCamera);
    BOOL IsBallAway();

private:
    // MATCH: The compiler would inline this into Calc
    f32 GetEdgeRate() DECOMP_DONT_INLINE;

    RPGolVec3 mTarget;       // at 0x48, point to look at
    RPGolVec3 mTargetVel;    // at 0x54, units per frame
    RPGolVec3 mEye;          // at 0x60, place that the camera moves to
    RPGolVec3 mEyeVel;       // at 0x6C, units per frame
    RPGolVec3 mBallPos;      // at 0x78, height only from a rolling ball
    f32 mFollowRate;         // at 0x84, how fast it moves to mEye, grows
    f32 mStartBallDist;      // at 0x88, from the camera to the ball
    f32 mStartPinDist;       // at 0x8C, from the ball to the pin
    f32 mStartEyeHeight;     // at 0x90, above the ball
    f32 mStartTargetHeight;  // at 0x94, above the ball
    f32 mStartFovy;          // at 0x98
    f32 mFovySpeed;          // at 0x9C, degrees per frame
    bool mIsApproach;        // at 0xA0, see the class
    bool mIsZoomOut;         // at 0xA1
    bool mIsCupSide;         // at 0xA2, the ball was at the rim of the cup
    f32 mEdgeRate;           // at 0xA4, see GetEdgeRate
    f32 mMoveRate;           // at 0xA8, 0 (start) to 1 (low and close)
    f32 mPinRate;            // at 0xAC, 0 (look at ball) to 1 (look at pin)
    f32 mMoveSpeed;          // at 0xB0, of mMoveRate, per frame
    f32 mPinSpeed;           // at 0xB4, of mPinRate, per frame
};

//! @}

#endif
