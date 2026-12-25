#ifndef RP_SPORTS_BOW_LANE_CHALLENGE_H
#define RP_SPORTS_BOW_LANE_CHALLENGE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief The lane of Spin Control and Picking Up Spares: the pins of a stage,
 * and obstacles that the ball must curve around
 *
 * The two games share one lane object. RPBowSequenceChallenge runs both and
 * places the pins and obstacles of each stage through mpObstacleMgr. The ball
 * can push the obstacles away. After the first touch it slowly loses the spin
 * around the vertical axis, which the lane alone does not take away.
 *
 * The obstacles are bodies like the pins, with a box of 12 triangles as their
 * shape. "Width" below is ObstacleInstance::baseScale, half the width of the
 * box.
 */
class RPBowLaneChallenge : public RPBowLane {
public:
    virtual void SetupPinRack(); // at 0x1C
    virtual void CollidePinWithSweeper(PinPhysicsBody* pPin,
                                       nw4r::math::MTX34* pMtx); // at 0x30
    virtual void CollideBall(BowlingPhysicsData* pData, ThrowContext* pThrow,
                             bool active); // at 0x3C
    virtual void SaveReplayExtra();        // at 0x44
    virtual void RestoreReplayExtra();     // at 0x48

    // The tuning. RPBowLaneChallengeInit sets it.
    f32 obstacleFriction;          // at 0x2080 (static and kinetic)
    f32 obstacleSpinFriction;      // at 0x2084 (spin around the contact's
                                   // normal that each step takes away)
    f32 obstacleLinearDamping;     // at 0x2088
    f32 obstacleAngularDamping;    // at 0x208C
    f32 obstacleInteractionRadius; // at 0x2090
    f32 obstacleAngularResponse;   // at 0x2094

    // How hard the ball pushes an obstacle, between two widths
    f32 pushWidthMin;   // at 0x2098
    f32 pushWidthMax;   // at 0x209C
    f32 pushRateNarrow; // at 0x20A0
    f32 pushRateWide;   // at 0x20A4

    // How much the ball bounces off an obstacle, between two widths
    f32 bounceNarrow;   // at 0x20A8
    f32 bounceWide;     // at 0x20AC
    f32 bounceWidthMin; // at 0x20B0
    f32 bounceWidthMax; // at 0x20B4

    // The size of the hit effect, between two sound volumes
    f32 effectVolumeMin; // at 0x20B8
    f32 effectScaleMin;  // at 0x20BC
    f32 effectVolumeMax; // at 0x20C0
    f32 effectScaleMax;  // at 0x20C4

    RPBowChallengeDataManager* mpObstacleMgr; // at 0x20C8
    int mStage;                               // at 0x20CC (only written)
    bool isObstacleTouched;                   // at 0x20D0 (in this throw)
    bool mIsObstacleHit[48];                  // at 0x20D1 (sound was played)
    // total size: 0x2104
};

//! @}

#endif
