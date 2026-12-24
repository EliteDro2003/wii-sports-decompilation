#ifndef RP_SPORTS_BOW_LANE_COLLISION_H
#define RP_SPORTS_BOW_LANE_COLLISION_H
#include <Pack/types_pack.h>

#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>

// Types and helpers that the collision tests of the Bowling lanes share. No
// official symbols exist for them. Names are guesses.

//! @addtogroup rp_bow
//! @{

struct RPBowBoundsPair;

// One lane collision result
struct RPBowLaneHit {
    nw4r::math::VEC3 normal; // at 0x0
    f32 depth;               // at 0xC
    int type;                // at 0x10
    nw4r::math::VEC3 pos;    // at 0x14
};

// The result of the sphere test against one triangle
struct RPBowWallContact {
    nw4r::math::VEC3 pos;    // at 0x0
    nw4r::math::VEC3 normal; // at 0xC
    f32 depth;               // at 0x18
    u16 attribute;           // at 0x1C
    u8 _1E[0x6];
};

// The part of a pin that these tests read as integers and flags. The shared
// header still types these members as floats.
struct RPBowPinHitState {
    u8 _000[0x264];
    int isHit;            // at 0x264
    u8 flag_0x268;        // at 0x268
    u8 hasBallSound;      // at 0x269
    u8 hasLaneSound;      // at 0x26A
    u8 _26B;
    u32 pinSoundFlags[8]; // at 0x26C
    int mode;             // at 0x28C
    u8 flag_0x290;        // at 0x290
    u8 _291[0x7];
    void* pSound;         // at 0x298
    u8 flag_0x29C;        // at 0x29C
    u8 _29D[0xF];
    int hitFrame;         // at 0x2AC
    int field_0x2B0;      // at 0x2B0

    bool IsJustHit() const {
        if (hitFrame == 0) {
            return false;
        }
        return hitFrame < 20;
    }
};

#define PIN_HIT(pPin) reinterpret_cast<RPBowPinHitState*>(pPin)
#define PIN_BOUNDS(pPin) reinterpret_cast<RPBowBoundsPair*>(pPin)

#define LANE_BALL reinterpret_cast<RPSportsUtlModelRigid*>(pBall)
#define BALL_POS static_cast<EGG::Vector3f&>(LANE_BALL->GetPos())
#define BALL_VEL static_cast<EGG::Vector3f&>(LANE_BALL->GetVec1C())

// The protected members of the ball that these tests use
struct RPBowBallView {
    u8 _00[0x6C];
    f32 radius;         // at 0x6C
    u8 _70[0x70];
    EGG::Vector3f spin; // at 0xE0
};

#define BALL_VIEW reinterpret_cast<RPBowBallView*>(pBall)

bool CheckBallLaneIntersection(f32* pPos, f32 radius);

extern "C" {
void fn_8031617C(void* pSound, int type, f32 strength, f32 pitch);
void fn_803281C4(PhysicsBody* pBody, const nw4r::math::VEC3& rPoint,
                 const nw4r::math::VEC3& rForce, f32 scale, int linear,
                 int angular);
void fn_80328918(RPBowBoundsPair* pBounds, const nw4r::math::VEC3& rPoint);
void fn_8032889C(RPBowBoundsPair* pBounds, const nw4r::math::VEC3& rPoint);
void fn_8032A3C0(PinPhysicsBody* pBody, int idx, nw4r::math::VEC3* pVec1,
                 f32* pValue, nw4r::math::VEC3* pVec2);
bool RPBowLaneIsMinSpeedZone(void* pLane, const nw4r::math::VEC3* pPos,
                 const BowlingPhysicsData* pData);
void fn_80315998(void* pSound, u32 id, int num, f32 strength);
void fn_80315A88(void* pSound, u32 id, int type, f32 strength);
void fn_80315C58(void* pSound, u32 id, int type, f32 strength);
void fn_80315F14(void* pSound, int type, f32 strength);
void fn_80316070(void* pSound, int type, f32 strength);
int fn_80329480(LaneBvhData* pBvhData, RPBowLaneHit* pOut, int maxHits,
                const nw4r::math::VEC3* pPos, f32 radius, f32 width);
int fn_80329354(LaneBvhData* pBvhData, RPBowLaneHit* pOut, int maxHits,
                const nw4r::math::VEC3* pPos, BOOL allowType3,
                BOOL useAltQuery, f32 radius);
BOOL fn_803349E0(RPBowWallContact* pHit, const nw4r::math::VEC3* pPos,
                 const nw4r::math::VEC3* pVertex,
                 const nw4r::math::VEC3* pFace, const nw4r::math::VEC3* pEdge0,
                 const nw4r::math::VEC3* pEdge1,
                 const nw4r::math::VEC3* pEdge2, f32 radius, f32 height);
}

static inline const f32& GetBallRadius(const RPBowBallView* pBall) {
    return pBall->radius;
}

// The original's conversion from VEC3 copies the components one by one. The
// shared Vector3f constructor copies whole words.
struct RPBowVector : public EGG::Vector3f {
    RPBowVector(const nw4r::math::VEC3& rVec)
        : EGG::Vector3f(rVec.x, rVec.y, rVec.z) {}
};

// The original's assignment from VEC3 copies the components one by one
struct RPBowPoint : public nw4r::math::VEC3 {
    RPBowPoint& operator=(const nw4r::math::VEC3& rVec) {
        x = rVec.x;
        y = rVec.y;
        z = rVec.z;
        return *this;
    }
};

static inline PinSubVecs* GetPinVecs(PinPhysicsBody* pPin) {
    return pPin->pinVecs;
}

static inline void SetContactPlane(ThrowPosState_A* pContact,
                                   const nw4r::math::VEC3& rNormal,
                                   f32 depth) {
    pContact->normal.x = rNormal.x;
    pContact->normal.y = rNormal.y;
    pContact->normal.z = rNormal.z;
    pContact->field_18 = depth;
}

static inline nw4r::math::VEC3 GetThrowPos(const ThrowContext* pThrow) {
    return nw4r::math::VEC3(pThrow->ballMtx._03, pThrow->ballMtx._13,
                            pThrow->ballMtx._23);
}

//! @}

#endif
