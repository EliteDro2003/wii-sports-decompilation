#ifndef RP_SPORTS_BOW_LANE_COLLISION_H
#define RP_SPORTS_BOW_LANE_COLLISION_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>

// Types and helpers that the collision tests of the Bowling lanes share: the
// normal lane (RPBowCollisionLane.cpp), Power Throws and Spin Control.

//! @addtogroup rp_bow
//! @{

/**
 * @brief One contact of a sphere with the lane, a wall or an obstacle
 */
struct RPBowLaneHit {
    // Each triangle of the lane's collision mesh has a type. The code adds
    // contacts of the types 2, 6 and 9. The names of 2 and 5 are guesses.
    enum EType {
        EType_Boards = 0,
        EType_Gutter = 1,
        EType_Wall = 2, //!< Walls beside the pins, walls of Power Throws
        EType_BackWall = 3,
        EType_PitFloor = 5,  //!< The floor behind the lane
        EType_BackSlope = 6, //!< gBackSlopes
        EType_Obstacle = 9,  //!< RPBowLaneChallenge
    };

    nw4r::math::VEC3 normal; // at 0x0
    f32 depth;               // at 0xC
    int type;                // at 0x10 (EType)
    nw4r::math::VEC3 pos;    // at 0x14
};

/**
 * @brief The result of the sphere test against one triangle,
 * RPBowKColTestTriangle
 */
struct RPBowWallContact {
    nw4r::math::VEC3 pos;    // at 0x0
    nw4r::math::VEC3 normal; // at 0xC
    f32 depth;               // at 0x18
    u16 attribute;           // at 0x1C
    u8 _1E[0x6];
};

/**
 * @brief PinPhysicsBody with the types that the collision tests use
 */
struct RPBowPinHitState {
    u8 _000[0x264];
    // Went over an edge of the boards or touched something else than the boards
    int hasLeftBoards;    // at 0x264
    u8 _268;
    u8 hasBallSound;      // at 0x269 (the sound of the ball was played)
    u8 hasLaneSound;      // at 0x26A (the sound of the lane was played)
    u8 _26B;
    u32 pinSoundFlags[4]; // at 0x26C (one bit for each pin that it hit with a
                          // sound, 30 in a word)
    f32 settleLimits[4];  // at 0x27C (see RPBowLaneSetPinSettleLimits)
    int mode;             // at 0x28C (see RPBowLane::MovePin)
    u8 hasHitPitFloor;    // at 0x290 (the floor behind the lane)
    u8 _291[0x7];
    void* pSound;         // at 0x298
    u8 hasHitSlope;       // at 0x29C (the slope behind the lane)
    u8 _29D[0xF];
    int offBoardsSteps;   // at 0x2AC (steps since it went over an edge of the
                          // boards, 0 before that)
    int enlargeSteps;     // at 0x2B0 (counts down in each step while the
                          // pin is enlarged)

    /**
     * @brief Tests whether the pin went over an edge of the boards less than 20
     * steps ago
     */
    bool HasJustLeftBoards() const {
        if (offBoardsSteps == 0) {
            return false;
        }
        return offBoardsSteps < 20;
    }
};

#define PIN_HIT(pPin) reinterpret_cast<RPBowPinHitState*>(pPin)

// The thickness of the lane's collision mesh: how deep below a triangle a
// sphere still touches it. The tests of the pins and of the ball set their own
#define MESH_THICKNESS(pMesh)                                                  \
    (*reinterpret_cast<f32*>((pMesh)->pEntry + 0x10))

// These macros work in the member functions of a lane
#define LANE_BALL pBall
#define BALL_POS static_cast<EGG::Vector3f&>(LANE_BALL->GetPos())
#define BALL_VEL static_cast<EGG::Vector3f&>(LANE_BALL->GetVelocity())

/**
 * @brief The protected members of the ball that these tests use
 */
struct RPBowBallView {
    u8 _00[0x6C];
    f32 radius; // at 0x6C
    u8 _70[0x70];
    EGG::Vector3f spin; // at 0xE0 (around the ball's own axes)
};

#define BALL_VIEW reinterpret_cast<RPBowBallView*>(pBall)

// RPBowCollisionLane.cpp
bool CheckBallLaneIntersection(f32* pPos, f32 radius);

extern "C" {
// RPBowSound.cpp: a pin hits another pin
void RPBowSoundStartPinPin(void* pSound, int isSideLane, f32 strength,
                           f32 pitch);

// RPBowRigid.cpp: pushes a body, moves it, and changes its velocity
void RPBowRigidPush(PhysicsBody* pBody, const nw4r::math::VEC3& rPoint,
                    const nw4r::math::VEC3& rForce, f32 scale, int linear,
                    int angular);
void RPBowRigidAddMove(PhysicsBody* pBody,
                       const nw4r::math::VEC3& rPoint);
void RPBowRigidAddVelocity(PhysicsBody* pBody,
                           const nw4r::math::VEC3& rPoint);

// RPBowPin.cpp: gets one of the pin's eight collision spheres
void RPBowPinGetSphere(PinPhysicsBody* pBody, int idx, nw4r::math::VEC3* pVec1,
                       f32* pValue, nw4r::math::VEC3* pVec2);

// RPBowLane.cpp
bool RPBowLaneIsMinSpeedZone(void* pLane, const nw4r::math::VEC3* pPos,
                             const BowlingPhysicsData* pData);

// RPBowSound.cpp: two that play any sound, the rolling ball, the back wall, and
// a pin that hits the lane
void RPBowSoundStartFalloff(void* pSound, u32 id, int num, f32 strength);
void RPBowSoundStart(void* pSound, u32 id, int isSideLane, f32 strength);
void RPBowSoundHoldRoll(void* pSound, u32 id, int isSideLane, f32 strength);
void RPBowSoundStartBallWall(void* pSound, int isSideLane, f32 strength);
void RPBowSoundStartPinFloor(void* pSound, int isSideLane, f32 strength);

// RPBowKColManager.cpp: the contacts of a sphere with the mesh of the Power
// Throws lane, and with the mesh of the other lanes
int RPBowKColManagerCheckPowerThrows(LaneBvhData* pBvhData, RPBowLaneHit* pOut,
                                     int maxHits, const nw4r::math::VEC3* pPos,
                                     f32 radius, f32 width);
int RPBowKColManagerCheckLane(LaneBvhData* pBvhData, RPBowLaneHit* pOut,
                              int maxHits, const nw4r::math::VEC3* pPos,
                              BOOL useBackWall, BOOL isWide, f32 radius);

// RPBowKCol.cpp: tests a sphere against one triangle
BOOL RPBowKColTestTriangle(RPBowWallContact* pHit, const nw4r::math::VEC3* pPos,
                           const nw4r::math::VEC3* pVertex,
                           const nw4r::math::VEC3* pFace,
                           const nw4r::math::VEC3* pEdge0,
                           const nw4r::math::VEC3* pEdge2,
                           const nw4r::math::VEC3* pEdge1, f32 radius,
                           f32 height);
}

static inline const f32& GetBallRadius(const RPBowBallView* pBall) {
    return pBall->radius;
}

// MATCH: Vector3f with a conversion from VEC3 that copies one component after
// the other. The constructor of Vector3f copies whole words.
struct RPBowVector : public EGG::Vector3f {
    RPBowVector(const nw4r::math::VEC3& rVec)
        : EGG::Vector3f(rVec.x, rVec.y, rVec.z) {}
};

// MATCH: VEC3 with an assignment that copies one component after the other
struct RPBowPoint : public nw4r::math::VEC3 {
    RPBowPoint& operator=(const nw4r::math::VEC3& rVec) {
        x = rVec.x;
        y = rVec.y;
        z = rVec.z;
        return *this;
    }
};

static inline PinSphere* GetPinVecs(PinPhysicsBody* pPin) {
    return pPin->spheres;
}

static inline void SetContactPlane(RPBowBallContact* pContact,
                                   const nw4r::math::VEC3& rNormal,
                                   f32 depth) {
    pContact->normal.x = rNormal.x;
    pContact->normal.y = rNormal.y;
    pContact->normal.z = rNormal.z;
    pContact->depth = depth;
}

/**
 * @brief Gets the position of the ball
 */
static inline nw4r::math::VEC3 GetThrowPos(const ThrowContext* pThrow) {
    return nw4r::math::VEC3(pThrow->ballMtx._03, pThrow->ballMtx._13,
                            pThrow->ballMtx._23);
}

//! @}

#endif
