#ifndef RP_SPORTS_GOL_CAMERA_PURSUIT_H
#define RP_SPORTS_GOL_CAMERA_PURSUIT_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera that follows the ball on the green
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

    /**
     * @brief Tests whether this camera can take over from a camera
     */
    static int CheckStart(const RPGolCameraBase* pCamera);
    /**
     * @brief Tests whether the ball leaves the area that the camera can show
     */
    BOOL IsBallAway();

private:
    /**
     * @brief Gets how close the ball is to the edge of the screen (0-1)
     */
    // NOTE: The compiler would inline this into Calc
    f32 GetEdgeRate() DECOMP_DONT_INLINE;

    RPGolVec3 mTarget;       // at 0x48
    RPGolVec3 mTargetVel;    // at 0x54
    RPGolVec3 mEye;          // at 0x60
    RPGolVec3 mEyeVel;       // at 0x6C
    RPGolVec3 mBallPos;      // at 0x78
    f32 mFollowRate;         // at 0x84
    f32 mStartBallDist;      // at 0x88
    f32 mStartPinDist;       // at 0x8C
    f32 mStartEyeHeight;     // at 0x90, above the ball
    f32 mStartTargetHeight;  // at 0x94, above the ball
    f32 mStartFovy;          // at 0x98
    f32 mFovySpeed;          // at 0x9C
    bool mIsApproach;        // at 0xA0, before the ball reaches the pin
    bool mIsZoomOut;         // at 0xA1
    bool mIsCupSide;         // at 0xA2
    f32 mEdgeRate;           // at 0xA4
    f32 mMoveRate;           // at 0xA8
    f32 mPinRate;            // at 0xAC
    f32 mMoveSpeed;          // at 0xB0
    f32 mPinSpeed;           // at 0xB4
};

//! @}

#endif
