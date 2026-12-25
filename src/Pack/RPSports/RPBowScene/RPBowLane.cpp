#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>
#include <Pack/RPAudio.h>
#include <cstring>

// NOTE: No official symbols exist for this unit. It holds the lane and many
// small accessors of the lane, pin and ball classes. Names are guesses. Some
// structs here are local views of classes from other headers, for members that
// are protected or have another type there.
//
// MATCH: The unit is built without inlining (see configure.py). Every inline
// function it uses is in the object, right after its first caller. The other
// functions are in reverse address order.

// The damping members of a PhysicsBody
struct RPBowBodyDamping {
    u8 _00[0x58];
    f32 linearDamping; // at 0x58
    u8 _5C[0x90];
    f32 angularDamping;       // at 0xEC
    f32 angularResponseScale; // at 0xF0
    f32 interactionRadius;    // at 0xF4
};

// PinStatus: one bit per pin that stands, 30 pins per word
// MATCH: The constructor calls RPBowLaneSetAllPinBits.
struct RPBowPinBits {
    RPBowPinBits();

    u32 words[4]; // at 0x0
    int count;    // at 0x10
};

// Members of three classes, one of each
struct RPBowMisc {
    u8 _00[0x80];
    int soundRemoteFlag; // at 0x80 (of RPBowSoundObject)
    u8 _84[0x224];
    u8 isPinSettled; // at 0x2A8 (of PinPhysicsBody)
    u8 _2A9[0x7];
    int pinEnlargeSteps;  // at 0x2B0 (of PinPhysicsBody)
    u8 _2B4[0x2F0];
    void* pSoundPlayer; // at 0x5A4 (of a member of RPSndAudioMgr)
};

// One Sound3DManager in an array of them
struct RPBowSound3DManager {
    u8 data[0x28];
};

extern "C" void RPUtlDrawEndStrip();
extern "C" void RPUtlDrawVertex3D(f32 x, f32 y, f32 z);

extern "C" void RPBowLaneCopyMtxFloats(f32* pDst, f32* pSrc);

// RPSportsUtlModelRigidParam
struct RPBowBallParam {
    int unk0;      // at 0x0
    f32 values[7]; // at 0x4
};

// RPSportsUtlModelRigidContact
struct RPBowContactCopy {
    u32 restitution;      // at 0x0 (a float, copied as an integer)
    f32 staticFriction;   // at 0x4
    f32 kineticFriction;  // at 0x8
    EGG::Vector3f normal; // at 0xC
    f32 depth;            // at 0x18
    f32 spinFriction;     // at 0x1C
};

// The layout of RPBowBallSnapshot: the members of the ball below, in the order
// in which they are saved
struct RPBowBallState {
    RPBowBallParam param;  // at 0x0
    u8 mtx[0x30];          // at 0x20
    u8 invMtx[0x30];       // at 0x50
    EGG::Vector3f spin;    // at 0x80
    f32 inertia;           // at 0x8C
    EGG::Vector3f prevPos; // at 0x90
    EGG::Vector3f vecs[6]; // at 0x9C
    f32 scale;             // at 0xE4
};

// The same members where they are in the ball (RPSportsUtlModelRigid)
struct RPBowBallMembers {
    u8 _00[0x10];
    EGG::Vector3f vecs[6]; // at 0x10 (position, velocity, one that is not
                           // identified, and the axes)
    f32 scale;             // at 0x58
    u8 _5C[0x4];
    RPBowBallParam param;  // at 0x60
    u8 mtx[0x30];          // at 0x80
    u8 invMtx[0x30];       // at 0xB0
    EGG::Vector3f spin;    // at 0xE0
    f32 inertia;           // at 0xEC
    EGG::Vector3f prevPos; // at 0xF0
};

// The members of BowlingPhysicsData that RPBowLaneIsMinSpeedZone reads
struct RPBowMinSpeedZone {
    u8 _00[0x10];
    f32 endZ; // at 0x10
    u8 _14[0x38];
    f32 boxMinX; // at 0x4C
    f32 boxMaxX; // at 0x50
    f32 boxMinZ; // at 0x54
    f32 boxMaxZ; // at 0x58
};

extern "C" void RPBowLaneCalcFrame(RPBowLane* pLane, BowlingPhysicsData* pData);
extern "C" void RPBowLaneSetPinLinearDamping(RPBowBodyDamping* p, f32 value);
extern "C" void RPBowLaneSetPinAngularDamping(RPBowBodyDamping* p, f32 value);
extern "C" void RPBowLaneSetPinInteractionRadius(RPBowBodyDamping* p,
                                                 f32 value);
extern "C" void RPBowLaneSetPinAngularResponse(RPBowBodyDamping* p, f32 value);
extern "C" void RPBowLaneSetBallParam(u8* pBall, const RPBowBallParam* pSrc);
extern "C" void RPBowLaneSetFullRack(RPBowLane* pLane);
extern "C" void* RPBowLaneCopyMtx(void* pDst, const void* pSrc);
extern "C" Vec* RPBowLaneGetVecOutPtr(Vec* p);
extern "C" Vec* RPBowLaneGetVecPtr(Vec* p);
extern "C" int* RPBowLaneGetElementPtr(int* pArray, int idx);
extern "C" f32 RPBowLaneGetElement(f32* pArray, int idx);

// A pointer to a 3x4 matrix
typedef f32 (*RPBowMtxPtr)[4];

extern "C" RPBowMtxPtr RPBowLaneGetMtxPtr(RPBowMtxPtr p);

// Multiplies a vector by a matrix (in RPUtility)
extern "C" EGG::Vector3f RPUtlMathLibRotate(const nw4r::math::MTX34* pMtx,
                                            const nw4r::math::VEC3* pVec);

extern "C" void RPBowLaneSetAllPinBits(RPBowPinBits* p, int count);
extern "C" bool RPBowLaneIsPinActive(PinPhysicsBody* pBody);
extern "C" bool RPBowLaneIsPinFallen(PinPhysicsBody* pBody);
extern "C" void fn_80329350(LaneBvhData* pBvh);

// Draws a pin's debug shapes (in RPBowPin.cpp)
extern "C" void RPBowPinDebugDraw(PinPhysicsBody* pBody, bool flag0,
                                  bool flag1, bool flag2);

// Begins a triangle strip (in RPUtility)
extern "C" void RPUtlDrawBeginStrip(u32 color, int arg1, int arg2);

// The lane, as RPBowLaneGetStandingPins and RPBowLaneCountFallenPins read it
struct RPBowPinLane {
    u8 _00[0x4];
    PinPhysicsBody** ppPins; // at 0x4
    u8 _08[0xC];
    int pinCount; // at 0x14
    u8 _18[0x1FE4];
    int switchSteps; // at 0x1FFC (of the throw context)
};

/******************************************************************************
 *
 * Sound object
 *
 ******************************************************************************/

extern "C" f32 gBowSoundLastPinStrength;
extern "C" u8 gBowSoundIsMuted;

// The class between TRPSndObject<4> and RPBowSoundObject. Its vtable is in
// another unit.
template <int N, int M = N>
class TRPSndStopObject : public TRPSndObject<N, M> {
public:
    TRPSndStopObject(nw4r::snd::SoundArchivePlayer& rPlayer,
                     nw4r::snd::Sound3DManager& rManager, u32 remoteFlag)
        : TRPSndObject<N, M>(rPlayer, rManager, remoteFlag) {}
    virtual ~TRPSndStopObject();
};

typedef TRPSndStopObject<4> RPSndStopObject;

/**
 * @brief The sounds of a lane: the ball, and the pins that it hits
 *
 * The functions that play them are in RPBowSound.cpp.
 */
class RPBowSoundObject : public RPSndStopObject {
public:
    RPBowSoundObject();
    virtual ~RPBowSoundObject();

    int stepCount;      // at 0x84
    BOOL isOddStepAlt;  // at 0x88
    BOOL isEvenStepAlt; // at 0x8C
};

// Sets up a pin at its start position (in RPBowPin.cpp)
extern "C" void RPBowPinSetup(PinPhysicsBody* pBody,
                              const nw4r::math::VEC3* pPos, f32 a, f32 b, f32 c,
                              const f32* p0, const f32* p1, const f32* p2,
                              const f32* p3);

extern "C" void RPBowLaneBuildBackSlope();
extern "C" void RPBowPinCreate(PhysicsBody* pBody);

// RPBowDebugRecord::addEvent. The call in ThrowBall passes a
// temporary, so the last parameter has to be a reference there.
extern "C" void
addEvent__16RPBowDebugRecordFUcPQ34nw4r4math4VEC3PQ34nw4r4math4VEC3(
    RPBowDebugRecord* pRecord, u8 flag, nw4r::math::VEC3* pPos,
    const nw4r::math::VEC3& rVel);

extern "C" bool RPBowLaneIsPathLeftOfPins(RPBowLane* pLane,
                                          const nw4r::math::VEC3* pStart,
                                          const nw4r::math::VEC3* pDir,
                                          f32 margin);

// The effect that follows a pin
#define PIN_EFFECT(pLane, i)                                                   \
    static_cast<RPSysEffect*>(                                                 \
        RPBowLaneGetPinEffect((pLane)->pPinManager->pPinBodies[i]))

// One of the three vectors in the throw context
#define THROW_VEC(pLane, member)                                               \
    static_cast<nw4r::math::VEC3&>((pLane)->throwContext.member)

void PollDebugRecordButton(u32* pRecord);

// ThrowContext with the member types that its copy assignment shows. It copies
// the ball's parameters as integers, but they are floats.
struct RPBowThrowCopy {
    int throwState;                  // at 0x0
    nw4r::math::MTX34 ballMtx;       // at 0x4
    nw4r::math::VEC3 velocity;       // at 0x34
    nw4r::math::VEC3 spin;           // at 0x40
    nw4r::math::VEC3 impactVelocity; // at 0x4C
    u8 isOver;                       // at 0x58
    int impactFrames;                // at 0x5C
    RPBowContactCopy contact;        // at 0x60
    u32 ballParamUnk0;               // at 0x80
    int ballMass;                    // at 0x84
    int ballGravity;                 // at 0x88
    int ballRadius;                  // at 0x8C
    int ballParamUnk10;              // at 0x90
    int ballRestSpeed;               // at 0x94
    int ballDrag;                    // at 0x98
    int ballParamUnk1C;              // at 0x9C
    u8 isReplaySaveOff;              // at 0xA0
    f32 speedKmh;                    // at 0xA4
    u8 isSpeedMeasured;              // at 0xA8
    u8 isBackWallSoundPlayed;        // at 0xA9
    u8 isGutterBall;                 // at 0xAA
    u8 isGapSoundPlayed;             // at 0xAB
    u8 isReplayRequested;            // at 0xAC
    int slowImpactFrames;            // at 0xB0
    u8 isDropped;                    // at 0xB4
    int stoppedFrames;               // at 0xB8
    int stopTimer;                   // at 0xBC
    int animationMode;               // at 0xC0
    int frameCount;                  // at 0xC4
    u8 isReplaySaved;                // at 0xC8
    int stepCount;                   // at 0xCC
    u8 isSlowMotion;                 // at 0xD0
    u8 isBesideLane;                 // at 0xD1
    nw4r::math::VEC3 throwVelocity;  // at 0xD4
    f32 pinRadiusRate;               // at 0xE0
    int impactSteps;                 // at 0xE4
    f32 slopeRate;                   // at 0xE8
    f32 ballHitRate;                 // at 0xEC
    f32 ballHitResponse;             // at 0xF0
    f32 slopeBounce;                 // at 0xF4
    u8 isBallReturned;               // at 0xF8
    u8 isPinHit;                     // at 0xF9
    u8 isGutterSoundPlayed;          // at 0xFA
    u8 isEnding;                     // at 0xFB
    int nextEffect;                  // at 0xFC
    u8 isBackWallHit;                // at 0x100
    int switchSteps;                 // at 0x104
};

// PinPhysicsBody with the member types that its copy assignment shows
struct RPBowPinCopy : public PhysicsBody {
    nw4r::math::VEC3 startPos; // at 0xFC
    nw4r::math::MTX34 restMtx; // at 0x108
    nw4r::math::MTX34 invMtx;  // at 0x138
    f32 height;                // at 0x168
    f32 centerHeight;          // at 0x16C
    PinSphere pinVecs[8];      // at 0x170
    u8 isFallen;               // at 0x250
    u8 isActive;               // at 0x251
    int pOutlineRadii;         // at 0x254
    int pSphereRadii;          // at 0x258
    int pWideSphereRadii;      // at 0x25C
    int pSphereSpacings;       // at 0x260
    int hasLeftBoards;         // at 0x264
    u8 byte268;                // at 0x268
    u8 hasBallSound;           // at 0x269
    u8 hasLaneSound;           // at 0x26A
    f32 pinSoundFlags[4];      // at 0x26C
    f32 fallenMaxMove;         // at 0x27C
    f32 fallenMaxSpin;         // at 0x280
    f32 standingMaxMove;       // at 0x284
    f32 standingMaxSpin;       // at 0x288
    int mode;                  // at 0x28C
    u8 hasHitPitFloor;         // at 0x290
    f32 spinLimit;             // at 0x294
    int pSound;                // at 0x298
    u8 hasHitSlope;            // at 0x29C
    int pEffect;               // at 0x2A0
    int settleFrames;          // at 0x2A4
    u8 isSettled;              // at 0x2A8
    int offBoardsSteps;        // at 0x2AC
    int enlargeSteps;          // at 0x2B0
};

// The sound object's virtual functions by slot. RPSndObject.h puts
// set3DPosition one slot lower than the original call does.
struct RPBowSoundBase {
    u8 _00[0x78];
};

struct RPBowSoundView : public RPBowSoundBase {
    virtual void VF_0x8();
    virtual void VF_0xC();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void VF_0x24();
    virtual void VF_0x28();
    virtual void VF_0x2C();
    virtual void VF_0x30();
    virtual void VF_0x34();
    virtual void VF_0x38();
    virtual void VF_0x3C();
    virtual void VF_0x40();
    virtual void VF_0x44();
    virtual void SetPosition(const nw4r::math::VEC3& rPos); // at 0x48
};

extern "C" {
// These are in RPBowRigid.cpp and RPBowPin.cpp

// Applies the changes of the step
void RPBowRigidApplyDeltas(PinPhysicsBody* pBody);
// Tests whether the pin has settled
void RPBowPinCheckSettled(PinPhysicsBody* pBody);
// Moves the sound of the pin
void RPBowPinMoveSound(PinPhysicsBody* pBody);
// Starts a step
void RPBowPinStep(PinPhysicsBody* pBody, f32 rate);
}

// What the player does to the rolling ball: the members of RPBowLane from
// pushOffset to newSpinStep
struct RPBowThrowInput {
    nw4r::math::VEC3 offset; // at 0x0
    nw4r::math::VEC3 push;   // at 0xC
    int pushStep;            // at 0x18
    int flipStep;            // at 0x1C
    nw4r::math::VEC3 spin;   // at 0x20
    int spinStep;            // at 0x2C
};

/******************************************************************************
 *
 * Inline functions
 *
 ******************************************************************************/

extern "C" inline u8* RPBowLaneGetBallParam(u8* pBall) {
    return pBall + 0x60;
}

extern "C" inline void RPBowLaneSetPinInvMtx(u8* pBody,
                                             const nw4r::math::MTX34& rSrc) {
    *reinterpret_cast<nw4r::math::MTX34*>(pBody + 0x138) = rSrc;
}

extern "C" inline u8* RPBowLaneGetPinPos(u8* pBody) {
    return pBody + 0x4;
}

/**
 * @brief Gets the ball's spin around its own axes
 */
extern "C" inline u8* RPBowLaneGetLocalSpin(u8* pBall) {
    return pBall + 0xE0;
}

/**
 * @brief Sets the ball's spin around its own axes
 */
extern "C" inline void RPBowLaneSetLocalSpin(u8* pBall,
                                             const EGG::Vector3f& rSpin) {
    *reinterpret_cast<EGG::Vector3f*>(pBall + 0xE0) = rSpin;
}

/**
 * @brief Copies the ball's parameters one by one
 */
extern "C" inline void RPBowLaneCopyBallParam(RPBowBallParam* pDst,
                                              const RPBowBallParam* pSrc) {
    pDst->unk0 = pSrc->unk0;
    pDst->values[0] = pSrc->values[0];
    pDst->values[1] = pSrc->values[1];
    pDst->values[2] = pSrc->values[2];
    pDst->values[3] = pSrc->values[3];
    pDst->values[4] = pSrc->values[4];
    pDst->values[5] = pSrc->values[5];
    pDst->values[6] = pSrc->values[6];
}

extern "C" inline void RPBowLaneSetBallParam(u8* pBall,
                                             const RPBowBallParam* pSrc) {
    RPBowLaneCopyBallParam(reinterpret_cast<RPBowBallParam*>(pBall + 0x60),
                           pSrc);
}

/**
 * @brief Saves the ball for a replay frame
 */
extern "C" inline void RPBowLaneSaveBall(RPBowBallMembers* pBall,
                                         RPBowBallState* pOut) {
    RPBowLaneCopyBallParam(&pOut->param, &pBall->param);
    RPBowLaneCopyMtx(pOut->mtx, pBall->mtx);
    RPBowLaneCopyMtx(pOut->invMtx, pBall->invMtx);
    pOut->spin = pBall->spin;
    pOut->inertia = pBall->inertia;
    pOut->prevPos = pBall->prevPos;
    pOut->vecs[0] = pBall->vecs[0];
    pOut->vecs[1] = pBall->vecs[1];
    pOut->vecs[2] = pBall->vecs[2];
    pOut->vecs[3] = pBall->vecs[3];
    pOut->vecs[4] = pBall->vecs[4];
    pOut->vecs[5] = pBall->vecs[5];
    pOut->scale = pBall->scale;
}

/**
 * @brief Restores the ball of a replay frame
 */
extern "C" inline void RPBowLaneRestoreBall(RPBowBallMembers* pBall,
                                            const RPBowBallState* pIn) {
    RPBowLaneCopyBallParam(&pBall->param, &pIn->param);
    RPBowLaneCopyMtx(pBall->mtx, pIn->mtx);
    RPBowLaneCopyMtx(pBall->invMtx, pIn->invMtx);
    pBall->spin = pIn->spin;
    pBall->inertia = pIn->inertia;
    pBall->prevPos = pIn->prevPos;
    pBall->vecs[0] = pIn->vecs[0];
    pBall->vecs[1] = pIn->vecs[1];
    pBall->vecs[2] = pIn->vecs[2];
    pBall->vecs[3] = pIn->vecs[3];
    pBall->vecs[4] = pIn->vecs[4];
    pBall->vecs[5] = pIn->vecs[5];
    pBall->scale = pIn->scale;
}

extern "C" inline void RPBowLaneDrawVertex(f32 x, f32 y, f32 z) {
    RPUtlDrawVertex3D(x, y, z);
}

extern "C" inline void RPBowLaneEndDraw() {
    RPUtlDrawEndStrip();
}

extern "C" inline void* RPBowLaneGetSoundPlayer(RPBowMisc* p) {
    return p->pSoundPlayer;
}

extern "C" inline RPBowSound3DManager*
RPBowLaneGetSound3DManager(RPBowSound3DManager* pManagers, int idx) {
    return &pManagers[idx];
}

/**
 * @brief Copies values from the tuning into the collision mesh data
 */
extern "C" inline void RPBowLaneSetMeshTuning(LaneBvhData* pBvh, f32 tuning10,
                                              f32 tuning20, f32 tuning24,
                                              f32 tuning28, f32 tuning2C,
                                              f32 backWallMinHeight) {
    pBvh->tuning10 = tuning10;
    pBvh->tuning20 = tuning20;
    pBvh->tuning24 = tuning24;
    pBvh->tuning28 = tuning28;
    pBvh->tuning2C = tuning2C;
    pBvh->backWallMinHeight = backWallMinHeight;
}

extern "C" inline bool RPBowLaneIsPinBitSet(const RPBowPinBits* pBits,
                                            int idx) {
    return pBits->words[idx / 30] & (1 << (idx % 30));
}

extern "C" inline void RPBowLaneCopyPinBits(RPBowPinBits* pDst,
                                            const RPBowPinBits* pSrc) {
    pDst->words[0] = pSrc->words[0];
    pDst->words[1] = pSrc->words[1];
    pDst->words[2] = pSrc->words[2];
    pDst->words[3] = pSrc->words[3];
    pDst->count = pSrc->count;
}

extern "C" inline void RPBowLaneSetSoundRemoteFlag(RPBowMisc* pSound,
                                                   int value) {
    pSound->soundRemoteFlag = value;
}

extern "C" inline int RPBowLaneGetPinEnlargeSteps(RPBowMisc* pBody) {
    return pBody->pinEnlargeSteps;
}

extern "C" inline void* RPBowLaneCopyMtx(void* pDst, const void* pSrc) {
    RPBowLaneCopyMtxFloats(static_cast<f32*>(pDst), (f32*)pSrc);
    return pDst;
}

/**
 * @brief Writes the normalized source into the destination
 */
extern "C" inline Vec* RPBowLaneNormalize(Vec* pDst, Vec* pSrc) {
    PSVECNormalize(RPBowLaneGetVecPtr(pSrc), RPBowLaneGetVecOutPtr(pDst));
    return pDst;
}

extern "C" inline RPBowMtxPtr RPBowLaneSetIdentity(RPBowMtxPtr p) {
    PSMTXIdentity(RPBowLaneGetMtxPtr(p));
    return p;
}

/**
 * @brief Gets the ball's spin in world space
 */
extern "C" inline EGG::Vector3f RPBowLaneGetWorldSpin(u8* pBall) {
    return RPUtlMathLibRotate(
        reinterpret_cast<const nw4r::math::MTX34*>(pBall + 0x80),
        reinterpret_cast<const nw4r::math::VEC3*>(pBall + 0xE0));
}

extern "C" inline f32 RPBowLaneGetLength(Vec* p) {
    return PSVECMag(RPBowLaneGetVecPtr(p));
}

extern "C" inline f32 RPBowLaneAbs(f32 x) {
    return fabsf(x);
}

/**
 * @brief Copies the twelve floats of a matrix one by one
 */
extern "C" inline void RPBowLaneCopyMtxFloats(f32* pDst, f32* pSrc) {
    for (int i = 0; i < 12; i++) {
        *reinterpret_cast<f32*>(
            RPBowLaneGetElementPtr(reinterpret_cast<int*>(pDst), i)) =
            RPBowLaneGetElement(pSrc, i);
    }
}

extern "C" inline int* RPBowLaneGetElementPtr(int* pArray, int idx) {
    return &pArray[idx];
}

extern "C" inline f32 RPBowLaneGetElement(f32* pArray, int idx) {
    return pArray[idx];
}

/**
 * @brief Puts the pin setter back into its first state
 */
extern "C" inline void RPBowLaneResetPinsetter(RPBowPinsetter* p) {
    p->mNextStage = 0;
    p->mStage = 0;
    p->mFrame = 0.0f;
}

extern "C" inline void RPBowLaneSetPinFallen(PinPhysicsBody* pBody,
                                             bool value) {
    pBody->isFallen = value;
}

/**
 * @brief Gets the pin's pose of the step before
 */
extern "C" inline nw4r::math::MTX34*
RPBowLaneGetPinRestMtx(PinPhysicsBody* pBody) {
    return &pBody->restMtx;
}

extern "C" inline RPBowMtxPtr RPBowLaneGetMtxPtr(RPBowMtxPtr p) {
    return p;
}

extern "C" inline void RPBowLaneSetPinActive(PinPhysicsBody* pBody,
                                             bool value) {
    pBody->isActive = value;
}

/**
 * @brief Tests whether the pin has hit the floor behind the lane
 */
extern "C" inline int RPBowLaneHasPinHitPitFloor(PinPhysicsBody* pBody) {
    return pBody->hasHitPitFloor;
}

/**
 * @brief Tests whether the pin has hit the slope behind the pins
 */
extern "C" inline int RPBowLaneHasPinHitSlope(PinPhysicsBody* pBody) {
    return pBody->hasHitSlope;
}

/**
 * @brief Sets how much a pin may move and still count as at rest
 *
 * Each pair is a limit for the movement and one for the turning.
 */
extern "C" inline void RPBowLaneSetPinSettleLimits(PinPhysicsBody* pBody,
                                                   f32 fallenMaxMove,
                                                   f32 fallenMaxSpin,
                                                   f32 standingMaxMove,
                                                   f32 standingMaxSpin) {
    pBody->fallenMaxMove = fallenMaxMove;
    pBody->fallenMaxSpin = fallenMaxSpin;
    pBody->standingMaxMove = standingMaxMove;
    pBody->standingMaxSpin = standingMaxSpin;
}

extern "C" inline int RPBowLaneIsPinSettled(RPBowMisc* pBody) {
    return pBody->isPinSettled;
}

extern "C" inline void* RPBowLaneGetPinEffect(PinPhysicsBody* pBody) {
    return pBody->pEffect;
}

extern "C" inline void RPBowLaneSetPinBit(RPBowPinBits* pBits, int idx) {
    pBits->words[idx / 30] |= 1 << (idx % 30);
}

inline RPBowPinBits::RPBowPinBits() {
    RPBowLaneSetAllPinBits(this, 10);
}

extern "C" inline void RPBowLaneSetAllPinBits(RPBowPinBits* p, int count) {
    p->count = count;
    p->words[3] = -1;
    p->words[2] = -1;
    p->words[1] = -1;
    p->words[0] = -1;
}

extern "C" inline void RPBowLaneClearPinBits(RPBowPinBits* p) {
    p->words[3] = 0;
    p->words[2] = 0;
    p->words[1] = 0;
    p->words[0] = 0;
}

extern "C" inline void RPBowLaneSetPinBitCount(RPBowPinBits* p, int count) {
    p->count = count;
}

/**
 * @brief Resets the lane's pins to a full rack of ten
 */
extern "C" inline void RPBowLaneSetFullRack(RPBowLane* pLane) {
    RPBowPinBits status;
    pLane->SetPins(reinterpret_cast<PinStatus*>(&status));
}

extern "C" inline bool RPBowLaneIsPinFallen(PinPhysicsBody* pBody) {
    return pBody->isFallen;
}

extern "C" inline bool RPBowLaneIsPinActive(PinPhysicsBody* pBody) {
    return pBody->isActive;
}

/**
 * @brief Gets the pin's place in the rack
 */
extern "C" inline nw4r::math::VEC3*
RPBowLaneGetPinStartPos(PinPhysicsBody* pBody) {
    return &pBody->startPos;
}

extern "C" inline void RPBowLaneSetPinLinearDamping(RPBowBodyDamping* p,
                                                    f32 value) {
    p->linearDamping = value;
}

extern "C" inline void RPBowLaneSetPinAngularDamping(RPBowBodyDamping* p,
                                                     f32 value) {
    p->angularDamping = value;
}

extern "C" inline void RPBowLaneSetPinInteractionRadius(RPBowBodyDamping* p,
                                                        f32 value) {
    p->interactionRadius = value;
}

extern "C" inline void RPBowLaneSetPinAngularResponse(RPBowBodyDamping* p,
                                                      f32 value) {
    p->angularResponseScale = value;
}

extern "C" inline Vec* RPBowLaneGetVecPtr(Vec* p) {
    return p;
}

extern "C" inline Vec* RPBowLaneGetVecOutPtr(Vec* p) {
    return p;
}

inline RPBowSoundObject::RPBowSoundObject()
    : RPSndStopObject(
          *static_cast<nw4r::snd::SoundArchivePlayer*>(
              RPBowLaneGetSoundPlayer(reinterpret_cast<RPBowMisc*>(
                  reinterpret_cast<u8*>(RPSndAudioMgr::GetInstance()) +
                  0xF8))),
          *reinterpret_cast<nw4r::snd::Sound3DManager*>(
              RPBowLaneGetSound3DManager(
                  reinterpret_cast<RPBowSound3DManager*>(
                      reinterpret_cast<u8*>(RPSndAudioMgr::GetInstance()) +
                      0x6B8),
                  0)),
          0xF) {
    stepCount = 0;
    isOddStepAlt = FALSE;
    isEvenStepAlt = FALSE;
    gBowSoundLastPinStrength = 0.0f;
    gBowSoundIsMuted = 0;
}

/**
 * @brief Sets the ball's spin from a vector in world space
 */
extern "C" inline void RPBowLaneSetWorldSpin(u8* pBall,
                                             const EGG::Vector3f& rSpin) {
    EGG::Vector3f local = RPUtlMathLibRotate(
        reinterpret_cast<const nw4r::math::MTX34*>(pBall + 0xB0), &rSpin);
    *reinterpret_cast<EGG::Vector3f*>(pBall + 0xE0) = local;
}

/**
 * @brief Adds an entry with one vector to the debug record of the throw
 */
extern "C" inline void RPBowLaneRecordPoint(RPBowDebugRecord* pRecord, u8 flag,
                                            nw4r::math::VEC3* pVec) {
    nw4r::math::VEC3 zero(0.0f, 0.0f, 0.0f);
    pRecord->addEvent(flag, pVec, &zero);
}

/**
 * @brief Gets a body's pose as a matrix
 */
extern "C" inline nw4r::math::MTX34
RPBowLaneGetPinPose(const PhysicsBody* pBody) {
    return nw4r::math::MTX34(
        pBody->state.basisX.x, pBody->state.basisY.x, pBody->state.basisZ.x,
        pBody->state.position.x, pBody->state.basisX.y, pBody->state.basisY.y,
        pBody->state.basisZ.y, pBody->state.position.y, pBody->state.basisX.z,
        pBody->state.basisY.z, pBody->state.basisZ.z, pBody->state.position.z);
}

extern "C" inline void RPBowLaneInvertMtx(nw4r::math::MTX34* pOut,
                                          const nw4r::math::MTX34* pIn) {
    PSMTXInverse(*pIn, RPBowLaneGetMtxPtr(pOut->m));
}

/******************************************************************************
 *
 * Global data
 *
 ******************************************************************************/

BowlingPhysicsData gBowlingPhysicsData;

// The slope behind the pins: an upper and a lower part, two triangles each
RPBowWallTriangle gBackSlopes[4];

// The state of the work buffer. The second member is a guess: nothing reads it,
// but the object takes 8 bytes.
struct RPBowPhysicsBuffer {
    u32* pNext; // at 0x0
    int unk4;   // at 0x4
};

// Work buffer for the pins of the lanes, and its state
u32 gPhysicsBuffer[0x12000 / 4];
RPBowPhysicsBuffer gPhysicsBufferState;

f32 gPinSplitMinSpeed;  // smallest speed that counts when the push between two
                        // pins is split
f32 gPinStandMoveLimit; // a pin that moved less than this may still stand
f32 gUnusedTuning0;     // SetDefaultTuning writes these two. Nothing reads them
f32 gUnusedTuning1;

/******************************************************************************
 *
 * Lane
 *
 ******************************************************************************/

/**
 * @brief Gets the height of a standing pin's center above the lane
 */
f32 RPBowLane::GetPinCenterHeight() {
    return gBowlingPhysicsData.pinCenterHeight;
}

/**
 * @brief Frees everything in the work buffer of the pins
 */
extern "C" void RPBowLaneResetBuffer() {
    gPhysicsBufferState.pNext = gPhysicsBuffer;
}

/**
 * @brief Takes a block from the work buffer of the pins
 * @details The size becomes the next larger multiple of 32 bytes. Nothing
 * checks for the end of the buffer.
 */
extern "C" u32* RPBowLaneAllocBuffer(int size) {
    u32* pBlock = gPhysicsBufferState.pNext;
    gPhysicsBufferState.pNext = pBlock + ((size / 32 + 1) * 32) / 4;
    return pBlock;
}

/**
 * @brief Builds the lane's pins, ball, effects and sound object
 *
 * @param type Lane type (EType)
 * @param num Number of pins
 * @param xOffset X position of the lane's middle, 0 for the player's lane
 * @param pSetter Pin setter of this lane
 */
void RPBowLane::Init(int type, int num, f32 xOffset,
                     RPBowPinsetter* pSetter) {
    laneXOffset = xOffset;
    laneType = type;
    showEffects = false;
    if (type == EType_Standard && RPBowLaneAbs(xOffset) < 0.01f) {
        showEffects = true;
    }
    if (type == EType_SpinControl) {
        showEffects = true;
    }

    ThrowContext* pThrow = &throwContext;
    BowlingPhysicsData* pData = &gBowlingPhysicsData;
    hasPinEffects = false;
    std::memset(pThrow, 0, sizeof(ThrowContext));
    pBall = NULL;
    pLaneBvhData = NULL;
    pinCount = 0;
    SetDefaultTuning();

    pinCount = num;
    pPinManager = reinterpret_cast<PinManager*>(
        RPBowLaneAllocBuffer(num * sizeof(PinPhysicsBody*)));
    for (int i = 0; i < pinCount; i++) {
        pPinManager->pPinBodies[i] =
            new (RPBowLaneAllocBuffer(sizeof(PinPhysicsBody))) PinPhysicsBody;
        RPBowPinCreate(pPinManager->pPinBodies[i]);
        pPinManager->pPinBodies[i]->Init(10.0f, 0.5f, 1.0f, 0.0f);
    }

    for (int i = 0; i < EFFECT_NUM; i++) {
        effects[i] = new RPSysEffect("Bow_pin_hit", 0, 0);
    }

    isSideLane = !(RPBowLaneAbs(xOffset) < 0.01f);
    if (!isSideLane) {
        for (int i = 0; i < pinCount; i++) {
            pinSnapshots[i] = new PinPhysicsBody[REPLAY_FRAME_NUM];
        }
    }

    ballHistory = new RPBowDebugRecord;
    ballHistory->allocate(0);
    pLaneBvhData = new LaneBvhData;
    SetupPinRack();

    pBall = new RPSportsUtlModelRigid(
        *reinterpret_cast<RPSportsUtlModelRigidParam*>(&pThrow->ballParamUnk0));
    RPBowLaneSetFullRack(this);

    pSoundObject = new RPBowSoundObject;
    replaySlot = 0;
    pPinSetter = pSetter;
    pSetter->SetPos(xOffset, -pData->headPinDistance);
    RPBowLaneBuildBackSlope();
    pUnused = NULL;
    replaySaveZ = -9999.0f;
    remoteFlag = 0;
}

/**
 * @brief Resets the throw, the replay, the pin setter and the pins
 */
void RPBowLane::Reset() {
    pushStep = -1;
    spinFlipStep = -1;
    newSpinStep = -1;
    std::memset(&throwContext, 0, sizeof(ThrowContext));
    replaySlot = 0;
    replayCount = 0;
    ResetPinSetter(0);
    RPBowLaneSetFullRack(this);
}

/**
 * @brief Puts the pins into their rack
 *
 * The rack has rows of 1, 2, 3 and 4 pins, counted from the player's side.
 */
void RPBowLane::SetupPinRack() {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    for (int i = 0; i < pinCount; i++) {
        f32 z = -pData->headPinDistance;
        nw4r::math::VEC3 pos;
        f32 dx = pData->pinSpacingX;
        f32 dz = -pData->pinSpacingZ;
        f32 left = 0.5f * -dx;

        if (i == 0) {
            pos = nw4r::math::VEC3(laneXOffset, 0.0f, z);
        } else if (i <= 2) {
            pos = nw4r::math::VEC3(laneXOffset + (dx * (i - 1) + left), 0.0f,
                                   z + dz);
        } else if (i <= 5) {
            pos = nw4r::math::VEC3(laneXOffset + (2.0f * left + dx * (i - 3)),
                                   0.0f, 2.0f * dz + z);
        } else if (i <= 9) {
            pos = nw4r::math::VEC3(laneXOffset + (3.0f * left + dx * (i - 6)),
                                   0.0f, 3.0f * dz + z);
        }

        RPBowPinSetup(pPinManager->pPinBodies[i], &pos, pData->pinHeight,
                      pData->pinCenterHeight, pData->pinSpinLimit,
                      &pData->sphereRadius0, &pData->sphereSpacing0,
                      &pData->outlineRadius0, &pData->wideSphereRadius0);
    }

    RPBowLaneSetMeshTuning(pLaneBvhData, pData->laneEndZ, pData->field_20,
                           pData->field_24, pData->field_28, pData->field_2C,
                           pData->backWallMinHeight);
}

/**
 * @brief Puts up the pins that stand in a pin status, and clears the throw
 */
void RPBowLane::SetPins(PinStatus* pStatus) {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;
    SetupPinRack();

    for (int i = 0; i < pinCount; i++) {
        if (RPBowLaneIsPinBitSet(reinterpret_cast<RPBowPinBits*>(pStatus),
                                 i)) {
            RPBowLaneSetPinActive(pPinManager->pPinBodies[i], true);
        } else {
            RPBowLaneSetPinActive(pPinManager->pPinBodies[i], false);
        }

        pPinManager->pPinBodies[i]->Reset();
        RPBowLaneSetPinSettleLimits(pPinManager->pPinBodies[i],
                                    pData->restMaxMove, pData->restMaxSpin,
                                    pData->restMaxMove, pData->restMaxSpin);
    }

    std::memset(&throwContext, 0, sizeof(ThrowContext));
    RPBowLaneSetIdentity(throwContext.ballMtx.m);
    RPBowLaneCopyPinBits(reinterpret_cast<RPBowPinBits*>(&pinStatus),
                         reinterpret_cast<RPBowPinBits*>(pStatus));

    if (hasPinEffects) {
        for (int i = 0; i < pinCount; i++) {
            PIN_EFFECT(this, i)->forceKill();
        }
        hasPinEffects = false;
    }

    for (int i = 0; i < EFFECT_NUM; i++) {
        effects[i]->forceKill();
    }
}

/**
 * @brief Plays the effect of a hit between the ball and a pin
 *
 * It takes the next one of the lane's effects, so a new hit can cut off an old
 * one.
 */
extern "C" void RPBowLanePlayPinHitEffect(RPBowLane* pLane,
                                          const nw4r::math::VEC3* pPos) {
    pLane->effects[pLane->throwContext.nextEffect]->forceKill();
    pLane->effects[pLane->throwContext.nextEffect]->create();
    pLane->effects[pLane->throwContext.nextEffect]->setPos(*pPos);
    pLane->effects[pLane->throwContext.nextEffect]->update();

    if (++pLane->throwContext.nextEffect >= RPBowLane::EFFECT_NUM) {
        pLane->throwContext.nextEffect = 0;
    }
}

/**
 * @brief Updates the pin setter, then runs one frame of the lane
 */
void RPBowLane::Update() {
    if (UpdatePinSetter()) {
        RPBowLaneCalcFrame(this, &gBowlingPhysicsData);
    }
}

/**
 * @brief Runs one frame of the lane: the player's input, the physics steps, and
 * the tests for the end of the throw
 *
 * A frame has 4 physics steps, or 2 on a side lane and while the pins are
 * enlarged. In slow motion it has 1.
 */
extern "C" void RPBowLaneCalcFrame(RPBowLane* pLane,
                                   BowlingPhysicsData* pData) {
    bool isBackWallActive;
    RPBowThrowCopy* pThrow =
        reinterpret_cast<RPBowThrowCopy*>(&pLane->throwContext);

    if (pLane->pSoundObject != NULL) {
        RPBowLaneSetSoundRemoteFlag(
            static_cast<RPBowMisc*>(pLane->pSoundObject), pLane->remoteFlag);
    }

    pLane->ApplyTuning();

    // Pick the number of steps
    bool isMain = false;
    int stepNum = 4;
    int type = pLane->laneType;
    if (pLane->isSideLane && type != RPBowLane::EType_SpinControl) {
        stepNum = 2;
    } else {
        isMain = true;
    }
    if (RPBowLaneGetPinEnlargeSteps(reinterpret_cast<RPBowMisc*>(
            pLane->pPinManager->pPinBodies[0]))) {
        stepNum = 2;
    }

    for (int step = 0; step < stepNum; step++) {
        // Apply the input that belongs to this step
        if (pLane->pBall != NULL) {
            RPBowThrowInput* pInput =
                reinterpret_cast<RPBowThrowInput*>(&pLane->pushOffset);

            if (pThrow->stepCount == pInput->pushStep) {
                // The rates 0 and 1 let the push change the spin only
                nw4r::math::VEC3 point =
                    static_cast<EGG::Vector3f&>(pLane->pBall->GetPos()) +
                    EGG::Vector3f(
                        pInput->offset *
                        reinterpret_cast<RPSportsUtlModelRigidParam*>(
                            RPBowLaneGetBallParam(
                                reinterpret_cast<u8*>(pLane->pBall)))
                            ->radius);
                nw4r::math::VEC3 push = pInput->push * 0.25f;
                pLane->pBall->ApplyContact(EGG::Vector3f(point),
                                           EGG::Vector3f(push), 0.0f, 1.0f,
                                           0.0f);
                pLane->ballHistory->addEvent(1, &point, &push);
            }

            if (pThrow->stepCount == pInput->flipStep) {
                nw4r::math::VEC3 spin(
                    RPBowLaneGetWorldSpin(reinterpret_cast<u8*>(pLane->pBall))
                        .x,
                    -RPBowLaneGetWorldSpin(reinterpret_cast<u8*>(pLane->pBall))
                         .y,
                    -RPBowLaneGetWorldSpin(reinterpret_cast<u8*>(pLane->pBall))
                         .z);
                RPBowLaneSetWorldSpin(reinterpret_cast<u8*>(pLane->pBall),
                                      EGG::Vector3f(spin));
                RPBowLaneRecordPoint(pLane->ballHistory, 2, &spin);
            }

            if (pThrow->stepCount == pInput->spinStep) {
                RPBowLaneSetLocalSpin(reinterpret_cast<u8*>(pLane->pBall),
                                      EGG::Vector3f(pInput->spin));
                RPBowLaneRecordPoint(pLane->ballHistory, 3, &pInput->spin);
            }
        }

        // Move the ball. A dropped ball has more drag.
        if (pThrow->throwState == ThrowContext::EState_Rolling ||
            pThrow->throwState == ThrowContext::EState_Impact) {
            pLane->ballHistory->recordState(
                reinterpret_cast<BallPhysicsState*>(pLane->pBall));

            f32 drag = reinterpret_cast<f32&>(pThrow->ballDrag);
            reinterpret_cast<f32&>(pThrow->ballDrag) =
                pThrow->isDropped ? 0.002f : drag;
            RPBowLaneSetBallParam(
                reinterpret_cast<u8*>(pLane->pBall),
                reinterpret_cast<RPBowBallParam*>(&pThrow->ballParamUnk0));
            pLane->pBall->Step();
            reinterpret_cast<f32&>(pThrow->ballDrag) = drag;
        }

        // The replay and the slow motion, once per frame
        if (step == 0) {
            if (!pThrow->isReplaySaveOff &&
                pThrow->throwState == ThrowContext::EState_Rolling && isMain &&
                pLane->GetBallPos().z <= 0.0f &&
                (!(pLane->replaySaveZ > -100.0f) || !pThrow->isReplaySaved)) {
                // Save a replay frame
                pThrow->isReplaySaved = true;
                pLane->replayCount++;
                RPBowLaneSaveBall(
                    reinterpret_cast<RPBowBallMembers*>(pLane->pBall),
                    reinterpret_cast<RPBowBallState*>(
                        &pLane->ballSnapshots[pLane->replaySlot]));
                reinterpret_cast<RPBowThrowCopy&>(
                    pLane->throwSnapshots[pLane->replaySlot]) =
                    reinterpret_cast<RPBowThrowCopy&>(pLane->throwContext);
                for (int i = 0; i < pLane->pinCount; i++) {
                    reinterpret_cast<RPBowPinCopy&>(
                        pLane->pinSnapshots[i][pLane->replaySlot]) =
                        reinterpret_cast<RPBowPinCopy&>(
                            *pLane->pPinManager->pPinBodies[i]);
                }
                pLane->SaveReplayExtra();
                if (++pLane->replaySlot == RPBowLane::REPLAY_FRAME_NUM) {
                    pLane->replaySlot = 0;
                }
            }

            if (pThrow->isReplayRequested && isMain) {
                // Start at the oldest saved frame, or at the only one
                int slot = pLane->replaySlot;
                bool isMissing = false;
                if (pLane->replaySaveZ > -100.0f) {
                    if (--slot < 0) {
                        slot = 14;
                    }
                    if (pLane->replayCount < 1) {
                        isMissing = true;
                    }
                } else if (pLane->replayCount < 16) {
                    isMissing = true;
                }

                if (isMissing) {
                    pThrow->isReplayRequested = false;
                } else {
                    // Go back to the saved frame
                    pLane->SetPins(&pLane->pinStatus);
                    RPBowLaneRestoreBall(
                        reinterpret_cast<RPBowBallMembers*>(pLane->pBall),
                        reinterpret_cast<RPBowBallState*>(
                            &pLane->ballSnapshots[slot]));
                    *pThrow = reinterpret_cast<RPBowThrowCopy&>(
                        pLane->throwSnapshots[slot]);
                    for (int i = 0; i < pLane->pinCount; i++) {
                        reinterpret_cast<RPBowPinCopy&>(
                            *pLane->pPinManager->pPinBodies[i]) =
                            reinterpret_cast<RPBowPinCopy&>(
                                pLane->pinSnapshots[i][slot]);
                    }
                    pThrow->throwState = ThrowContext::EState_Rolling;
                    pThrow->isReplaySaveOff = true;
                    pThrow->isReplayRequested = false;
                    pLane->setterAnimation.sequenceFrameCount = 0;
                    RPBowLaneResetPinsetter(pLane->pPinSetter);
                    pLane->RestoreReplayExtra();
                }
            }

            if (pThrow->throwState == ThrowContext::EState_Impact &&
                pThrow->impactFrames < pThrow->slowImpactFrames) {
                stepNum = 1;
            }
            if (pThrow->isSlowMotion) {
                stepNum = 1;
            }
        }

        isBackWallActive =
            pLane->setterAnimation.sweeperDistance > 0.0f ? false : true;

        // Move the pins and find out which ones have fallen
        for (int i = 0; i < pLane->pinCount; i++) {
            RPBowPinStep(pLane->pPinManager->pPinBodies[i],
                         pThrow->pinRadiusRate);
            RPBowLaneSetPinFallen(
                pLane->pPinManager->pPinBodies[i],
                pLane->IsPinFallen(
                    pLane->pPinManager->pPinBodies[i], pData,
                    RPBowLaneGetPinPose(pLane->pPinManager->pPinBodies[i])));
        }

        // Collide each pin with everything but the other pins
        for (int i = 0; i < pLane->pinCount; i++) {
            if (RPBowLaneIsPinActive(pLane->pPinManager->pPinBodies[i])) {
                nw4r::math::MTX34 pose =
                    RPBowLaneGetPinPose(pLane->pPinManager->pPinBodies[i]);
                nw4r::math::MTX34 rest =
                    *RPBowLaneGetPinRestMtx(pLane->pPinManager->pPinBodies[i]);
                nw4r::math::MTX34 inv;
                RPBowLaneInvertMtx(&inv, &pose);
                RPBowLaneSetPinInvMtx(reinterpret_cast<u8*>(
                                          pLane->pPinManager->pPinBodies[i]),
                                      inv);

                pLane->MovePin(pLane->pPinManager->pPinBodies[i], pData);
                pLane->CollidePinWithSweeper(pLane->pPinManager->pPinBodies[i],
                                             &pose);

                // Drop the pin once it is far behind the lane
                if (reinterpret_cast<nw4r::math::VEC3*>(
                        RPBowLaneGetPinPos(reinterpret_cast<u8*>(
                            pLane->pPinManager->pPinBodies[i])))
                        ->z < pData->pinRemoveZ) {
                    RPBowLaneSetPinActive(pLane->pPinManager->pPinBodies[i],
                                          false);
                }

                if (pThrow->throwState == ThrowContext::EState_Impact) {
                    pLane->CollidePinWithLane(
                        pLane->pPinManager->pPinBodies[i], pData,
                        reinterpret_cast<ThrowContext*>(pThrow), &pose, &rest,
                        &inv, isBackWallActive);
                }
                pLane->CollidePinWithFloor(
                    pLane->pPinManager->pPinBodies[i], pData,
                    reinterpret_cast<ThrowContext*>(pThrow), &pose, &rest,
                    &inv);

                if (pThrow->throwState == ThrowContext::EState_Rolling ||
                    pThrow->throwState == ThrowContext::EState_Impact) {
                    if (!RPBowLaneHasPinHitPitFloor(
                            pLane->pPinManager->pPinBodies[i]) &&
                        !RPBowLaneHasPinHitSlope(
                            pLane->pPinManager->pPinBodies[i])) {
                        pLane->CollidePinWithBall(
                            pLane->pPinManager->pPinBodies[i], pData,
                            reinterpret_cast<ThrowContext*>(pThrow), &pose,
                            &rest, &inv, pData->spinPushRate);
                    } else {
                        pLane->CollidePitPinWithBall(
                            pLane->pPinManager->pPinBodies[i], pData,
                            reinterpret_cast<ThrowContext*>(pThrow), &pose,
                            &rest, &inv);
                    }
                }
            }
        }

        if (pThrow->throwState == ThrowContext::EState_Impact) {
            pLane->CollidePins(pData, reinterpret_cast<ThrowContext*>(pThrow));
        }

        // Collide the ball with the lane
        if (pThrow->throwState == ThrowContext::EState_Rolling ||
            pThrow->throwState == ThrowContext::EState_Impact) {
            pLane->CollideBall(pData, reinterpret_cast<ThrowContext*>(pThrow),
                               isBackWallActive);
            pLane->UpdateBallState();
            if (pThrow->throwState == ThrowContext::EState_Rolling) {
                pThrow->isBesideLane = false;
                if (pLane->pBall->GetPos().x - pLane->laneXOffset <
                        -pData->besideLaneX ||
                    pLane->pBall->GetPos().x - pLane->laneXOffset >
                        1.0f + pData->besideLaneX) {
                    pThrow->isBesideLane = true;
                }
            }
        }

        // Apply what the collisions did to the pins
        for (int i = 0; i < pLane->pinCount; i++) {
            RPBowRigidApplyDeltas(pLane->pPinManager->pPinBodies[i]);
        }

        // The wider pins last only for the first steps after the impact
        if (pThrow->throwState == ThrowContext::EState_Impact) {
            if (++pThrow->impactSteps >
                reinterpret_cast<int&>(pData->widePinFrames) * 4) {
                pThrow->pinRadiusRate = 0.0f;
            }
        }
        if (pThrow->throwState == ThrowContext::EState_Rolling) {
            pThrow->stepCount++;
        }
    }

    // A ball that misses every pin starts the impact at the end of the pins
    if (pThrow->throwState == ThrowContext::EState_Rolling &&
        pLane->GetBallPos().z < pData->laneEndZ) {
        pThrow->throwState = ThrowContext::EState_Impact;
        pThrow->impactVelocity = pLane->pBall->GetVelocity();
    }

    // End the throw when no pin moves or none stands. It takes more than 60
    // frames, and the ball must have stopped or left the lane.
    if (pThrow->throwState == ThrowContext::EState_Impact) {
        int movingNum = 0;
        int standingNum = 0;
        pThrow->impactFrames++;
        f32 end = pLane->laneType == RPBowLane::EType_PowerThrows
                      ? -250.0f
                      : pData->laneEndZ;

        if (pThrow->impactFrames > 60 &&
            (RPBowLaneGetLength(reinterpret_cast<Vec*>(
                 &pLane->pBall->GetVelocity())) < 0.1f ||
             pLane->GetBallPos().z < end) &&
            pLane->GetBallPos().z < -10.0f) {
            // Fallen pins may move more and more and still count as settled
            f32 maxMove = pData->restMoveGrowth * (pThrow->impactFrames - 60) +
                          pData->restMaxMove;
            f32 maxSpin = pData->restSpinGrowth * (pThrow->impactFrames - 60) +
                          pData->restMaxSpin;

            for (int i = 0; i < pLane->pinCount; i++) {
                if (RPBowLaneIsPinActive(pLane->pPinManager->pPinBodies[i])) {
                    RPBowLaneSetPinSettleLimits(
                        pLane->pPinManager->pPinBodies[i], maxMove, maxSpin,
                        pData->restMaxMove, pData->restMaxSpin);
                    RPBowPinCheckSettled(pLane->pPinManager->pPinBodies[i]);
                    if (!RPBowLaneIsPinSettled(reinterpret_cast<RPBowMisc*>(
                            pLane->pPinManager->pPinBodies[i]))) {
                        movingNum++;
                    }
                    if (!RPBowLaneIsPinFallen(
                            pLane->pPinManager->pPinBodies[i])) {
                        standingNum++;
                    }
                }
            }

            // After the hidden switch of Power Throws, only the time counts
            bool isTimeUp = false;
            if (pThrow->switchSteps != 0) {
                if (pThrow->switchSteps < pLane->GetSwitchWaitSteps()) {
                    isTimeUp = false;
                    movingNum = 9999;
                    standingNum = 9999;
                } else {
                    isTimeUp = true;
                }
            }

            if (movingNum == 0 || standingNum == 0 || isTimeUp) {
                pThrow->isOver = true;
                pLane->StartPinSetter(standingNum == 0);
            }
        }
    }

    // End a throw that takes too long
    if (pLane->laneType == RPBowLane::EType_PowerThrows) {
        if (pThrow->throwState == ThrowContext::EState_Rolling ||
            pThrow->throwState == ThrowContext::EState_Impact) {
            pThrow->frameCount++;
        }
        if (pThrow->throwState == ThrowContext::EState_Rolling &&
            pThrow->frameCount > 900) {
            pThrow->isOver = true;
        }
        if (pThrow->throwState == ThrowContext::EState_Impact &&
            pThrow->frameCount > 2400) {
            pThrow->isOver = true;
        }
    } else {
        if (pThrow->impactFrames > 480 && !pThrow->isOver) {
            pThrow->isOver = true;
            pLane->StartPinSetter(false);
        }
        if (pThrow->throwState == ThrowContext::EState_Rolling ||
            pThrow->throwState == ThrowContext::EState_Impact) {
            pThrow->frameCount++;
        }
        if (pThrow->throwState == ThrowContext::EState_Rolling &&
            pThrow->frameCount > 900) {
            pThrow->isOver = true;
        }
        if (pThrow->throwState == ThrowContext::EState_Impact &&
            pThrow->frameCount > 900) {
            pThrow->isOver = true;
        }
    }

    // End the throw when the ball stops on the lane
    if (pThrow->throwState == ThrowContext::EState_Rolling &&
        pLane->GetBallPos().z < -10.0f) {
        if (pThrow->velocity.z >= -0.05f) {
            if (++pThrow->stoppedFrames == 5) {
                pThrow->stopTimer = 1;
            }
        } else {
            pThrow->stoppedFrames = 0;
        }
    }
    if (pThrow->stopTimer != 0) {
        if (++pThrow->stopTimer == 60) {
            pThrow->isOver = true;
        }
    }

    // The ball rolled back to the player, or never left
    if (pThrow->throwState == ThrowContext::EState_Rolling &&
        pThrow->frameCount > 120 &&
        pLane->GetBallPos().z > pData->freeBoxMaxZ) {
        pThrow->isBallReturned = true;
        pThrow->isDropped = true;
        if (pLane->laneType == RPBowLane::EType_PowerThrows) {
            pThrow->isOver = true;
        }
    }

    // Move the sounds to the pins and to the ball
    for (int i = 0; i < pLane->pinCount; i++) {
        if (RPBowLaneIsPinActive(pLane->pPinManager->pPinBodies[i])) {
            RPBowPinMoveSound(pLane->pPinManager->pPinBodies[i]);
        }
    }

    static_cast<RPBowSoundView*>(pLane->pSoundObject)
        ->SetPosition(pLane->GetBallPos());

    // The pins' effects. They show during the impact and get darker and more
    // transparent toward the end of the lane.
    if (pLane->showEffects) {
        if (!pLane->hasPinEffects) {
            for (int i = 0; i < pLane->pinCount; i++) {
                PIN_EFFECT(pLane, i)->create();
            }
            pLane->hasPinEffects = true;
        }

        if (pThrow->throwState == ThrowContext::EState_Impact) {
            for (int i = 0; i < pLane->pinCount; i++) {
                if (RPBowLaneIsPinActive(pLane->pPinManager->pPinBodies[i])) {
                    nw4r::math::MTX34 mtx =
                        RPBowLaneGetPinPose(pLane->pPinManager->pPinBodies[i]);
                    f32 dist = -mtx._23;

                    f32 color;
                    if (dist <= pData->effectColorNear) {
                        color = pData->effectColorStart;
                    } else if (dist >= pData->effectColorFar) {
                        color = pData->effectColorEnd;
                    } else {
                        color =
                            (pData->effectColorEnd - pData->effectColorStart) *
                                ((dist - pData->effectColorNear) /
                                 (pData->effectColorFar -
                                  pData->effectColorNear)) +
                            pData->effectColorStart;
                    }

                    f32 alpha;
                    if (dist <= pData->effectAlphaNear) {
                        alpha = pData->effectAlphaStart;
                    } else if (dist >= pData->effectAlphaFar) {
                        alpha = pData->effectAlphaEnd;
                    } else {
                        alpha =
                            (pData->effectAlphaEnd - pData->effectAlphaStart) *
                                ((dist - pData->effectAlphaNear) /
                                 (pData->effectAlphaFar -
                                  pData->effectAlphaNear)) +
                            pData->effectAlphaStart;
                    }

                    // The effect sits at the foot of the pin
                    int c = static_cast<int>(255.0f * color);
                    int a = static_cast<int>(255.0f * alpha);
                    mtx._03 -= mtx._01 * pData->pinCenterHeight;
                    mtx._13 -= mtx._11 * pData->pinCenterHeight;
                    mtx._23 -= mtx._21 * pData->pinCenterHeight;

                    PIN_EFFECT(pLane, i)->setColor(c, c, c, a);
                    PIN_EFFECT(pLane, i)->setMtx(mtx);
                    PIN_EFFECT(pLane, i)->setDisableCalc(false);
                    PIN_EFFECT(pLane, i)->setDisableDraw(false);
                    PIN_EFFECT(pLane, i)->update();
                } else {
                    PIN_EFFECT(pLane, i)->setDisableCalc(true);
                    PIN_EFFECT(pLane, i)->setDisableDraw(true);
                    PIN_EFFECT(pLane, i)->update();
                }
            }
        } else {
            for (int i = 0; i < pLane->pinCount; i++) {
                PIN_EFFECT(pLane, i)->setDisableCalc(true);
                PIN_EFFECT(pLane, i)->setDisableDraw(true);
                PIN_EFFECT(pLane, i)->update();
            }
        }
    }

    PollDebugRecordButton(reinterpret_cast<u32*>(pLane->ballHistory));
}

/**
 * @brief Copies the ball's motion into the throw, and measures its speed once
 */
void RPBowLane::UpdateBallState() {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    THROW_VEC(this, velocity) = pBall->GetVelocity();
    THROW_VEC(this, spin) = *reinterpret_cast<nw4r::math::VEC3*>(
        RPBowLaneGetLocalSpin(reinterpret_cast<u8*>(pBall)));
    throwContext.ballMtx = nw4r::math::MTX34(
        static_cast<f32>(pBall->GetAxisX().x),
        static_cast<f32>(pBall->GetAxisY().x),
        static_cast<f32>(pBall->GetAxisZ().x),
        static_cast<f32>(pBall->GetPos().x),
        static_cast<f32>(pBall->GetAxisX().y),
        static_cast<f32>(pBall->GetAxisY().y),
        static_cast<f32>(pBall->GetAxisZ().y),
        static_cast<f32>(pBall->GetPos().y),
        static_cast<f32>(pBall->GetAxisX().z),
        static_cast<f32>(pBall->GetAxisY().z),
        static_cast<f32>(pBall->GetAxisZ().z),
        static_cast<f32>(pBall->GetPos().z));

    if (!throwContext.isSpeedMeasured &&
        pBall->GetPos().z < pData->speedMeasureZ) {
        throwContext.isSpeedMeasured = true;

        // From units per step to km/h: 4.16665 ms per step (240 steps per
        // second) and 10000 units of 10 cm per km
        throwContext.speedKmh = RPBowLaneGetLength(
            reinterpret_cast<Vec*>(&THROW_VEC(this, velocity)));
        throwContext.speedKmh /= 4.16665f;
        throwContext.speedKmh *= 1000.0f;
        throwContext.speedKmh *= 3600.0f;
        throwContext.speedKmh /= 10000.0f;
    }
}

/**
 * @brief Draws the debug shapes that are switched on in the tuning
 *
 * These are the pins, the friction of the lane and the slope behind the pins.
 */
void RPBowLane::DebugDraw() {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    fn_80329350(pLaneBvhData);

    for (int i = 0; i < pinCount; i++) {
        if (RPBowLaneIsPinActive(pPinManager->pPinBodies[i])) {
            RPBowPinDebugDraw(pPinManager->pPinBodies[i],
                              pData->drawPinSpheres != 0,
                              pData->drawPinOutlines != 0,
                              pData->drawPinMarkers != 0);
        }
    }

    fn_803345F0();
    DebugDrawFriction(pData);

    if (pData->drawBackSlope) {
        f32 halfWidth = 10.0f * pData->laneWidth;

        RPUtlDrawBeginStrip(0xFF50FF50, 4, 1);
        RPBowLaneDrawVertex(-halfWidth, 10.0f, pData->slopeZ0);
        RPBowLaneDrawVertex(halfWidth, 10.0f, pData->slopeZ0);
        RPBowLaneDrawVertex(-halfWidth, pData->slopeY1, pData->slopeZ1);
        RPBowLaneDrawVertex(halfWidth, pData->slopeY1, pData->slopeZ1);
        RPBowLaneEndDraw();

        RPUtlDrawBeginStrip(0xFF50C050, 4, 1);
        RPBowLaneDrawVertex(-halfWidth, pData->slopeY1, pData->slopeZ1);
        RPBowLaneDrawVertex(halfWidth, pData->slopeY1, pData->slopeZ1);
        RPBowLaneDrawVertex(-halfWidth, pData->slopeY2, pData->slopeZ2);
        RPBowLaneDrawVertex(halfWidth, pData->slopeY2, pData->slopeZ2);
        RPBowLaneEndDraw();
    }
}

/**
 * @brief Throws the ball from where throwContext holds it
 *
 * The throw is a push from behind through the ball's center, so the ball does
 * not spin yet.
 *
 * @param pVel Direction and strength. A quarter of it, divided by the ball's
 * mass, becomes the velocity per step
 * @param isDropped Whether the ball is dropped or thrown backward
 */
void RPBowLane::ThrowBall(nw4r::math::VEC3* pVel, u8 isDropped) {
    ballHistory->reset();

    pBall->SetPos(EGG::Vector3f(GetBallPos()));
    pBall->SetAxisX(EGG::Vector3f(GetBallAxisX()));
    pBall->SetAxisY(EGG::Vector3f(GetBallAxisY()));
    pBall->SetAxisZ(EGG::Vector3f(GetBallAxisZ()));
    pBall->SetVelocity(EGG::Vector3f(nw4r::math::VEC3(0.0f, 0.0f, 0.0f)));
    RPBowLaneSetLocalSpin(reinterpret_cast<u8*>(pBall),
                          EGG::Vector3f(nw4r::math::VEC3(0.0f, 0.0f, 0.0f)));
    pBall->UpdateMtx();

    nw4r::math::VEC3 point =
        GetBallPos() + -*pVel * gBowlingPhysicsData.ballRadius * 0.25f;
    pBall->ApplyContact(EGG::Vector3f(point), EGG::Vector3f(*pVel * 0.25f),
                        1.0f, 0.0f, 0.0f);

    addEvent__16RPBowDebugRecordFUcPQ34nw4r4math4VEC3PQ34nw4r4math4VEC3(
        ballHistory, 0, &point, *pVel * 0.25f);

    throwContext.throwState = ThrowContext::EState_Rolling;
    throwContext.isDropped = isDropped;
    pushStep = -1;
    spinFlipStep = -1;
    newSpinStep = -1;
    throwContext.throwVelocity = *pVel;
    UpdateBallState();
    replaySlot = 0;
    replayCount = 0;
}

/**
 * @brief Starts the impact: called when the ball hits the first pin
 *
 * Compares the ball's direction with the direction of the throw. The more the
 * ball has curved, the harder it hits: the pins get wider for a moment, turn
 * more from the hit and bounce more off the slope behind them.
 */
extern "C" void RPBowLaneStartImpact(RPBowLane* pLane) {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    pLane->throwContext.throwState = ThrowContext::EState_Impact;
    THROW_VEC(pLane, impactVelocity) =
        pLane->pBall->GetVelocity();

    nw4r::math::VEC3 start(pLane->throwContext.throwVelocity.x, 0.0f,
                           pLane->throwContext.throwVelocity.z);
    nw4r::math::VEC3 now(THROW_VEC(pLane, impactVelocity).x, 0.0f,
                         THROW_VEC(pLane, impactVelocity).z);
    RPBowLaneNormalize(reinterpret_cast<Vec*>(&start),
                       reinterpret_cast<Vec*>(&start));
    RPBowLaneNormalize(reinterpret_cast<Vec*>(&now),
                       reinterpret_cast<Vec*>(&now));
    f32 dot = nw4r::math::VEC3Dot(&start, &now);

    // Each rate goes from 1 for a curved ball to 0 for a straight one, between
    // two limits of its own
    f32 radiusRate = 1.0f - (dot - pData->widePinDotMin) /
                       (pData->widePinDotMax - pData->widePinDotMin);
    if (radiusRate > 1.0f) {
        radiusRate = 1.0f;
    }
    if (radiusRate < 0.0f) {
        radiusRate = 0.0f;
    }

    f32 ballHitRate = 1.0f - (dot - pData->ballHitDotMin) /
                       (pData->ballHitDotMax - pData->ballHitDotMin);
    if (ballHitRate > 1.0f) {
        ballHitRate = 1.0f;
    }
    if (ballHitRate < 0.0f) {
        ballHitRate = 0.0f;
    }

    f32 slopeRate = 1.0f - (dot - pData->slopeDotMin) /
                       (pData->slopeDotMax - pData->slopeDotMin);
    if (slopeRate > 1.0f) {
        slopeRate = 1.0f;
    }
    if (slopeRate < 0.0f) {
        slopeRate = 0.0f;
    }

    bool isFullRack = true;
    for (int i = 0; i < pLane->pinCount; i++) {
        if (!RPBowLaneIsPinActive(pLane->pPinManager->pPinBodies[i])) {
            isFullRack = false;
            break;
        }
    }

    // Without a full rack the slope always bounces the most
    if (pData->curveHitsHarder) {
        pLane->throwContext.pinRadiusRate = radiusRate;
        pLane->throwContext.slopeRate = isFullRack ? slopeRate : 1.0f;
        pLane->throwContext.ballHitRate = ballHitRate;
    } else {
        pLane->throwContext.pinRadiusRate = 0.0f;
        pLane->throwContext.slopeRate = 0.0f;
        pLane->throwContext.ballHitRate = 0.0f;
    }

    pLane->throwContext.ballHitResponse =
        pLane->throwContext.ballHitRate *
            (pData->curveBallHitTurn - pData->ballHitTurn) +
        pData->ballHitTurn;
    pLane->throwContext.slopeBounce =
        pLane->throwContext.slopeRate *
            (pData->curveSlopeBounce - pData->slopeBounce) +
        pData->slopeBounce;
}

/**
 * @brief Pushes the ball in the next step. This changes only its spin
 *
 * @param pOffset Point of the push from the ball's center, in ball radii
 * @param pForce Push. RPBowLaneCalcFrame applies a quarter of it
 */
void RPBowLane::QueueBallPush(const nw4r::math::VEC3* pOffset,
                              const nw4r::math::VEC3* pForce) {
    pushOffset = *pOffset;
    pushForce = *pForce;
    pushStep = throwContext.stepCount;
}

/**
 * @brief Replaces the ball's spin in the next step
 *
 * @param pSpin New spin around the ball's own axes
 */
void RPBowLane::QueueBallSpin(const nw4r::math::VEC3* pSpin) {
    newSpin = *pSpin;
    newSpinStep = throwContext.stepCount;
}

int RPBowLane::IsThrowOver() {
    return throwContext.isOver;
}

/**
 * @brief Gets a pin status with the pins that are still standing
 *
 * After the hidden switch of Power Throws was hit, no pin counts.
 *
 * MATCH: Callers declare it as returning a PinStatus. RPBowPinBits is this
 * unit's view of that struct.
 */
RPBowPinBits RPBowLaneGetStandingPins(RPBowLane* pLane) {
    RPBowPinBits status;
    RPBowPinLane* pPins = reinterpret_cast<RPBowPinLane*>(pLane);

    RPBowLaneClearPinBits(&status);
    RPBowLaneSetPinBitCount(&status, pPins->pinCount);

    switch (pPins->switchSteps) {
    case 0:
        for (int i = 0; i < pPins->pinCount; i++) {
            if (RPBowLaneIsPinActive(pPins->ppPins[i]) &&
                !RPBowLaneIsPinFallen(pPins->ppPins[i])) {
                RPBowLaneSetPinBit(&status, i);
            }
        }
        break;
    }
    return status;
}

/**
 * @brief Counts the pins that have fallen and are not removed yet
 */
extern "C" int RPBowLaneCountFallenPins(RPBowPinLane* pLane) {
    int num = 0;
    for (int i = 0; i < pLane->pinCount; i++) {
        if (RPBowLaneIsPinActive(pLane->ppPins[i]) &&
            RPBowLaneIsPinFallen(pLane->ppPins[i])) {
            num++;
        }
    }

    return num;
}

extern "C" bool RPBowLaneIsPathLeftOfPoint(void* /* pThis */,
                                           const nw4r::math::VEC3* pStart,
                                           const nw4r::math::VEC3* pDir,
                                           const nw4r::math::VEC3& rPoint,
                                           f32 margin);

/**
 * @brief Tests whether the ball's path goes left of the front pins
 *
 * Only the row with the pins closest to the player counts. It is searched from
 * left to right for the target. A pin is the target if the path goes left of
 * the middle of the gap to the next pin. If none is, the target is the last
 * pin, or the middle between the last two pins if they are neighbors.
 *
 * @param pStart A point on the path
 * @param pDir Direction of the path
 * @param margin Distance that the path may go past the target to the right
 */
extern "C" bool RPBowLaneIsPathLeftOfPins(RPBowLane* pLane,
                                          const nw4r::math::VEC3* pStart,
                                          const nw4r::math::VEC3* pDir,
                                          f32 margin) {
    nw4r::math::VEC3 target;
    f32 maxZ = -9999.0f;

    // Find the front row
    for (int i = 0; i < pLane->pinCount; i++) {
        if (RPBowLaneIsPinActive(pLane->pPinManager->pPinBodies[i]) &&
            maxZ < RPBowLaneGetPinStartPos(pLane->pPinManager->pPinBodies[i])
                       ->z) {
            maxZ =
                RPBowLaneGetPinStartPos(pLane->pPinManager->pPinBodies[i])->z;
        }
    }

    // Go through the row from left to right
    for (int i = 0; i < pLane->pinCount; i++) {
        if (RPBowLaneIsPinActive(pLane->pPinManager->pPinBodies[i]) &&
            maxZ == RPBowLaneGetPinStartPos(pLane->pPinManager->pPinBodies[i])
                        ->z) {
            // Find the next pin of the row, and how many there are
            int next = -1;
            for (int j = i + 1; j < pLane->pinCount; j++) {
                if (RPBowLaneIsPinActive(pLane->pPinManager->pPinBodies[j]) &&
                    maxZ == RPBowLaneGetPinStartPos(
                                pLane->pPinManager->pPinBodies[j])
                                ->z) {
                    next = j;
                    break;
                }
            }

            int num = 0;
            for (int j = i + 1; j < pLane->pinCount; j++) {
                if (RPBowLaneIsPinActive(pLane->pPinManager->pPinBodies[j]) &&
                    maxZ == RPBowLaneGetPinStartPos(
                                pLane->pPinManager->pPinBodies[j])
                                ->z) {
                    num++;
                }
            }

            // Pick the target
            bool isPair = num == 1 && next == i + 1;
            if (isPair) {
                target = (*RPBowLaneGetPinStartPos(
                              pLane->pPinManager->pPinBodies[i]) +
                          *RPBowLaneGetPinStartPos(
                              pLane->pPinManager->pPinBodies[next])) *
                         0.5f;
                break;
            }

            if (next == -1) {
                target = *RPBowLaneGetPinStartPos(
                    pLane->pPinManager->pPinBodies[i]);
                break;
            }

            if (RPBowLaneIsPathLeftOfPoint(
                    pLane, pStart, pDir,
                    (*RPBowLaneGetPinStartPos(
                         pLane->pPinManager->pPinBodies[i]) +
                     *RPBowLaneGetPinStartPos(
                         pLane->pPinManager->pPinBodies[next])) *
                        0.5f,
                    -margin)) {
                target = *RPBowLaneGetPinStartPos(
                    pLane->pPinManager->pPinBodies[i]);
                break;
            }
        }
    }

    return RPBowLaneIsPathLeftOfPoint(pLane, pStart, pDir, target, margin);
}

/**
 * @brief Tests whether a path goes left of a point
 *
 * @param pStart A point on the path
 * @param pDir Direction of the path
 * @param rPoint The point
 * @param margin Distance that the path may go past the point to the right
 */
extern "C" bool RPBowLaneIsPathLeftOfPoint(void* /* pThis */,
                                           const nw4r::math::VEC3* pStart,
                                           const nw4r::math::VEC3* pDir,
                                           const nw4r::math::VEC3& rPoint,
                                           f32 margin) {
    f32 x = (rPoint.z - pStart->z) * (pDir->x / pDir->z);
    x += pStart->x;
    return x < rPoint.x + margin;
}

/**
 * @brief Sets the physics tuning of all lanes to its defaults
 *
 * Lengths are in units of 10 cm, and speeds are per step.
 */
void RPBowLane::SetDefaultTuning() {
    std::memset(&gBowlingPhysicsData, 0, sizeof(BowlingPhysicsData));

    // The ball
    gBowlingPhysicsData.ballMass = 4.0f;
    gBowlingPhysicsData.ballGravity = 0.004f;
    gBowlingPhysicsData.ballRestSpeed = 0.0001f;
    gBowlingPhysicsData.ballDrag = 0.0f;
    gBowlingPhysicsData.ballBounce = 0.3f;
    gBowlingPhysicsData.ballMinSpeed = 0.1f;
    gBowlingPhysicsData.ballSpinFriction = 0.0f;
    gBowlingPhysicsData.field_12C = 0.8f;
    gBowlingPhysicsData.ballBackWallBounce = 0.1f;

    // The pins, and the radius of the ball
    gBowlingPhysicsData.pinGravity = -0.0055f;
    gBowlingPhysicsData.lanePushByDepth = 0.1f;
    gBowlingPhysicsData.lanePushBySpeed = 0.6f;
    gBowlingPhysicsData.pinPushByDepth = 0.05f;
    gBowlingPhysicsData.pinPushBySpeed = 0.5f;
    gBowlingPhysicsData.pinLinearDamping = 0.995f;
    gBowlingPhysicsData.pinAngularDamping = 0.99f;
    gBowlingPhysicsData.pinAngularResponse = 0.2f;
    gBowlingPhysicsData.ballHitSpinRate = 1.5f;
    gBowlingPhysicsData.field_88 = 0.0f;
    gBowlingPhysicsData.pinSpinLimit = 0.15f;
    gBowlingPhysicsData.ballRadius = 1.075f;
    gBowlingPhysicsData.pinHeight = 3.9f;
    gBowlingPhysicsData.pinCenterHeight = 1.53f;
    gBowlingPhysicsData.pinInteractionRadius = 3.0f;

    // The pin spacing and the sizes and positions of the lane
    gBowlingPhysicsData.pinSpacingX = 3.05f;
    gBowlingPhysicsData.pinSpacingZ = 2.642f;
    gBowlingPhysicsData.laneEndZ = -192.0f;
    gBowlingPhysicsData.returnWallZ = -193.0f;
    gBowlingPhysicsData.laneWidth = 10.66f;
    gBowlingPhysicsData.headPinDistance = 182.88f;
    gBowlingPhysicsData.playerZ = 20.0f;
    gBowlingPhysicsData.field_20 = 1.2f;
    gBowlingPhysicsData.field_24 = 1.0f;
    gBowlingPhysicsData.field_28 = -208.6f;
    gBowlingPhysicsData.field_2C = -200.0f;
    gBowlingPhysicsData.speedMeasureZ = -120.0f;
    gBowlingPhysicsData.backWallMinHeight = 0.1f;
    gBowlingPhysicsData.pinMeshThickness = 0.3f;
    gBowlingPhysicsData.ballMeshThickness = 0.6f;
    gBowlingPhysicsData.pinRemoveZ = -210.0f;
    gBowlingPhysicsData.besideLaneX = 8.5f;
    gBowlingPhysicsData.sideLanePinMaxX = 7.6f;
    gBowlingPhysicsData.freeBoxMinX = 6.0f;
    gBowlingPhysicsData.freeBoxMaxX = 11.0f;
    gBowlingPhysicsData.freeBoxMinZ = -1.0f;
    gBowlingPhysicsData.freeBoxMaxZ = 3.5f;

    // The radii of a pin's outline, from its foot to its head
    gBowlingPhysicsData.outlineRadius0 = 0.3f;
    gBowlingPhysicsData.outlineRadius1 = 0.45f;
    gBowlingPhysicsData.outlineRadius2 = 0.55f;
    gBowlingPhysicsData.outlineRadius3 = 0.62f;
    gBowlingPhysicsData.outlineRadius4 = 0.53f;
    gBowlingPhysicsData.outlineRadius5 = 0.5f;
    gBowlingPhysicsData.outlineRadius6 = 0.3f;
    gBowlingPhysicsData.outlineRadius7 = 0.32f;
    gBowlingPhysicsData.outlineRadius8 = 0.35f;
    gBowlingPhysicsData.outlineRadius9 = 0.3f;
    gBowlingPhysicsData.outlineRadius10 = 0.0f;

    // The radii of a pin's eight collision spheres, from its foot to its head
    gBowlingPhysicsData.sphereRadius0 = 0.35f;
    gBowlingPhysicsData.sphereRadius1 = 0.62f;
    gBowlingPhysicsData.sphereRadius2 = 0.65f;
    gBowlingPhysicsData.sphereRadius3 = 0.55f;
    gBowlingPhysicsData.sphereRadius4 = 0.35f;
    gBowlingPhysicsData.sphereRadius5 = 0.33f;
    gBowlingPhysicsData.sphereRadius6 = 0.37f;
    gBowlingPhysicsData.sphereRadius7 = 0.4f;

    // The distances between these spheres
    gBowlingPhysicsData.sphereSpacing0 = 0.4f;
    gBowlingPhysicsData.sphereSpacing1 = 0.42f;
    gBowlingPhysicsData.sphereSpacing2 = 0.45f;
    gBowlingPhysicsData.sphereSpacing3 = 0.45f;
    gBowlingPhysicsData.sphereSpacing4 = 0.42f;
    gBowlingPhysicsData.sphereSpacing5 = 0.42f;
    gBowlingPhysicsData.sphereSpacing6 = 0.4f;
    gBowlingPhysicsData.sphereSpacing7 = 0.4f;

    // How much a hit of each sphere on the boards turns the pin
    gBowlingPhysicsData.sphereTurn0 = 1.0f;
    gBowlingPhysicsData.sphereTurn1 = 1.0f;
    gBowlingPhysicsData.sphereTurn2 = 1.0f;
    gBowlingPhysicsData.sphereTurn3 = 1.0f;
    gBowlingPhysicsData.sphereTurn4 = 1.0f;
    gBowlingPhysicsData.sphereTurn5 = 1.0f;
    gBowlingPhysicsData.sphereTurn6 = 1.0f;
    gBowlingPhysicsData.sphereTurn7 = 1.0f;

    // How the pins react to the floor, the lane, the ball and each other
    gBowlingPhysicsData.floorTurn = 0.3f;
    gBowlingPhysicsData.floorPush = 0.002f;
    gBowlingPhysicsData.floorPushBySpeed = 1.2f;
    gBowlingPhysicsData.floorFriction = 0.1f;
    gBowlingPhysicsData.floorFrictionTurn = 1.2f;
    gBowlingPhysicsData.wallBounce = 0.8f;
    gBowlingPhysicsData.backWallBounce = 0.0f;
    gBowlingPhysicsData.slopeBounce = 0.5f;
    gBowlingPhysicsData.pitFloorBounce = 0.3f;
    gBowlingPhysicsData.boardsBounce = 1.0f;
    gBowlingPhysicsData.pitFriction = 0.4f;
    gBowlingPhysicsData.meshFriction = 0.4f;
    gBowlingPhysicsData.meshFrictionTurn = 1.0f;
    gBowlingPhysicsData.boardsTurn = 0.3f;
    gBowlingPhysicsData.wallTurn = 0.3f;
    gBowlingPhysicsData.slopeTurn = 0.1f;
    gBowlingPhysicsData.ballHitTurn = 0.35f;
    gBowlingPhysicsData.pinHitRate = 1.9f;
    gBowlingPhysicsData.ballHitRate = 1.1f;
    gBowlingPhysicsData.spinPushRate = 0.00015f;
    gBowlingPhysicsData.pitPinPushByDepth = 0.01f;
    gBowlingPhysicsData.pinHitRateBehind = 0.8f;
    gBowlingPhysicsData.ballHitRateBehind = 0.8f;
    gBowlingPhysicsData.pinBounce = 1.3f;
    gBowlingPhysicsData.pinHitTurn = 0.5f;
    gBowlingPhysicsData.field_C8 = 0.5f;
    gBowlingPhysicsData.field_F4 = 0.5f;
    gBowlingPhysicsData.field_CC = 0.6f;
    gBowlingPhysicsData.overlapFixRate = 1.0f;

    // The limits for a pin at rest, and how much they grow per frame
    gBowlingPhysicsData.restMaxMove = 0.001f;
    gBowlingPhysicsData.restMoveGrowth =
        gBowlingPhysicsData.restMaxMove / 120.0f;
    gBowlingPhysicsData.restMaxSpin = 0.07f;
    gBowlingPhysicsData.restSpinGrowth =
        gBowlingPhysicsData.restMaxSpin / 120.0f;

    // The speeds that set the volume of the sounds, and switches for sounds
    gBowlingPhysicsData.ballFallMinSpeed = 0.014722f;
    gBowlingPhysicsData.ballFallMaxSpeed = 0.27f;
    gBowlingPhysicsData.ballPinMinSpeed = 0.01f;
    gBowlingPhysicsData.ballPinMaxSpeed = 0.3f;
    gBowlingPhysicsData.pinPinMinSpeed = 0.01f;
    gBowlingPhysicsData.pinPinMaxSpeed = 0.1f;
    gBowlingPhysicsData.pinLaneMinSpeed = 0.01f;
    gBowlingPhysicsData.pinLaneMaxSpeed = 0.1f;
    gBowlingPhysicsData.backWallMinSpeed = 0.01f;
    gBowlingPhysicsData.backWallMaxSpeed = 0.3f;
    gBowlingPhysicsData.rollMaxSpeed = 0.6f;
    gBowlingPhysicsData.playBallPinSound = 1;
    gBowlingPhysicsData.playPinPinSound = 1;
    gBowlingPhysicsData.playPinLaneSound = 1;
    gBowlingPhysicsData.field_247 = 1;
    reinterpret_cast<int&>(gBowlingPhysicsData.field_240) = 60;

    // The friction of the lane: ten static and ten kinetic values, from the
    // player to the pins (see GetFriction)
    // MATCH: The first five are cleared, then set again below.
    gBowlingPhysicsData.friction[0] = 0.0f;
    gBowlingPhysicsData.friction[10] = 0.0f;
    gBowlingPhysicsData.friction[1] = 0.0f;
    gBowlingPhysicsData.friction[11] = 0.0f;
    gBowlingPhysicsData.friction[2] = 0.0f;
    gBowlingPhysicsData.friction[12] = 0.0f;
    gBowlingPhysicsData.friction[3] = 0.0f;
    gBowlingPhysicsData.friction[13] = 0.0f;
    gBowlingPhysicsData.friction[4] = 0.0f;
    gBowlingPhysicsData.friction[14] = 0.0f;
    gBowlingPhysicsData.friction[5] = 0.02f;
    gBowlingPhysicsData.friction[15] = 0.02f;
    gBowlingPhysicsData.friction[6] = 0.03f;
    gBowlingPhysicsData.friction[16] = 0.03f;
    gBowlingPhysicsData.friction[7] = 0.03f;
    gBowlingPhysicsData.friction[17] = 0.03f;
    gBowlingPhysicsData.friction[8] = 0.01f;
    gBowlingPhysicsData.friction[18] = 0.01f;
    gBowlingPhysicsData.friction[9] = 0.01f;
    gBowlingPhysicsData.friction[19] = 0.01f;
    gBowlingPhysicsData.friction[0] = 0.007f;
    gBowlingPhysicsData.friction[10] = 0.007f;
    gBowlingPhysicsData.friction[1] = 0.007f;
    gBowlingPhysicsData.friction[11] = 0.007f;
    gBowlingPhysicsData.friction[2] = 0.007f;
    gBowlingPhysicsData.friction[12] = 0.007f;
    gBowlingPhysicsData.friction[3] = 0.008f;
    gBowlingPhysicsData.friction[13] = 0.008f;
    gBowlingPhysicsData.friction[4] = 0.009f;
    gBowlingPhysicsData.friction[14] = 0.009f;

    // What changes when a curved ball hits the pins (see RPBowLaneStartImpact)
    gBowlingPhysicsData.sphereRadius7 = 0.39999998f;
    gBowlingPhysicsData.widePinDotMin = 0.9978f;
    gBowlingPhysicsData.widePinDotMax = 0.9995f;
    reinterpret_cast<int&>(gBowlingPhysicsData.widePinFrames) = 24;
    gBowlingPhysicsData.wideSphereRadius1 = 0.62f;
    gBowlingPhysicsData.wideSphereRadius2 = 0.65f;
    gBowlingPhysicsData.wideSphereRadius3 = 0.55f;
    gBowlingPhysicsData.wideSphereRadius4 = 0.35f;
    gBowlingPhysicsData.wideSphereRadius5 = 0.33f;
    gBowlingPhysicsData.wideSphereRadius6 = 0.37f;
    gBowlingPhysicsData.wideSphereRadius0 = 0.55f;
    gBowlingPhysicsData.wideSphereRadius7 = 0.8f;
    gBowlingPhysicsData.ballHitDotMin = 0.9982f;
    gBowlingPhysicsData.ballHitDotMax = 0.9995f;
    gBowlingPhysicsData.curveBallHitTurn = 0.6f;
    gBowlingPhysicsData.slopeDotMin = 0.9982f;
    gBowlingPhysicsData.slopeDotMax = 0.9995f;
    gBowlingPhysicsData.curveSlopeBounce = 1.15f;

    gUnusedTuning0 = 0.5f;
    gPinSplitMinSpeed = 0.05f;
    gPinStandMoveLimit = 0.1f;
    gUnusedTuning1 = 0.0f;

    // The slope behind the pins
    gBowlingPhysicsData.slopeZ0 = -197.0f;
    gBowlingPhysicsData.slopeZ1 = -197.0f;
    gBowlingPhysicsData.slopeZ2 = -200.0f;
    gBowlingPhysicsData.slopeY1 = 1.7f;
    gBowlingPhysicsData.slopeY2 = 0.8f;

    // The color and the opacity of the pins' effects by distance, and the speed
    // for a pin hit effect
    gBowlingPhysicsData.effectColorNear = 191.0f;
    gBowlingPhysicsData.effectColorFar = 192.0f;
    gBowlingPhysicsData.effectColorStart = 1.0f;
    gBowlingPhysicsData.effectColorEnd = 0.0f;
    gBowlingPhysicsData.effectAlphaNear = 191.0f;
    gBowlingPhysicsData.effectAlphaFar = 192.0f;
    gBowlingPhysicsData.effectAlphaStart = 1.0f;
    gBowlingPhysicsData.effectAlphaEnd = 0.0f;
    gBowlingPhysicsData.hitEffectMinSpeed = 0.005f;

    gBowlingPhysicsData.curveHitsHarder = 1; // a curved ball hits harder
    ApplyTuning();
}

/**
 * @brief Copies the physics tuning into the throw, the pins and the ball
 */
void RPBowLane::ApplyTuning() {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    throwContext.ballMass = (*pData).ballMass;
    throwContext.ballGravity = (*pData).ballGravity;
    throwContext.ballRadius = (*pData).ballRadius;
    throwContext.ballRestSpeed = (*pData).ballRestSpeed;
    throwContext.ballDrag = (*pData).ballDrag;
    throwContext.contact.restitution = (*pData).ballBounce;
    throwContext.contact.spinFriction = (*pData).ballSpinFriction;

    for (int i = 0; i < pinCount; i++) {
        RPBowLaneSetPinLinearDamping(
            reinterpret_cast<RPBowBodyDamping**>(pPinManager)[i],
            (*pData).pinLinearDamping);
        RPBowLaneSetPinAngularDamping(
            reinterpret_cast<RPBowBodyDamping**>(pPinManager)[i],
            (*pData).pinAngularDamping);
        RPBowLaneSetPinInteractionRadius(
            reinterpret_cast<RPBowBodyDamping**>(pPinManager)[i],
            (*pData).pinInteractionRadius);
        RPBowLaneSetPinAngularResponse(
            reinterpret_cast<RPBowBodyDamping**>(pPinManager)[i],
            (*pData).pinAngularResponse);
    }

    if (pBall != NULL) {
        RPBowLaneSetBallParam(
            reinterpret_cast<u8*>(pBall),
            reinterpret_cast<RPBowBallParam*>(&throwContext.ballParamUnk0));
    }
}

/**
 * @brief Gets the friction of the lane at a distance from the player
 *
 * The tuning has ten values for each kind of friction, spread evenly from Z 0
 * to Z -192. Between two of them the friction changes linearly. Outside this
 * range there is no friction.
 *
 * @param[out] pStatic Static friction
 * @param[out] pKinetic Kinetic friction
 */
void RPBowLane::GetFriction(BowlingPhysicsData* pData, float* pStatic,
                            float* pKinetic, float z) {
    f32 end = -192.0f;

    // The next test overwrites these two
    if (z > 0.0f) {
        *pStatic = pData->friction[0];
        *pKinetic = pData->friction[10];
    }

    if (z > 0.0f || z < end) {
        *pStatic = 0.0f;
        *pKinetic = 0.0f;
    } else {
        f32 t = 9.0f * (z / end);
        int idx = (int)t;
        f32 frac = t - idx;
        f32* p0 = &pData->friction[idx];
        f32* p1 = &pData->friction[idx + 1];
        *pStatic = frac * (p1[0] - p0[0]) + p0[0];
        *pKinetic = frac * (p1[10] - p0[10]) + p0[10];
    }
}

/**
 * @brief Draws the lane's friction as two colored strips
 *
 * The red strip is the static friction and the green one the kinetic friction.
 * The largest value is the brightest.
 */
void RPBowLane::DebugDrawFriction(BowlingPhysicsData* pData) {
    if (!pData->drawFriction) {
        return;
    }

    f32 max = 0.0f;
    for (int i = 0; i < 10; i++) {
        if (pData->friction[i] > max) {
            max = pData->friction[i];
        }
        if (pData->friction[i + 10] > max) {
            max = pData->friction[i + 10];
        }
    }

    f32 scale = 250.0f / max;
    for (int i = 0; i < 32; i++) {
        f32 z0 = i / 32.0f * pData->laneEndZ;
        f32 z1 = (i + 1) / 32.0f * pData->laneEndZ;
        f32 staticFriction;
        f32 kineticFriction;
        GetFriction(pData, &staticFriction, &kineticFriction, z0);

        int red = static_cast<int>(staticFriction * scale);
        int green = static_cast<int>(kineticFriction * scale);

        RPUtlDrawBeginStrip(0xFF000000 | red << 16, 4, 1);
        RPBowLaneDrawVertex(-3.0f, 0.1f, z0);
        RPBowLaneDrawVertex(-1.0f, 0.1f, z0);
        RPBowLaneDrawVertex(-3.0f, 0.1f, z1);
        RPBowLaneDrawVertex(-1.0f, 0.1f, z1);
        RPBowLaneEndDraw();

        RPUtlDrawBeginStrip(0xFF000000 | green << 8, 4, 1);
        RPBowLaneDrawVertex(1.0f, 0.1f, z0);
        RPBowLaneDrawVertex(3.0f, 0.1f, z0);
        RPBowLaneDrawVertex(1.0f, 0.1f, z1);
        RPBowLaneDrawVertex(3.0f, 0.1f, z1);
        RPBowLaneEndDraw();
    }
}

/**
 * @brief Builds the triangles of the slope behind the pins
 *
 * The normals of the edges are for the sphere test, RPBowKColTestTriangle.
 */
extern "C" void RPBowLaneBuildBackSlope() {
    f32 w = 10.0f * gBowlingPhysicsData.laneWidth;
    BowlingPhysicsData* pData = &gBowlingPhysicsData;
    f32 vertices[4][3][3] = {
        {{-w, pData->slopeY1, pData->slopeZ1},
         {w, 10.0f, pData->slopeZ0},
         {-w, 10.0f, pData->slopeZ0}},
        {{w, 10.0f, pData->slopeZ0},
         {-w, pData->slopeY1, pData->slopeZ1},
         {w, pData->slopeY1, pData->slopeZ1}},
        {{-w, pData->slopeY2, pData->slopeZ2},
         {w, pData->slopeY1, pData->slopeZ1},
         {-w, pData->slopeY1, pData->slopeZ1}},
        {{w, pData->slopeY1, pData->slopeZ1},
         {-w, pData->slopeY2, pData->slopeZ2},
         {w, pData->slopeY2, pData->slopeZ2}},
    };

    for (int i = 0; i < 4; i++) {
        RPBowWallTriangle* pTri = &gBackSlopes[i];
        pTri->vertex[0] = nw4r::math::VEC3(vertices[i][0][0], vertices[i][0][1],
                                           vertices[i][0][2]);
        pTri->vertex[1] = nw4r::math::VEC3(vertices[i][1][0], vertices[i][1][1],
                                           vertices[i][1][2]);
        pTri->vertex[2] = nw4r::math::VEC3(vertices[i][2][0], vertices[i][2][1],
                                           vertices[i][2][2]);

        nw4r::math::VEC3 edge01 = pTri->vertex[1] - pTri->vertex[0];
        nw4r::math::VEC3 edge02 = pTri->vertex[2] - pTri->vertex[0];
        nw4r::math::VEC3 edge12 = pTri->vertex[2] - pTri->vertex[1];
        nw4r::math::VEC3 edge20 = pTri->vertex[0] - pTri->vertex[2];

        nw4r::math::VEC3Cross(&pTri->normal, &edge01, &edge02);
        RPBowLaneNormalize(reinterpret_cast<Vec*>(&pTri->normal),
                           reinterpret_cast<Vec*>(&pTri->normal));
        nw4r::math::VEC3Cross(&pTri->edge[0], &edge01, &pTri->normal);
        nw4r::math::VEC3Cross(&pTri->edge[1], &edge12, &pTri->normal);
        nw4r::math::VEC3Cross(&pTri->edge[2], &edge20, &pTri->normal);
        RPBowLaneNormalize(reinterpret_cast<Vec*>(&pTri->edge[0]),
                           reinterpret_cast<Vec*>(&pTri->edge[0]));
        RPBowLaneNormalize(reinterpret_cast<Vec*>(&pTri->edge[1]),
                           reinterpret_cast<Vec*>(&pTri->edge[1]));
        RPBowLaneNormalize(reinterpret_cast<Vec*>(&pTri->edge[2]),
                           reinterpret_cast<Vec*>(&pTri->edge[2]));

        nw4r::math::VEC3 edge10 = pTri->vertex[0] - pTri->vertex[1];
        pTri->edgeBias = -nw4r::math::VEC3Dot(&edge10, &pTri->edge[1]);
    }
}

/**
 * @brief Tests whether the ball must keep its minimum speed at a point
 *
 * This is the whole lane up to the end of the pins, without one box near the
 * player. What is in that box is unknown.
 */
extern "C" bool RPBowLaneIsMinSpeedZone(void* /* pThis */,
                                        const nw4r::math::VEC3* pPos,
                                        const RPBowMinSpeedZone* pZone) {
    if (pPos->z < pZone->endZ) {
        return false;
    }

    if (pPos->x > pZone->boxMinX && pPos->x < pZone->boxMaxX &&
        pPos->z > pZone->boxMinZ && pPos->z < pZone->boxMaxZ) {
        return false;
    }

    return true;
}
