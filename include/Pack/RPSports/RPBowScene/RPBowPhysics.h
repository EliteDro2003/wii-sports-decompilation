#ifndef RP_SPORTS_BOW_PHYSICS_H
#define RP_SPORTS_BOW_PHYSICS_H
#include <Pack/types_pack.h>

#include <Pack/RPKernel.h>

//! @addtogroup rp_bow
//! @{

class RPSysEffect;

/**
 * @brief Position, axes and speeds of a rigid body
 * @details Lengths are in units of 10 cm and speeds are per physics step. The
 * collisions of a step do not change the body at once: each delta keeps its
 * lowest and its highest value, and the end of the step adds both. So several
 * equal pushes count as one.
 *
 * There is no inertia. A spin says how far the first axis of its name turns
 * toward the other axes in a step, for example angularVelXY.x is X toward Y
 * and angularVelXY.y is X toward Z. The z values of the spins are not used.
 */
struct PhysicsBodyState {
    // total size: 0xF4

    nw4r::math::VEC3 position;           // offset 0x0, size 0xC
    nw4r::math::VEC3 linearVelocity;     // offset 0xC, size 0xC
    nw4r::math::VEC3 previousPosition;   // offset 0x18, size 0xC

    nw4r::math::VEC3 minPositionDelta;   // offset 0x24, size 0xC
    nw4r::math::VEC3 maxPositionDelta;   // offset 0x30, size 0xC

    nw4r::math::VEC3 minVelocityDelta;   // offset 0x3C, size 0xC
    nw4r::math::VEC3 maxVelocityDelta;   // offset 0x48, size 0xC

    // The speed is multiplied by it in each step
    f32 linearDamping;                   // offset 0x54, size 0x4

    nw4r::math::VEC3 basisX;             // offset 0x58, size 0xC
    nw4r::math::VEC3 basisY;             // offset 0x64, size 0xC
    nw4r::math::VEC3 basisZ;             // offset 0x70, size 0xC

    // x: X toward Y, y: X toward Z
    nw4r::math::VEC3 angularVelXY;       // offset 0x7C, size 0xC
    // x: Y toward Z, y: Y toward X
    nw4r::math::VEC3 angularVelYZ;       // offset 0x88, size 0xC
    // x: Z toward X, y: Z toward Y
    nw4r::math::VEC3 angularVelZX;       // offset 0x94, size 0xC

    nw4r::math::VEC3 minAngularDeltaXY;  // offset 0xA0, size 0xC
    nw4r::math::VEC3 maxAngularDeltaXY;  // offset 0xAC, size 0xC

    nw4r::math::VEC3 minAngularDeltaYZ;  // offset 0xB8, size 0xC
    nw4r::math::VEC3 maxAngularDeltaYZ;  // offset 0xC4, size 0xC

    nw4r::math::VEC3 minAngularDeltaZX;  // offset 0xD0, size 0xC
    nw4r::math::VEC3 maxAngularDeltaZX;  // offset 0xDC, size 0xC

    f32 angularDamping;                  // offset 0xE8, size 0x4
    // How much a push turns the body, when the push has no value of its own
    f32 angularResponseScale;            // offset 0xEC, size 0x4
    // A push that misses the center by this distance or more does not move the
    // body, it only turns it
    f32 interactionRadius;               // offset 0xF0, size 0x4
};

/**
 * @brief A rigid body: the base of the pins, and the obstacles of Spin Control
 * @details The functions that push and step it are in RPBowRigid.cpp.
 */
struct PhysicsBody {
    // total size: 0xFC

    //! @brief Starts a step: moves and turns the body, clears its deltas (0x8)
    virtual void Calc();

    //! @brief Zeroes the position, axes, speeds and deltas, but not the damping
    //! and the radius (0xC)
    virtual void Reset() {
        state.position = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.linearVelocity = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.basisX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.basisY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.basisZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.angularVelXY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.angularVelYZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.angularVelZX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.minPositionDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.maxPositionDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.minVelocityDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.maxVelocityDelta = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.minAngularDeltaXY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.maxAngularDeltaXY = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.minAngularDeltaYZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.maxAngularDeltaYZ = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.minAngularDeltaZX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.maxAngularDeltaZX = nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
        state.previousPosition = state.position;
    }

    PhysicsBodyState state;  // offset 0x4, size 0xF4
    u8 flags;                // offset 0xF8, size 0x1, only cleared, use unknown
    // 3 bytes of padding (not a member: the copy assignment skips them)

    void fn_80329088(float, float, float, float);
};

/**
 * @brief One of the eight collision spheres of a pin
 */
struct PinSphere {
    // total size: 0x1C
    nw4r::math::VEC3 pos;   // offset 0x0, size 0xC, center
    nw4r::math::VEC3 move;  // offset 0xC, size 0xC, since the last step
    float radius;           // offset 0x18, size 0x4
};

/**
 * @brief The physics of one pin
 * @details The lane owns its pins through a PinManager. The functions of a pin
 * are in RPBowPin.cpp. RPBowLane decides when they run and does the collisions.
 *
 * The position of a pin is its center of mass, not its foot. Collisions use one
 * of two shapes: eight spheres on the axis of the pin, or an outline of 11
 * radii at equal heights. The outline is for the ball, and for the boards until
 * hasLeftBoards is set. The spheres are for everything else. The ball also uses
 * them for a pin that has hit the slope or the floor behind the lane.
 */
struct PinPhysicsBody : public PhysicsBody {
    // total size: 0x2B4
    // PhysicsBody                  // offset 0x0, size 0xFC
    nw4r::math::VEC3 startPos;      // offset 0xFC, size 0xC, at the foot
    nw4r::math::MTX34 restMtx;      // offset 0x108, size 0x30, last step's pose
    nw4r::math::MTX34 invMtx;       // offset 0x138, size 0x30, inverse of pose
    float height;                   // offset 0x168, size 0x4
    float centerHeight;             // offset 0x16C, size 0x4, above the foot
    PinSphere spheres[8];           // offset 0x170, size 0xE0, foot to head
    bool isFallen;                  // offset 0x250, size 0x1
    bool isActive;                  // offset 0x251, size 0x1
    u8 pad_0x252[0x2];              // offset 0x252, size 0x2

    // Shape of the pin, these point into the tuning
    f32* pOutlineRadii;             // offset 0x254, size 0x4, 11 values
    f32* pSphereRadii;              // offset 0x258, size 0x4, 8 values
    f32* pWideSphereRadii;          // offset 0x25C, size 0x4, 8 values
    f32* pSphereSpacings;           // offset 0x260, size 0x4, to the next one

    // Went over an edge of the boards or touched something else than the
    // boards. From then on the pin collides with the mesh of the lane.
    s32 hasLeftBoards;              // offset 0x264, size 0x4
    u8 flag_0x268;                  // offset 0x268, size 0x1, only cleared
    u8 hasBallSound;                // offset 0x269, size 0x1, hit by the ball
    u8 hasLaneSound;                // offset 0x26A, size 0x1, hit the lane
    u8 pad_0x26B;                   // offset 0x26B, size 0x1
    // One bit for each pin that it hit with a sound, 30 in a word
    s32 pinSoundFlags[4];           // offset 0x26C, size 0x10

    // Limits for a pin at rest (see RPBowPinCheckSettled)
    f32 fallenMaxMove;              // offset 0x27C, size 0x4
    f32 fallenMaxSpin;              // offset 0x280, size 0x4
    f32 standingMaxMove;            // offset 0x284, size 0x4
    f32 standingMaxSpin;            // offset 0x288, size 0x4

    // 0 free, 1 lifted by the pin setter, 2 held still (never set), 3
    // lowered (see RPBowLane::MovePin)
    int mode;                       // offset 0x28C, size 0x4
    u8 hasHitPitFloor;              // offset 0x290, size 0x1, behind the lane
    u8 pad_0x291[0x3];              // offset 0x291, size 0x3
    f32 spinLimit;                  // offset 0x294, size 0x4
    void* pSound;                   // offset 0x298, size 0x4, RPBowSoundObject
    u8 hasHitSlope;                 // offset 0x29C, size 0x1, behind the lane
    u8 pad_0x29D[0x3];              // offset 0x29D, size 0x3
    RPSysEffect* pEffect;           // offset 0x2A0, size 0x4, trail of the pin
    int settleFrames;               // offset 0x2A4, size 0x4, frames at rest
    bool isSettled;                 // offset 0x2A8, size 0x1
    u8 pad_0x2A9[0x3];              // offset 0x2A9, size 0x3
    // 0 until the pin goes over an edge of the boards, then counts steps
    int offBoardsSteps;             // offset 0x2AC, size 0x4
    // Steps left with a big sphere at the head. Only Power Throws sets it.
    s32 enlargeSteps;               // offset 0x2B0, size 0x4

    PinPhysicsBody();

    //! @brief Puts the pin back at its start position (0xC)
    virtual void Reset();
};

/**
 * @brief The pins of one lane
 * @details Power Throws has 91 of them in a longer array. The normal order is
 *
 *     [6] [7] [8] [9]
 *       [3] [4] [5]
 *         [1] [2]
 *           [0]
 */
struct PinManager {
    PinPhysicsBody* pPinBodies[10];  // offset 0x0, size 0x28
};

/**
 * @brief The tuning of the bowling physics
 * @details RPBowLane::SetDefaultTuning fills it and ApplyTuning gives a part of
 * it to the ball and the pins. All lanes share one. Power Throws has a copy
 * with some changes.
 *
 * Lengths are in units of 10 cm, and speeds are per physics step (normally 240
 * per second). In the names, Bounce is a push that grows with the speed of the
 * hit, and Turn is how much a push also turns the pin. It does not change how
 * much the push moves the pin.
 *
 * No official names are known. The names come from how the code uses the
 * values.
 */
struct BowlingPhysicsData {
    // total size: 0x2D0
    // Debug shapes
    u8 drawPinSpheres;          // at 0x0
    u8 drawPinOutlines;         // at 0x1
    u8 drawPinMarkers;          // at 0x2, see RPBowPinDebugDraw
    u8 drawFriction;            // at 0x3
    u8 drawBackSlope;           // at 0x4
    u8 flag_05;                 // at 0x5, no use known
    u8 curveHitsHarder;         // at 0x6, see RPBowLaneStartImpact
    u8 flag_07;                 // at 0x7, no use known

    // Sizes and places
    f32 pinSpacingX;            // at 0x8, between the pins of a row
    f32 pinSpacingZ;            // at 0xC, between two rows
    f32 laneEndZ;               // at 0x10
    f32 laneWidth;              // at 0x14, the boards
    f32 headPinDistance;        // at 0x18, -Z of the head pin
    f32 playerZ;                // at 0x1C
    f32 field_20;               // at 0x20, 20 to 2C only go to the lane mesh
    f32 field_24;               // at 0x24
    f32 field_28;               // at 0x28
    f32 field_2C;               // at 0x2C
    f32 speedMeasureZ;          // at 0x30, the speed of the throw is read here
    f32 backWallMinHeight;      // at 0x34
    f32 pinMeshThickness;       // at 0x38, of the lane mesh, for pins
    f32 ballMeshThickness;      // at 0x3C, of the lane mesh, for the ball
    f32 pinRemoveZ;             // at 0x40, a pin behind it is turned off
    f32 besideLaneX;            // at 0x44, the ball is beside the lane
    f32 sideLanePinMaxX;        // at 0x48, limit for the pins of NPC lanes
    f32 freeBoxMinX;            // at 0x4C, box without a minimum ball speed
    f32 freeBoxMaxX;            // at 0x50
    f32 freeBoxMinZ;            // at 0x54
    f32 freeBoxMaxZ;            // at 0x58, a ball behind it has come back
    f32 returnWallZ;            // at 0x5C, for a ball that hit the back wall

    // Pins: pushes, gravity and damping
    f32 lanePushByDepth;        // at 0x60
    f32 lanePushBySpeed;        // at 0x64
    f32 pinPushByDepth;         // at 0x68, between two pins
    f32 pinPushBySpeed;         // at 0x6C
    f32 pinGravity;             // at 0x70
    f32 pinLinearDamping;       // at 0x74
    f32 pinAngularDamping;      // at 0x78
    f32 pinInteractionRadius;   // at 0x7C
    f32 pinAngularResponse;     // at 0x80
    f32 ballHitSpinRate;        // at 0x84, spin of the ball from a hit on a pin
    f32 field_88;               // at 0x88, no use known
    f32 pinHeight;              // at 0x8C
    f32 pinCenterHeight;        // at 0x90, above the foot
    f32 pinSpinLimit;           // at 0x94
    f32 floorPush;              // at 0x98, the boards, while the pin is on them
    f32 floorPushBySpeed;       // at 0x9C
    f32 floorFriction;          // at 0xA0
    f32 floorFrictionTurn;      // at 0xA4
    f32 pinHitRate;             // at 0xA8, push on the pin by the ball
    f32 ballHitRate;            // at 0xAC, push on the ball by the pin
    f32 pinHitRateBehind;       // at 0xB0, the same behind the end of the lane
    f32 ballHitRateBehind;      // at 0xB4
    f32 spinPushRate;           // at 0xB8, spin of the ball that pushes a pin
    f32 ballHitTurn;            // at 0xBC
    f32 pinBounce;              // at 0xC0, between two pins
    f32 pinHitTurn;             // at 0xC4
    f32 field_C8;               // at 0xC8, no use known
    f32 field_CC;               // at 0xCC, no use known
    f32 pitFriction;            // at 0xD0, the floor behind the lane
    f32 meshFriction;           // at 0xD4, all other surfaces, the slope too
    f32 meshFrictionTurn;       // at 0xD8
    f32 boardsBounce;           // at 0xDC, also the gutter
    f32 slopeBounce;            // at 0xE0, the slope behind the pins
    f32 slopeTurn;              // at 0xE4
    f32 wallBounce;             // at 0xE8
    f32 backWallBounce;         // at 0xEC
    f32 pitFloorBounce;         // at 0xF0
    f32 field_F4;               // at 0xF4, no use known
    f32 floorTurn;              // at 0xF8
    f32 boardsTurn;             // at 0xFC, times sphereTurn
    f32 wallTurn;               // at 0x100
    f32 pitPinPushByDepth;      // at 0x104, the ball on a pin in the pit

    // Ball
    f32 ballMass;               // at 0x108
    f32 ballGravity;            // at 0x10C
    f32 ballRadius;             // at 0x110
    f32 ballRestSpeed;          // at 0x114
    f32 ballDrag;               // at 0x118
    f32 ballBounce;             // at 0x11C
    f32 ballBackWallBounce;     // at 0x120
    f32 ballMinSpeed;           // at 0x124
    f32 ballSpinFriction;       // at 0x128
    f32 field_12C;              // at 0x12C, no use known

    // A curved ball hits harder. The dot limits compare the direction of the
    // throw with the one at the hit: up to Min the effect is full, from Max on
    // there is none.
    f32 widePinDotMin;          // at 0x130
    f32 widePinDotMax;          // at 0x134
    f32 widePinFrames;          // at 0x138, an int, each frame has 4 steps
    f32 curveBallHitTurn;       // at 0x13C, instead of ballHitTurn
    f32 curveSlopeBounce;       // at 0x140, instead of slopeBounce
    f32 ballHitDotMin;          // at 0x144
    f32 ballHitDotMax;          // at 0x148
    f32 slopeDotMin;            // at 0x14C
    f32 slopeDotMax;            // at 0x150

    // Both
    f32 overlapFixRate;         // at 0x154, part of an overlap that is undone

    // Shape of a pin, from the foot to the head: outline points at equal
    // heights, and eight collision spheres
    f32 outlineRadius0;         // at 0x158
    f32 outlineRadius1;         // at 0x15C
    f32 outlineRadius2;         // at 0x160
    f32 outlineRadius3;         // at 0x164
    f32 outlineRadius4;         // at 0x168
    f32 outlineRadius5;         // at 0x16C
    f32 outlineRadius6;         // at 0x170
    f32 outlineRadius7;         // at 0x174
    f32 outlineRadius8;         // at 0x178
    f32 outlineRadius9;         // at 0x17C
    f32 outlineRadius10;        // at 0x180
    f32 sphereRadius0;          // at 0x184
    f32 sphereRadius1;          // at 0x188
    f32 sphereRadius2;          // at 0x18C
    f32 sphereRadius3;          // at 0x190
    f32 sphereRadius4;          // at 0x194
    f32 sphereRadius5;          // at 0x198
    f32 sphereRadius6;          // at 0x19C
    f32 sphereRadius7;          // at 0x1A0
    f32 wideSphereRadius0;      // at 0x1A4, for a curved ball
    f32 wideSphereRadius1;      // at 0x1A8
    f32 wideSphereRadius2;      // at 0x1AC
    f32 wideSphereRadius3;      // at 0x1B0
    f32 wideSphereRadius4;      // at 0x1B4
    f32 wideSphereRadius5;      // at 0x1B8
    f32 wideSphereRadius6;      // at 0x1BC
    f32 wideSphereRadius7;      // at 0x1C0
    f32 sphereSpacing0;         // at 0x1C4, to the next one, the last is unused
    f32 sphereSpacing1;         // at 0x1C8
    f32 sphereSpacing2;         // at 0x1CC
    f32 sphereSpacing3;         // at 0x1D0
    f32 sphereSpacing4;         // at 0x1D4
    f32 sphereSpacing5;         // at 0x1D8
    f32 sphereSpacing6;         // at 0x1DC
    f32 sphereSpacing7;         // at 0x1E0
    f32 sphereTurn0;            // at 0x1E4, hits on the boards
    f32 sphereTurn1;            // at 0x1E8
    f32 sphereTurn2;            // at 0x1EC
    f32 sphereTurn3;            // at 0x1F0
    f32 sphereTurn4;            // at 0x1F4
    f32 sphereTurn5;            // at 0x1F8
    f32 sphereTurn6;            // at 0x1FC
    f32 sphereTurn7;            // at 0x200

    // A pin that moves and spins less than a part of these is at rest. The
    // limits for fallen pins grow with the time after the hit.
    f32 restMaxMove;            // at 0x204, per step
    f32 restMaxSpin;            // at 0x208
    f32 restMoveGrowth;         // at 0x20C, per frame
    f32 restSpinGrowth;         // at 0x210

    // Sounds: the volume goes from 0 at the Min speed to 1 at the Max speed
    f32 ballFallMinSpeed;       // at 0x214
    f32 ballFallMaxSpeed;       // at 0x218
    f32 ballPinMinSpeed;        // at 0x21C, the ball hits a pin
    f32 ballPinMaxSpeed;        // at 0x220
    f32 pinPinMinSpeed;         // at 0x224, a pin hits a pin
    f32 pinPinMaxSpeed;         // at 0x228
    f32 pinLaneMinSpeed;        // at 0x22C, a pin hits the lane
    f32 pinLaneMaxSpeed;        // at 0x230
    f32 backWallMinSpeed;       // at 0x234, the ball hits the back wall
    f32 backWallMaxSpeed;       // at 0x238
    f32 rollMaxSpeed;           // at 0x23C, the ball rolls
    f32 field_240;              // at 0x240, an int, 60. No use known
    u8 playBallPinSound;        // at 0x244
    u8 playPinPinSound;         // at 0x245
    u8 playPinLaneSound;        // at 0x246
    u8 field_247;               // at 0x247, no use known

    // Effects of the pins. Color and alpha go from the Start to the End value
    // between the distances Near and Far.
    f32 effectColorNear;        // at 0x248
    f32 effectColorFar;         // at 0x24C
    f32 effectColorStart;       // at 0x250
    f32 effectColorEnd;         // at 0x254
    f32 effectAlphaNear;        // at 0x258
    f32 effectAlphaFar;         // at 0x25C
    f32 effectAlphaStart;       // at 0x260
    f32 effectAlphaEnd;         // at 0x264
    f32 hitEffectMinSpeed;      // at 0x268, the ball hits a pin

    // Friction of the boards for the ball, from Z 0 to Z -192: ten static
    // values, then ten kinetic ones
    f32 friction[20];           // at 0x26C

    // Slope behind the pins, from top to bottom
    f32 slopeZ0;                // at 0x2BC, at height 10
    f32 slopeZ1;                // at 0x2C0
    f32 slopeZ2;                // at 0x2C4
    f32 slopeY1;                // at 0x2C8
    f32 slopeY2;                // at 0x2CC
};

extern BowlingPhysicsData gBowlingPhysicsData;

//! @}

#endif
