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
 * @details RPGolCameraManager owns it, and starts it for the last part of a
 * shot. The simulation of the shot (RPGolBall) tells where the ball will land
 * and stop. The camera stays at one place to the side of the shot (FindPlace),
 * and sinks after the ball lands.
 *
 * It looks at a point (mTarget) that follows the ball slowly. The point moves
 * from the ball to the pin the closer the ball gets to it. When the ball has
 * stopped away from the pin, the camera can turn until it shows both. In target
 * practice, it turns to the pin that marks the target (RPGolTargetPin).
 */
class RPGolCameraPlace : public RPGolCameraBase {
public:
    RPGolCameraPlace();
    virtual ~RPGolCameraPlace(); // at 0x8

    virtual f32 GetBallScaleDepth(const RPGolBall* pBall);  // at 0xC
    virtual void Start();                                   // at 0x14
    virtual void StartFrom(const RPGolCameraBase* pCamera); // at 0x18
    virtual void Calc();                                    // at 0x1C

    static bool IsBallInRange(const RPGolCameraBase* pCamera);

    void SetTarget(const RPGolVec3* pTarget);

private:
    static RPGolVec3 FindPlace(const RPGolVec3& rLandPos,
                               const RPGolVec3& rEndPos, BOOL danger);
    static RPGolVec3 GetMiddle(const RPGolVec3& rA, const RPGolVec3& rB);

    // NOTE: These have no symbols, because they are inlined everywhere
    void GetTarget(RPGolVec3* pOut, f32 rate);
    f32 GetNearRate() const;
    static f32 GetPinRate(int frame);

    RPGolVec3 mStartBallPos;   // at 0x48, ball when the camera started
    RPGolVec3 mTarget;         // at 0x54, point to look at
    RPGolVec3 mTargetVel;      // at 0x60, units per frame
    f32 mStartHeight;          // at 0x6C, Y position until the ball lands
    f32 mEndHeight;            // at 0x70, Y position to sink to
    int mPinFrame;             // at 0x74, 0 until it turns to the pin, see Calc
    const RPGolVec3* mpTarget; // at 0x78, from SetTarget, or NULL
    f32 mTargetRate;           // at 0x7C, 0 (ball) to 1 (mpTarget)
};

//! @}

#endif
