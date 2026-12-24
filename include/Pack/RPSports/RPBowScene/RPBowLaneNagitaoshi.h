#ifndef RP_SPORTS_BOW_LANE_NAGITAOSHI_H
#define RP_SPORTS_BOW_LANE_NAGITAOSHI_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPinStatus.h>

class RPBowPinModelNagitaoshi;

//! @addtogroup rp_bow
//! @{

/**
 * @brief One triangle of a lane wall, with its normal and edge normals
 */
struct RPBowWallTriangle {
    // total size: 0x58
    nw4r::math::VEC3 vertex[3]; // at 0x0
    nw4r::math::VEC3 normal;    // at 0x24
    nw4r::math::VEC3 edge[3];   // at 0x30
    f32 edgeBias;               // at 0x54
};

/**
 * @brief The twelve triangles of the wall on one side
 */
struct RPBowWall {
    RPBowWallTriangle triangles[12]; // at 0x0

    RPBowWallTriangle& operator[](int i) {
        return triangles[i];
    }
    // total size: 0x420
};

/**
 * @brief The Power Throws lane: up to 91 pins and a wall on each side
 */
class RPBowLaneNagitaoshi : public RPBowLane {
public:
    static const int MAX_ROWS = 11;

    // First, so that the vtable comes out in RPBowSequenceNagitaoshi.cpp, which
    // defines it
    virtual float GetPinCenterHeight(); // at 0x14
    virtual ~RPBowLaneNagitaoshi(); // at 0x8
    virtual void SetupPinRack();  // at 0x1C
    virtual void CollidePinWithFloor(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                         ThrowContext* pThrow, nw4r::math::MTX34* pMtx,
                         nw4r::math::MTX34* pRestMtx,
                         nw4r::math::MTX34* pInvMtx); // at 0x20
    virtual void CollidePinWithLane(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                         ThrowContext* pThrow, nw4r::math::MTX34* pMtx,
                         nw4r::math::MTX34* pRestMtx,
                         nw4r::math::MTX34* pInvMtx, bool active); // at 0x24
    virtual void CollidePinWithBall(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                         ThrowContext* pThrow, nw4r::math::MTX34* pMtx,
                         nw4r::math::MTX34* pRestMtx,
                         nw4r::math::MTX34* pInvMtx, f32 power); // at 0x28
    virtual void CollideSlidingPinWithBall(PinPhysicsBody* pPin, BowlingPhysicsData* pData,
                         ThrowContext* pThrow, nw4r::math::MTX34* pMtx,
                         nw4r::math::MTX34* pRestMtx,
                         nw4r::math::MTX34* pInvMtx); // at 0x2C
    virtual void CollidePinWithSweeper(PinPhysicsBody* pPin,
                         nw4r::math::MTX34* pMtx); // at 0x30
    virtual void MovePin(PinPhysicsBody* pPin,
                         BowlingPhysicsData* pData); // at 0x34
    virtual void CollidePins(BowlingPhysicsData* pData,
                         ThrowContext* pThrow); // at 0x38
    virtual void CollideBall(BowlingPhysicsData* pData, ThrowContext* pThrow,
                         bool active); // at 0x3C
    virtual int GetSwitchWaitFrames();             // at 0x4C

    f32 field_0x2080; // at 0x2080 (pin spacing in X)
    f32 field_0x2084; // at 0x2084 (pin spacing in Z)
    int field_0x2088; // at 0x2088 (fixed number of rows, if at least 1)
    f32 field_0x208C; // at 0x208C
    f32 field_0x2090; // at 0x2090 (largest lane width)
    f32 field_0x2094; // at 0x2094
    f32 field_0x2098; // at 0x2098
    f32 field_0x209C; // at 0x209C
    f32 field_0x20A0; // at 0x20A0 (wall height)
    f32 field_0x20A4; // at 0x20A4 (wall width)
    u8 field_0x20A8;  // at 0x20A8
    f32 field_0x20AC; // at 0x20AC
    f32 field_0x20B0; // at 0x20B0
    f32 field_0x20B4; // at 0x20B4
    f32 field_0x20B8; // at 0x20B8
    f32 field_0x20BC; // at 0x20BC
    f32 field_0x20C0; // at 0x20C0
    f32 field_0x20C4; // at 0x20C4

    // TODO: The second names belong to RPBowLaneChallenge. They stay until
    // RPBowSequenceChallenge uses that class.
    union {
        f32 field_0x20C8; // at 0x20C8
        RPBowPinModelNagitaoshi* powerThrowsPinManager;
    };
    union {
        f32 field_0x20CC; // at 0x20CC
        u8 pad_0x20CC[0x4];
    };

    f32 field_0x20D0; // at 0x20D0
    f32 field_0x20D4; // at 0x20D4
    f32 field_0x20D8; // at 0x20D8
    int field_0x20DC; // at 0x20DC
    int field_0x20E0; // at 0x20E0
    f32 field_0x20E4; // at 0x20E4
    f32 field_0x20E8; // at 0x20E8
    f32 field_0x20EC; // at 0x20EC
    f32 field_0x20F0; // at 0x20F0
    GXColor field_0x20F4; // at 0x20F4

    RPBowWall walls[2];             // at 0x20F8
    PinStatus field_0x2938;         // at 0x2938
    int field_0x294C;               // at 0x294C (number of rows)
    bool field_0x2950;              // at 0x2950
    bool field_0x2951;              // at 0x2951
    nw4r::math::VEC3 field_0x2954[MAX_ROWS]; // at 0x2954
    bool field_0x29D8;                       // at 0x29D8
    // total size: 0x29DC
};

//! @}

#endif
