#ifndef RP_SPORTS_BOW_LANE_CHALLENGE_H
#define RP_SPORTS_BOW_LANE_CHALLENGE_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowChallengeDataManager.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief The Spin Control lane: a normal rack behind a set of obstacles
 */
class RPBowLaneChallenge : public RPBowLane {
public:
    virtual void SetupPinRack(); // at 0x1C
    virtual void CollidePinWithSweeper(PinPhysicsBody* pPin,
                         nw4r::math::MTX34* pMtx); // at 0x30
    virtual void CollideBall(BowlingPhysicsData* pData, ThrowContext* pThrow,
                         bool active); // at 0x3C
    virtual void SaveReplayExtra();            // at 0x44
    virtual void RestoreReplayExtra();            // at 0x48

    f32 field_0x2080; // at 0x2080
    f32 field_0x2084; // at 0x2084
    f32 field_0x2088; // at 0x2088 (obstacle linear damping)
    f32 field_0x208C; // at 0x208C (obstacle angular damping)
    f32 field_0x2090; // at 0x2090 (obstacle interaction radius)
    f32 field_0x2094; // at 0x2094 (obstacle angular response)
    f32 field_0x2098; // at 0x2098
    f32 field_0x209C; // at 0x209C
    f32 field_0x20A0; // at 0x20A0
    f32 field_0x20A4; // at 0x20A4
    f32 field_0x20A8; // at 0x20A8
    f32 field_0x20AC; // at 0x20AC
    f32 field_0x20B0; // at 0x20B0
    f32 field_0x20B4; // at 0x20B4
    f32 field_0x20B8; // at 0x20B8
    f32 field_0x20BC; // at 0x20BC
    f32 field_0x20C0; // at 0x20C0
    f32 field_0x20C4; // at 0x20C4
    RPBowChallengeDataManager* mpObstacleMgr; // at 0x20C8
    int mStage;                               // at 0x20CC
    bool field_0x20D0;                        // at 0x20D0
    bool mIsObstacleHit[48];                  // at 0x20D1
    // total size: 0x2104
};

//! @}

#endif
