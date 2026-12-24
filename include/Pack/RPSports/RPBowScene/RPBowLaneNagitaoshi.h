#ifndef RP_SPORTS_BOW_LANE_NAGITAOSHI_H
#define RP_SPORTS_BOW_LANE_NAGITAOSHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>

//! @addtogroup rp_bow
//! @{

/**
 * @brief One triangle of a lane wall, with its normal and edge normals
 */
struct RPBowWallTriangle {
    // total size: 0x58
    nw4r::math::VEC3 vertex[3]; // at 0x0
    nw4r::math::VEC3 normal;    // at 0x24
    //! Normals of the edges, in the plane of the triangle
    nw4r::math::VEC3 edge[3];   // at 0x30
    //! Distance of edge 1 from vertex 0. Edges 0 and 2 go through vertex 0
    f32 edgeBias;               // at 0x54
};

/**
 * @brief The twelve triangles of the wall on one side
 */
struct RPBowWall {
    //! Two triangles for each side of a box
    static const int TRIANGLE_NUM = 12;

    RPBowWallTriangle triangles[TRIANGLE_NUM]; // at 0x0

    RPBowWallTriangle& operator[](int i) {
        return triangles[i];
    }
    // total size: 0x420
};

/**
 * @brief The Power Throws lane: up to 91 pins and a wall on each side
 * @details RPBowScene owns it, and RPBowSequenceNagitaoshi runs the game on it.
 *
 * The pins stand in rows of 1, 2, 3 and so on. The lane has no gutters. It gets
 * wider with the number of rows, and the walls stand at its edges. The physics
 * is the one of RPBowLane with its own copy of the tuning, and most collision
 * tests are replaced.
 *
 * The ball can also roll on top of a wall. In the last stage, a ball that gets
 * to the end of the lane up there hits a hidden switch. After a while, the
 * collision sphere at the top of every pin gets large for a moment, which
 * knocks the pins over.
 */
class RPBowLaneNagitaoshi : public RPBowLane {
public:
    //! Number of pins in 13 rows
    static const int PIN_MAX = 91;
    //! Number of points of a pin's outline, from the foot to the top
    static const int PIN_OUTLINE_NUM = 11;

    // MATCH: first, so that the vtable comes out in
    // RPBowSequenceNagitaoshi.cpp, which defines it
    virtual float GetPinCenterHeight(); // at 0x14
    virtual ~RPBowLaneNagitaoshi();     // at 0x8
    virtual void SetupPinRack();        // at 0x1C
    virtual void CollidePinWithFloor(
        PinPhysicsBody* pPin, BowlingPhysicsData* pData, ThrowContext* pThrow,
        nw4r::math::MTX34* pMtx, nw4r::math::MTX34* pRestMtx,
        nw4r::math::MTX34* pInvMtx); // at 0x20
    virtual void CollidePinWithLane(
        PinPhysicsBody* pPin, BowlingPhysicsData* pData, ThrowContext* pThrow,
        nw4r::math::MTX34* pMtx, nw4r::math::MTX34* pRestMtx,
        nw4r::math::MTX34* pInvMtx, bool active); // at 0x24
    virtual void CollidePinWithBall(
        PinPhysicsBody* pPin, BowlingPhysicsData* pData, ThrowContext* pThrow,
        nw4r::math::MTX34* pMtx, nw4r::math::MTX34* pRestMtx,
        nw4r::math::MTX34* pInvMtx, f32 power); // at 0x28
    virtual void CollidePitPinWithBall(
        PinPhysicsBody* pPin, BowlingPhysicsData* pData, ThrowContext* pThrow,
        nw4r::math::MTX34* pMtx, nw4r::math::MTX34* pRestMtx,
        nw4r::math::MTX34* pInvMtx); // at 0x2C
    virtual void CollidePinWithSweeper(PinPhysicsBody* pPin,
                                       nw4r::math::MTX34* pMtx); // at 0x30
    virtual void MovePin(PinPhysicsBody* pPin,
                         BowlingPhysicsData* pData); // at 0x34
    virtual void CollidePins(BowlingPhysicsData* pData,
                             ThrowContext* pThrow); // at 0x38
    virtual void CollideBall(BowlingPhysicsData* pData, ThrowContext* pThrow,
                             bool active); // at 0x3C
    virtual int GetSwitchWaitSteps();      // at 0x4C

    // The next members are tuning values. Only RPBowLaneNagitaoshiInit sets
    // them. Speeds are per physics step.

    //! Distance between two pins of a row
    f32 pinSpacingX; // at 0x2080
    //! Distance between two rows
    f32 pinSpacingZ; // at 0x2084
    //! Number of rows in all stages, or 0 to use lastRow
    int fixedRowNum; // at 0x2088
    //! Space between the last row and the edge of the lane, on each side
    f32 rackMargin; // at 0x208C
    f32 minLaneWidth; // at 0x2090
    //! How strongly a wall pushes a pin away, while the ball is not near
    f32 wallPushRate; // at 0x2094
    //! Bounce of the ball behind the lane
    f32 pitBounce; // at 0x2098
    //! X of two planes of the debug view. RPBowKColManagerCheckPowerThrows gets
    //! it too, but ignores it
    f32 meshWidth; // at 0x209C
    f32 wallHeight; // at 0x20A0
    f32 wallWidth; // at 0x20A4
    //! Draws the debug view of the walls and limits. Only ever 0
    u8 isDebugDraw; // at 0x20A8

    // On top of a wall, the ball is pushed to one side, except between these
    // two limits. They count from the edge of the lane outward.

    //! Closer to the middle than this, the push goes to the lane
    f32 wallTopInnerX; // at 0x20AC
    //! Farther out than this, the push goes away from the lane
    f32 wallTopOuterX; // at 0x20B0
    //! Speed that the push adds in each step
    f32 wallTopPush; // at 0x20B4

    // Effect of the ball on a wall. The scale follows the speed.
    f32 wallEffectSpeedMin; // at 0x20B8
    f32 wallEffectScaleMin; // at 0x20BC
    f32 wallEffectSpeedMax; // at 0x20C0
    f32 wallEffectScaleMax; // at 0x20C4
    //! No effect behind this Z
    f32 wallEffectEndZ; // at 0x20C8

    //! The ball must be higher than this to hit the hidden switch
    f32 switchMinY; // at 0x20CC
    //! The ball must be behind this Z to hit the hidden switch
    f32 switchZ; // at 0x20D0

    // Volume of the ball on a wall: 0 at the first speed, full at the second
    f32 wallSoundSpeedMin; // at 0x20D4
    f32 wallSoundSpeedMax; // at 0x20D8

    //! Steps from the switch to the large pins, in a replay
    int replaySwitchSteps; // at 0x20DC
    //! Steps from the switch to the large pins, in the real throw
    int liveSwitchSteps; // at 0x20E0

    // The two spheres that show the hidden switch, one above each wall of the
    // last stage

    //! X of the right sphere. The left one is on the other side of 0
    f32 switchDrawX; // at 0x20E4
    f32 switchDrawY; // at 0x20E8
    f32 switchDrawZ; // at 0x20EC
    f32 switchDrawScale; // at 0x20F0
    GXColor switchColor; // at 0x20F4

    //! Walls at the negative X side and at the positive X side
    RPBowWall walls[2]; // at 0x20F8
    //! Pins that the real throw left standing. They stand up again when its
    //! replay ends. None during the real throw
    PinStatus replayStandingPins; // at 0x2938
    //! Index of the last row. 12 in the last stage
    int lastRow; // at 0x294C
    //! The ball went over a side wall. The sequence clears it
    bool hasLeftLane; // at 0x2950
    //! The ball touched something behind the lane. The sequence clears it
    bool hasTouchedPit; // at 0x2951
    //! Centers of the circles of a pin's outline, from the pin's center
    nw4r::math::VEC3 pinOutline[PIN_OUTLINE_NUM]; // at 0x2954
    //! The throw is the real one, and not its replay
    bool isLiveThrow; // at 0x29D8
    // total size: 0x29DC
};

//! @}

#endif
