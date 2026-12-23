#ifndef RP_SPORTS_GOL_CAMERA_PLACE_H
#define RP_SPORTS_GOL_CAMERA_PLACE_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPGolScene/RPGolCameraBase.h>

//! @addtogroup rp_gol
//! @{

// NOTE: Only the class name is official (from the unit name). The rest are
// guesses.

/**
 * @brief Camera near the place where the ball lands
 */
class RPGolCameraPlace : public RPGolCameraBase {
public:
    RPGolCameraPlace();
    virtual ~RPGolCameraPlace(); // at 0x8

    virtual f32 VF_0xC(const RPGolBall* pBall);             // at 0xC
    virtual void Start();                                   // at 0x14
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc();                                    // at 0x1C

    /**
     * @brief Tests whether the ball is in the part of its flight that this
     * camera can show
     *
     * @param pCamera Current camera (not used)
     */
    static bool IsBallInRange(const RPGolCameraBase* pCamera);

    /**
     * @brief Makes the camera turn to a point
     */
    void SetTarget(const RPGolVec3* pTarget);

private:
    /**
     * @brief Finds a place for the camera next to the landing position
     *
     * @param[out] pOut Position of the camera
     * @param rLandPos Position where the ball lands
     * @param rEndPos Position where the ball stops
     * @param danger Whether the ball ends in the water, in a bunker or outside
     */
    static void FindPlace(RPGolVec3* pOut, const RPGolVec3& rLandPos,
                          const RPGolVec3& rEndPos, BOOL danger);

    /**
     * @brief Gets how close the ball is to the pin (0-1)
     */
    f32 GetNearRate() const;
    void GetTarget(RPGolVec3* pOut);

    RPGolVec3 mStartBallPos;  // at 0x48
    RPGolVec3 mTarget;        // at 0x54
    RPGolVec3 mTargetVel;     // at 0x60
    f32 mStartHeight;         // at 0x6C
    f32 mEndHeight;           // at 0x70
    int mPinFrame;            // at 0x74, frames since the camera turns to the pin
    const RPGolVec3* mpTarget; // at 0x78
    f32 mTargetRate;          // at 0x7C
};

//! @}

#endif
