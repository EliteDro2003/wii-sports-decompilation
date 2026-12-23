#include <Pack/RPSports/RPBowScene/RPBowLane.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPSports/RPBowScene/RPBowPinsetter.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>
#include <Pack/RPAudio.h>
#include <cstring>

// NOTE: No official symbols exist for this unit. It holds the lane context
// and many small accessors of the lane, pin and ball classes. Names are
// guesses. Classes that are not identified use local overlay structs.
//
// The unit is built without inlining (see configure.py), so every inline
// function it uses is in the object, right after its first caller. The other
// functions are in reverse address order.

struct RPBowCamParams {
    u8 _00[0x58];
    f32 field_0x58; // at 0x58
    u8 _5C[0x90];
    f32 field_0xEC; // at 0xEC
    f32 field_0xF0; // at 0xF0
    f32 field_0xF4; // at 0xF4
};

struct RPBowIdQuad {
    RPBowIdQuad();

    int ids[4];  // at 0x0
    int extra;   // at 0x10
};

struct RPBowResetPair {
    u8 _00[0x3C];
    int field_0x3C; // at 0x3C
    int field_0x40; // at 0x40
    u8 _44[0x4];
    f32 field_0x48; // at 0x48
};

struct RPBowMisc {
    u8 _00[0x80];
    int field_0x80; // at 0x80
    u8 _84[0x224];
    u8 field_0x2A8;  // at 0x2A8
    u8 _2A9[0x7];
    int field_0x2B0; // at 0x2B0
    u8 _2B4[0x2F0];
    void* field_0x5A4; // at 0x5A4
};

struct RPBowRange6 {
    f32 values[6];
};

// A list of pins with its count at 0x14
struct RPBowPinList {
    u8 _00[0x4];
    PinPhysicsBody** ppPins; // at 0x4
    u8 _08[0xC];
    int count;               // at 0x14
};

struct RPBowRecord28 {
    u8 data[0x28];
};

extern "C" void fn_801C3AB8();
extern "C" void fn_801C3ABC(f32 x, f32 y, f32 z);

extern "C" void fn_80326A64(f32* pDst, f32* pSrc);

// A bit set that stores 30 flags per word
struct RPBowFlagSet {
    u32 words[4]; // at 0x0
    int count;    // at 0x10
};

struct RPBowThrowRecord {
    int id;          // at 0x0
    f32 values[7];   // at 0x4
};

// One slot in the lane's ring of recorders, seen through its virtuals
class RPBowRecorder {
public:
    virtual void VF_0x8(); // at 0x8
    virtual void Reset(); // at 0xC
    virtual void VF_0x10(); // at 0x10
    virtual void VF_0x14(); // at 0x14
    virtual void Prepare(); // at 0x18
    virtual void VF_0x1C(); // at 0x1C
    virtual void VF_0x20(); // at 0x20
    virtual void VF_0x24(); // at 0x24
    virtual void VF_0x28(); // at 0x28
    virtual void VF_0x2C(); // at 0x2C
    virtual void VF_0x30(); // at 0x30
    virtual void VF_0x34(); // at 0x34
    virtual void VF_0x38(); // at 0x38
    virtual void VF_0x3C(); // at 0x3C
    virtual void VF_0x40(); // at 0x40
    virtual void VF_0x44(); // at 0x44
    virtual void VF_0x48(); // at 0x48
    virtual void VF_0x4C(); // at 0x4C
    virtual void VF_0x50(); // at 0x50
    virtual void VF_0x54(); // at 0x54
    virtual void VF_0x58(); // at 0x58
    virtual void VF_0x5C(); // at 0x5C
    virtual void VF_0x60(); // at 0x60
    virtual void VF_0x64(); // at 0x64
    virtual void VF_0x68(); // at 0x68
    virtual void VF_0x6C(); // at 0x6C
    virtual void VF_0x70(); // at 0x70
    virtual void VF_0x74(); // at 0x74
    virtual void VF_0x78(); // at 0x78
    virtual void Record(void* pSource); // at 0x7C
    virtual void VF_0x80(); // at 0x80
    virtual void VF_0x84(); // at 0x84
    virtual void Finish(); // at 0x88
};

// The lane's ring of recorders
struct RPBowRecorderRing {
    u8 _00[0x1FF4];
    int next;                   // at 0x1FF4
    u8 _1FF8[0x38];
    RPBowRecorder* slots[16];   // at 0x2030
};

// A throw sample with a position
struct RPBowThrowSample {
    u32 id;                // at 0x0
    f32 value4;            // at 0x4
    f32 value8;            // at 0x8
    EGG::Vector3f pos;  // at 0xC
    f32 value18;           // at 0x18
    f32 value1C;           // at 0x1C
};

// A saved copy of a physics body's motion state
struct RPBowBodySnapshot {
    RPBowThrowRecord record;   // at 0x0
    u8 mtxA[0x30];             // at 0x20
    u8 mtxB[0x30];             // at 0x50
    EGG::Vector3f vecE0;    // at 0x80
    f32 valueEC;               // at 0x8C
    EGG::Vector3f vecF0;    // at 0x90
    EGG::Vector3f vecs[6];  // at 0x9C
    f32 value58;               // at 0xE4
};

// The same fields where they sit in the body
struct RPBowBodyMotion {
    u8 _00[0x10];
    EGG::Vector3f vecs[6];  // at 0x10
    f32 value58;               // at 0x58
    u8 _5C[0x4];
    RPBowThrowRecord record;   // at 0x60
    u8 mtxA[0x30];             // at 0x80
    u8 mtxB[0x30];             // at 0xB0
    EGG::Vector3f vecE0;    // at 0xE0
    f32 valueEC;               // at 0xEC
    EGG::Vector3f vecF0;    // at 0xF0
};

// The zone tested by fn_80323734
struct RPBowZone {
    u8 _00[0x10];
    f32 minZ;  // at 0x10
    u8 _14[0x38];
    f32 minX;  // at 0x4C
    f32 maxX;  // at 0x50
    f32 innerMinZ; // at 0x54
    f32 innerMaxZ; // at 0x58
};

extern "C" void fn_803256C4(RPBowLane* pLane, BowlingPhysicsData* pData);
extern "C" void fn_80323F28(RPBowCamParams* p, f32 value);
extern "C" void fn_80323F20(RPBowCamParams* p, f32 value);
extern "C" void fn_80323F18(RPBowCamParams* p, f32 value);
extern "C" void fn_80323F10(RPBowCamParams* p, f32 value);
extern "C" void fn_80323EC4(u8* p, const RPBowThrowRecord* pSrc);
extern "C" void fn_8032781C(RPBowLane* pLane);
extern "C" void* fn_80326A34(void* pDst, const void* pSrc);
extern "C" Vec* fn_80323A58(Vec* p);
extern "C" Vec* fn_80323A5C(Vec* p);
extern "C" int* fn_80326AE4(int* pArray, int idx);
extern "C" f32 fn_80326AD8(f32* pArray, int idx);

// A pointer to a 3x4 matrix
typedef f32 (*RPBowMtxPtr)[4];

extern "C" RPBowMtxPtr fn_8032685C(RPBowMtxPtr p);

// Multiplies a vector by a matrix (in RPUtility)
extern "C" EGG::Vector3f fn_801C3250(const nw4r::math::MTX34* pMtx,
                          const nw4r::math::VEC3* pVec);

extern "C" void fn_80324AF4(RPBowIdQuad* p, int extra);
extern "C" bool fn_803248F0(PinPhysicsBody* pBody);
extern "C" bool fn_8032498C(PinPhysicsBody* pBody);
extern "C" void fn_80329350(LaneBvhData* pBvh);

extern "C" void fn_80329658(PinPhysicsBody* pBody, bool flag0, bool flag1,
                            bool flag2);

extern "C" void fn_801C3AD0(u32 color, int arg1, int arg2);

// The lane fields read by the pin status refresh
struct RPBowPinLane {
    u8 _00[0x4];
    PinPhysicsBody** ppPins; // at 0x4
    u8 _08[0xC];
    int pinCount;            // at 0x14
    u8 _18[0x1FE4];
    int field_0x1FFC;        // at 0x1FFC
};

/******************************************************************************
 *
 * Sound object
 *
 ******************************************************************************/

extern "C" f32 lbl_804BF9A0;
extern "C" u8 lbl_804BF9A4;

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

class RPBowSoundObject : public RPSndStopObject {
public:
    RPBowSoundObject();
    virtual ~RPBowSoundObject();

    int field_0x84; // at 0x84
    int field_0x88; // at 0x88
    int field_0x8C; // at 0x8C
};

extern "C" void fn_8032A7E4(PinPhysicsBody* pBody, const nw4r::math::VEC3* pPos,
                            f32 a, f32 b, f32 c, const f32* p0, const f32* p1,
                            const f32* p2, const f32* p3);

extern "C" void fn_80323790();
extern "C" void fn_8032A81C(PhysicsBody* pBody);

// RPBowDebugRecord::addThrowPosStateB. The call in fn_80324DD0 passes a
// temporary, so the last parameter has to be a reference there.
extern "C" void
addThrowPosStateB__16RPBowDebugRecordFUcPQ34nw4r4math4VEC3PQ34nw4r4math4VEC3(
    RPBowDebugRecord* pRecord, u8 flag, nw4r::math::VEC3* pPos,
    const nw4r::math::VEC3& rVel);

extern "C" bool fn_80324584(RPBowLane* pLane, const nw4r::math::VEC3* pStart,
                            const nw4r::math::VEC3* pDir, f32 margin);

// The ball, seen as the rigid model it is
#define LANE_BALL reinterpret_cast<RPSportsUtlModelRigid*>(unkPtr_0x18)

#define BALL(pLane)                                                            \
    reinterpret_cast<RPSportsUtlModelRigid*>((pLane)->unkPtr_0x18)

// The contact effect of a pin
#define PIN_EFFECT(pLane, i)                                                   \
    static_cast<RPSysEffect*>(                                                 \
        fn_803267C0((pLane)->pPinManager->pPinBodies[i]))

// A vector of the throw state's linear velocity, spin and first change
#define THROW_VEC(pLane, i)                                                    \
    static_cast<nw4r::math::VEC3&>((pLane)->throwContext.vecs_0x34[i])

void UpdateControllerState(u32* pRecord);



// ThrowContext with the member types that its copy assignment shows
struct RPBowThrowCopy {
    int throwState;             // at 0x0
    nw4r::math::MTX34 ballMtx;  // at 0x4
    nw4r::math::VEC3 vec_0x34;  // at 0x34
    nw4r::math::VEC3 vec_0x40;  // at 0x40
    nw4r::math::VEC3 vec_0x4C;  // at 0x4C
    u8 field_0x58;              // at 0x58
    int field_0x5C;             // at 0x5C
    RPBowThrowSample sample;    // at 0x60
    u32 param_0x80;             // at 0x80
    int param_0x84;             // at 0x84
    int param_0x88;             // at 0x88
    int param_0x8C;             // at 0x8C
    int param_0x90;             // at 0x90
    int param_0x94;             // at 0x94
    int param_0x98;             // at 0x98
    int param_0x9C;             // at 0x9C
    u8 flag_0xA0;               // at 0xA0
    f32 field_0xA4;             // at 0xA4
    u8 flag_0xA8;               // at 0xA8
    u8 flag_0xA9;               // at 0xA9
    u8 flag_0xAA;               // at 0xAA
    u8 flag_0xAB;               // at 0xAB
    u8 flag_0xAC;               // at 0xAC
    int field_0xB0;             // at 0xB0
    u8 flag_0xB4;               // at 0xB4
    int field_0xB8;             // at 0xB8
    int field_0xBC;             // at 0xBC
    int field_0xC0;             // at 0xC0
    int field_0xC4;             // at 0xC4
    u8 flag_0xC8;               // at 0xC8
    int field_0xCC;             // at 0xCC
    u8 flag_0xD0;               // at 0xD0
    u8 flag_0xD1;               // at 0xD1
    nw4r::math::VEC3 vec_0xD4;  // at 0xD4
    f32 field_0xE0;             // at 0xE0
    int field_0xE4;             // at 0xE4
    f32 field_0xE8;             // at 0xE8
    f32 field_0xEC;             // at 0xEC
    f32 field_0xF0;             // at 0xF0
    f32 field_0xF4;             // at 0xF4
    u8 flag_0xF8;               // at 0xF8
    u8 flag_0xF9;               // at 0xF9
    u8 flag_0xFA;               // at 0xFA
    u8 flag_0xFB;               // at 0xFB
    int field_0xFC;             // at 0xFC
    u8 flag_0x100;              // at 0x100
    int field_0x104;            // at 0x104
};

// PinPhysicsBody with the member types that its copy assignment shows
struct RPBowPinCopy : public PhysicsBody {
    nw4r::math::VEC3 vec_0xFC;    // at 0xFC
    nw4r::math::MTX34 restMtx;    // at 0x108
    nw4r::math::MTX34 invMtx;     // at 0x138
    f32 field_0x168;              // at 0x168
    f32 field_0x16C;              // at 0x16C
    PinSubVecs pinVecs[8];        // at 0x170
    u8 flag_0x250;                // at 0x250
    u8 flag_0x251;                // at 0x251
    int field_0x254;              // at 0x254
    int field_0x258;              // at 0x258
    int field_0x25C;              // at 0x25C
    int field_0x260;              // at 0x260
    int field_0x264;              // at 0x264
    u8 flag_0x268;                // at 0x268
    u8 flag_0x269;                // at 0x269
    u8 flag_0x26A;                // at 0x26A
    f32 field_0x26C[4];           // at 0x26C
    f32 field_0x27C;              // at 0x27C
    f32 field_0x280;              // at 0x280
    f32 field_0x284;              // at 0x284
    f32 field_0x288;              // at 0x288
    int field_0x28C;              // at 0x28C
    u8 flag_0x290;                // at 0x290
    f32 field_0x294;              // at 0x294
    int field_0x298;              // at 0x298
    u8 flag_0x29C;                // at 0x29C
    int field_0x2A0;              // at 0x2A0
    int field_0x2A4;              // at 0x2A4
    u8 flag_0x2A8;                // at 0x2A8
    int field_0x2AC;              // at 0x2AC
    int field_0x2B0;              // at 0x2B0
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

extern "C" void fn_80328C00(PinPhysicsBody* pBody);
extern "C" void fn_80329F18(PinPhysicsBody* pBody);
extern "C" void fn_8032A0A0(PinPhysicsBody* pBody);
extern "C" void fn_8032A0BC(PinPhysicsBody* pBody, f32 value);

// The pushes that the controller queues for a frame of the throw
struct RPBowThrowInput {
    nw4r::math::VEC3 offset; // at 0x0
    nw4r::math::VEC3 push;   // at 0xC
    int pushFrame;           // at 0x18
    int flipFrame;           // at 0x1C
    nw4r::math::VEC3 spin;   // at 0x20
    int spinFrame;           // at 0x2C
};

/******************************************************************************
 *
 * Inline functions
 *
 ******************************************************************************/

extern "C" inline u8* fn_80327200(u8* p) {
    return p + 0x60;
}

extern "C" inline void fn_8032680C(u8* p, const nw4r::math::MTX34& rSrc) {
    *reinterpret_cast<nw4r::math::MTX34*>(p + 0x138) = rSrc;
}

extern "C" inline u8* fn_80326804(u8* p) {
    return p + 0x4;
}

extern "C" inline u8* fn_803256BC(u8* p) {
    return p + 0xE0;
}

extern "C" inline void fn_803250B4(u8* p, const EGG::Vector3f& rSrc) {
    *reinterpret_cast<EGG::Vector3f*>(p + 0xE0) = rSrc;
}

extern "C" inline void fn_80323ECC(RPBowThrowRecord* pDst, const RPBowThrowRecord* pSrc) {
    pDst->id = pSrc->id;
    pDst->values[0] = pSrc->values[0];
    pDst->values[1] = pSrc->values[1];
    pDst->values[2] = pSrc->values[2];
    pDst->values[3] = pSrc->values[3];
    pDst->values[4] = pSrc->values[4];
    pDst->values[5] = pSrc->values[5];
    pDst->values[6] = pSrc->values[6];
}

extern "C" inline void fn_80323EC4(u8* p, const RPBowThrowRecord* pSrc) {
    fn_80323ECC(reinterpret_cast<RPBowThrowRecord*>(p + 0x60), pSrc);
}

/**
 * @brief Saves a body's motion state
 */
extern "C" inline void fn_80327054(RPBowBodyMotion* pBody, RPBowBodySnapshot* pOut) {
    fn_80323ECC(&pOut->record, &pBody->record);
    fn_80326A34(pOut->mtxA, pBody->mtxA);
    fn_80326A34(pOut->mtxB, pBody->mtxB);
    pOut->vecE0 = pBody->vecE0;
    pOut->valueEC = pBody->valueEC;
    pOut->vecF0 = pBody->vecF0;
    pOut->vecs[0] = pBody->vecs[0];
    pOut->vecs[1] = pBody->vecs[1];
    pOut->vecs[2] = pBody->vecs[2];
    pOut->vecs[3] = pBody->vecs[3];
    pOut->vecs[4] = pBody->vecs[4];
    pOut->vecs[5] = pBody->vecs[5];
    pOut->value58 = pBody->value58;
}

/**
 * @brief Restores a body's motion state
 */
extern "C" inline void fn_80326970(RPBowBodyMotion* pBody, const RPBowBodySnapshot* pIn) {
    fn_80323ECC(&pBody->record, &pIn->record);
    fn_80326A34(pBody->mtxA, pIn->mtxA);
    fn_80326A34(pBody->mtxB, pIn->mtxB);
    pBody->vecE0 = pIn->vecE0;
    pBody->valueEC = pIn->valueEC;
    pBody->vecF0 = pIn->vecF0;
    pBody->vecs[0] = pIn->vecs[0];
    pBody->vecs[1] = pIn->vecs[1];
    pBody->vecs[2] = pIn->vecs[2];
    pBody->vecs[3] = pIn->vecs[3];
    pBody->vecs[4] = pIn->vecs[4];
    pBody->vecs[5] = pIn->vecs[5];
    pBody->value58 = pIn->value58;
}

extern "C" inline void fn_80323D08(f32 x, f32 y, f32 z) {
    fn_801C3ABC(x, y, z);
}

extern "C" inline void fn_80323D04() {
    fn_801C3AB8();
}

extern "C" inline void* fn_80327E10(RPBowMisc* p) {
    return p->field_0x5A4;
}

extern "C" inline RPBowRecord28* fn_80327E04(RPBowRecord28* pRecords, int idx) {
    return &pRecords[idx];
}

extern "C" inline void fn_80327798(RPBowRange6* p, f32 a, f32 b, f32 c, f32 d, f32 e, f32 f) {
    p->values[0] = a;
    p->values[1] = b;
    p->values[2] = c;
    p->values[3] = d;
    p->values[4] = e;
    p->values[5] = f;
}

extern "C" inline bool fn_80327504(const RPBowFlagSet* pSet, int idx) {
    return pSet->words[idx / 30] & (1 << (idx % 30));
}

extern "C" inline void fn_803274A4(RPBowIdQuad* pDst, const RPBowIdQuad* pSrc) {
    pDst->ids[0] = pSrc->ids[0];
    pDst->ids[1] = pSrc->ids[1];
    pDst->ids[2] = pSrc->ids[2];
    pDst->ids[3] = pSrc->ids[3];
    pDst->extra = pSrc->extra;
}

extern "C" inline void fn_80327210(RPBowMisc* p, int value) {
    p->field_0x80 = value;
}

extern "C" inline int fn_80327208(RPBowMisc* p) {
    return p->field_0x2B0;
}

extern "C" inline void* fn_80326A34(void* pDst, const void* pSrc) {
    fn_80326A64(static_cast<f32*>(pDst), (f32*)pSrc);
    return pDst;
}

/**
 * @brief Writes the normalized source into the destination
 */
extern "C" inline Vec* fn_80323A00(Vec* pDst, Vec* pSrc) {
    PSVECNormalize(fn_80323A5C(pSrc), fn_80323A58(pDst));
    return pDst;
}

/**
 * @brief Resets a matrix to identity
 */
extern "C" inline RPBowMtxPtr fn_803274D0(RPBowMtxPtr p) {
    PSMTXIdentity(fn_8032685C(p));
    return p;
}

/**
 * @brief Transforms the body's offset vector by its matrix
 */
extern "C" inline EGG::Vector3f fn_803271D4(u8* pBody) {
    return fn_801C3250(
        reinterpret_cast<const nw4r::math::MTX34*>(pBody + 0x80),
        reinterpret_cast<const nw4r::math::VEC3*>(pBody + 0xE0));
}

/**
 * @brief Gets the length of a vector
 */
extern "C" inline f32 fn_803255E4(Vec* p) {
    return PSVECMag(fn_80323A5C(p));
}

/**
 * @brief Gets an absolute value
 */
extern "C" inline f32 fn_80327E20(f32 x) {
    return fabsf(x);
}

/**
 * @brief Copies twelve floats one by one
 */
extern "C" inline void fn_80326A64(f32* pDst, f32* pSrc) {
    for (int i = 0; i < 12; i++) {
        *reinterpret_cast<f32*>(fn_80326AE4(reinterpret_cast<int*>(pDst), i)) =
            fn_80326AD8(pSrc, i);
    }
}

extern "C" inline int* fn_80326AE4(int* pArray, int idx) {
    return &pArray[idx];
}

extern "C" inline f32 fn_80326AD8(f32* pArray, int idx) {
    return pArray[idx];
}

extern "C" inline void fn_80326958(RPBowResetPair* p) {
    p->field_0x40 = 0;
    p->field_0x3C = 0;
    p->field_0x48 = 0.0f;
}

extern "C" inline void fn_803268EC(PinPhysicsBody* pBody, bool value) {
    pBody->unkFlag_0x250 = value;
}

extern "C" inline nw4r::math::MTX34* fn_803268E4(PinPhysicsBody* pBody) {
    return &pBody->restMtx;
}

extern "C" inline RPBowMtxPtr fn_8032685C(RPBowMtxPtr p) {
    return p;
}

extern "C" inline void fn_803267FC(PinPhysicsBody* pBody, bool value) {
    pBody->isActive = value;
}

extern "C" inline int fn_803267F4(PinPhysicsBody* pBody) {
    return pBody->flag_0x290;
}

extern "C" inline int fn_803267EC(PinPhysicsBody* pBody) {
    return pBody->flag_0x29C;
}

extern "C" inline void fn_803267D8(PinPhysicsBody* pBody, f32 a, f32 b, f32 c, f32 d) {
    pBody->field_0x27C = a;
    pBody->field_0x280 = b;
    pBody->field_0x284 = c;
    pBody->field_0x288 = d;
}

extern "C" inline int fn_803267D0(RPBowMisc* p) {
    return p->field_0x2A8;
}

extern "C" inline void* fn_803267C0(PinPhysicsBody* pBody) {
    return pBody->unkPtr_0x2A0;
}

/**
 * @brief Sets one flag
 */
extern "C" inline void fn_80324A54(RPBowFlagSet* pSet, int idx) {
    pSet->words[idx / 30] |= 1 << (idx % 30);
}

inline RPBowIdQuad::RPBowIdQuad() {
    fn_80324AF4(this, 10);
}

extern "C" inline void fn_80324AF4(RPBowIdQuad* p, int extra) {
    p->extra = extra;
    p->ids[3] = -1;
    p->ids[2] = -1;
    p->ids[1] = -1;
    p->ids[0] = -1;
}

extern "C" inline void fn_80324AA8(RPBowIdQuad* p) {
    p->ids[3] = 0;
    p->ids[2] = 0;
    p->ids[1] = 0;
    p->ids[0] = 0;
}

extern "C" inline void fn_80324AA0(RPBowIdQuad* p, int extra) {
    p->extra = extra;
}

/**
 * @brief Resets the lane's pins to a full rack
 */
extern "C" inline void fn_8032781C(RPBowLane* pLane) {
    RPBowIdQuad status;
    pLane->fn_80327330(reinterpret_cast<PinStatus*>(&status));
}

extern "C" inline bool fn_8032498C(PinPhysicsBody* pBody) {
    return pBody->unkFlag_0x250;
}

extern "C" inline bool fn_803248F0(PinPhysicsBody* pBody) {
    return pBody->isActive;
}

extern "C" inline nw4r::math::VEC3* fn_803248E8(PinPhysicsBody* pBody) {
    return &pBody->field_0xFC;
}

extern "C" inline void fn_80323F28(RPBowCamParams* p, f32 value) {
    p->field_0x58 = value;
}

extern "C" inline void fn_80323F20(RPBowCamParams* p, f32 value) {
    p->field_0xEC = value;
}

extern "C" inline void fn_80323F18(RPBowCamParams* p, f32 value) {
    p->field_0xF4 = value;
}

extern "C" inline void fn_80323F10(RPBowCamParams* p, f32 value) {
    p->field_0xF0 = value;
}

extern "C" inline Vec* fn_80323A5C(Vec* p) {
    return p;
}

extern "C" inline Vec* fn_80323A58(Vec* p) {
    return p;
}

inline RPBowSoundObject::RPBowSoundObject()
    : RPSndStopObject(
          *static_cast<nw4r::snd::SoundArchivePlayer*>(
              fn_80327E10(reinterpret_cast<RPBowMisc*>(
                  reinterpret_cast<u8*>(RPSndAudioMgr::GetInstance()) + 0xF8))),
          *reinterpret_cast<nw4r::snd::Sound3DManager*>(
              fn_80327E04(reinterpret_cast<RPBowRecord28*>(
                              reinterpret_cast<u8*>(RPSndAudioMgr::GetInstance()) + 0x6B8),
                          0)),
          0xF) {
    field_0x84 = 0;
    field_0x88 = 0;
    field_0x8C = 0;
    lbl_804BF9A0 = 0.0f;
    lbl_804BF9A4 = 0;
}

/**
 * @brief Sets the body's angular velocity from a world space vector
 */
extern "C" inline void fn_80327184(u8* pBody, const EGG::Vector3f& rVec) {
    EGG::Vector3f local = fn_801C3250(
        reinterpret_cast<const nw4r::math::MTX34*>(pBody + 0xB0), &rVec);
    *reinterpret_cast<EGG::Vector3f*>(pBody + 0xE0) = local;
}

/**
 * @brief Records a throw position with no direction
 */
extern "C" inline void fn_8032711C(RPBowDebugRecord* pRecord, u8 flag, nw4r::math::VEC3* pPos) {
    nw4r::math::VEC3 zero(0.0f, 0.0f, 0.0f);
    pRecord->addThrowPosStateB(flag, pPos, &zero);
}

/**
 * @brief Gets a body's pose as a matrix
 */
extern "C" inline nw4r::math::MTX34 fn_803268F4(const PhysicsBody* pBody) {
    return nw4r::math::MTX34(
        pBody->state.basisX.x, pBody->state.basisY.x, pBody->state.basisZ.x,
        pBody->state.position.x, pBody->state.basisX.y, pBody->state.basisY.y,
        pBody->state.basisZ.y, pBody->state.position.y, pBody->state.basisX.z,
        pBody->state.basisY.z, pBody->state.basisZ.z, pBody->state.position.z);
}

/**
 * @brief Inverts a matrix
 */
extern "C" inline void fn_80326814(nw4r::math::MTX34* pOut, const nw4r::math::MTX34* pIn) {
    PSMTXInverse(*pIn, fn_8032685C(pOut->m));
}

/******************************************************************************
 *
 * Global data
 *
 ******************************************************************************/

BowlingPhysicsData gBowlingPhysicsData;

// The two triangles of each sloped side of the pin deck
RPBowWallTriangle lbl_804AA0B8[4];

// The state of the work buffer. The second member is a guess: nothing reads it,
// but the object takes 8 bytes.
struct RPBowPhysicsBuffer {
    u32* pNext; // at 0x0
    int unk4;   // at 0x4
};

// Work buffer for the lane physics, and its state
u32 lbl_804AA218[0x12000 / 4];
RPBowPhysicsBuffer lbl_804BF9B8;

f32 lbl_804BF9C0;
f32 lbl_804BF9C4;
f32 lbl_804BF9C8;
f32 lbl_804BF9CC;

/******************************************************************************
 *
 * Lane
 *
 ******************************************************************************/

f32 RPBowLane::VF_0x14() {
    return gBowlingPhysicsData.field_90;
}

extern "C" void fn_80327E50() {
    lbl_804BF9B8.pNext = lbl_804AA218;
}

/**
 * @brief Takes a block from the physics work buffer
 * @details Sizes round up to the next multiple of 32 bytes.
 */
extern "C" u32* fn_80327E24(int size) {
    u32* pBlock = lbl_804BF9B8.pNext;
    lbl_804BF9B8.pNext = pBlock + ((size / 32 + 1) * 32) / 4;
    return pBlock;
}

/**
 * @brief Builds the lane's pins, ball, effects and sound object
 */
void RPBowLane::fn_80327858(int type, int num, f32 xOffset,
                            RPBowPinsetter* pSetter) {
    laneXOffset = xOffset;
    field_0x2028 = type;
    flag_0x2071 = false;
    if (type == 0 && fn_80327E20(xOffset) < 0.01f) {
        flag_0x2071 = true;
    }
    if (type == 2) {
        flag_0x2071 = true;
    }

    ThrowContext* pThrow = &throwContext;
    BowlingPhysicsData* pData = &gBowlingPhysicsData;
    flag_0x2070 = false;
    std::memset(pThrow, 0, sizeof(ThrowContext));
    unkPtr_0x18 = NULL;
    pLaneBvhData = NULL;
    pinCount = 0;
    fn_80323F30();

    pinCount = num;
    pPinManager = reinterpret_cast<PinManager*>(
        fn_80327E24(num * sizeof(PinPhysicsBody*)));
    for (int i = 0; i < pinCount; i++) {
        pPinManager->pPinBodies[i] =
            new (fn_80327E24(sizeof(PinPhysicsBody))) PinPhysicsBody;
        fn_8032A81C(pPinManager->pPinBodies[i]);
        pPinManager->pPinBodies[i]->fn_80329088(10.0f, 0.5f, 1.0f, 0.0f);
    }

    for (int i = 0; i < 16; i++) {
        effects[i] = new RPSysEffect("Bow_pin_hit", 0, 0);
    }

    flag_0x2078 = !(fn_80327E20(xOffset) < 0.01f);
    if (!flag_0x2078) {
        for (int i = 0; i < pinCount; i++) {
            array_0x1D30[i] = new PinPhysicsBody[15];
        }
    }

    ballHistory = new RPBowDebugRecord;
    ballHistory->allocate(0);
    pLaneBvhData = new LaneBvhData;
    VF_0x1C();

    unkPtr_0x18 = reinterpret_cast<UnknownField18*>(new RPSportsUtlModelRigid(
        *reinterpret_cast<RPSportsUtlModelRigidParam*>(
            &pThrow->field_0x80)));
    ::fn_8032781C(this);

    unkPtr_0x1C = new RPBowSoundObject;
    field_1EC0 = 0;
    pPinSetter = pSetter;
    pSetter->setOffsetXZ(xOffset, -pData->field_18);
    ::fn_80323790();
    unkPtr_0x202C = NULL;
    field_0x2074 = -9999.0f;
    laneStateTarget = 0;
}

/**
 * @brief Resets the lane's throw state and its pins
 */
void RPBowLane::fn_803277B4() {
    field_1EE0 = -1;
    field_1EE4 = -1;
    field_1EF4 = -1;
    std::memset(&throwContext, 0, sizeof(ThrowContext));
    field_1EC0 = 0;
    field_1EC4 = 0;
    resetPinSetterState(0);
    ::fn_8032781C(this);
}

/**
 * @brief Places the ten pins in their rack
 */
void RPBowLane::VF_0x1C() {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    for (int i = 0; i < pinCount; i++) {
        f32 z = -pData->field_18;
        nw4r::math::VEC3 pos;
        f32 dx = pData->field_08;
        f32 dz = -pData->field_0C;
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

        fn_8032A7E4(pPinManager->pPinBodies[i], &pos, pData->field_8C,
                    pData->field_90, pData->field_94, &pData->field_184,
                    &pData->field_1C4, &pData->field_158, &pData->field_1A4);
    }

    fn_80327798(reinterpret_cast<RPBowRange6*>(pLaneBvhData), pData->field_10,
                pData->field_20, pData->field_24, pData->field_28,
                pData->field_2C, pData->field_34);
}

/**
 * @brief Sets the pins up from a pin status and clears the throw state
 */
void RPBowLane::fn_80327330(PinStatus* pStatus) {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;
    VF_0x1C();

    for (int i = 0; i < pinCount; i++) {
        if (fn_80327504(reinterpret_cast<RPBowFlagSet*>(pStatus), i)) {
            fn_803267FC(pPinManager->pPinBodies[i], true);
        } else {
            fn_803267FC(pPinManager->pPinBodies[i], false);
        }

        pPinManager->pPinBodies[i]->Reset();
        fn_803267D8(pPinManager->pPinBodies[i], pData->field_204,
                    pData->field_208, pData->field_204, pData->field_208);
    }

    std::memset(&throwContext, 0, sizeof(ThrowContext));
    fn_803274D0(throwContext.ballMtx.m);
    fn_803274A4(reinterpret_cast<RPBowIdQuad*>(&pinStatus),
                reinterpret_cast<RPBowIdQuad*>(pStatus));

    if (flag_0x2070) {
        for (int i = 0; i < pinCount; i++) {
            static_cast<RPSysEffect*>(fn_803267C0(pPinManager->pPinBodies[i]))
                ->forceKill();
        }
        flag_0x2070 = false;
    }

    for (int i = 0; i < 16; i++) {
        effects[i]->forceKill();
    }
}

/**
 * @brief Records into the next slot of the ring
 */
extern "C" void fn_8032725C(RPBowRecorderRing* pRing, void* pSource) {
    pRing->slots[pRing->next]->Prepare();
    pRing->slots[pRing->next]->Reset();
    pRing->slots[pRing->next]->Record(pSource);
    pRing->slots[pRing->next]->Finish();

    if (++pRing->next >= 16) {
        pRing->next = 0;
    }
}

/**
 * @brief Runs the lane update once the pin setter allows it
 */
void RPBowLane::fn_80327218() {
    if (updatePinSetter()) {
        ::fn_803256C4(this, &gBowlingPhysicsData);
    }
}

/**
 * @brief Runs one frame of the lane
 */
extern "C" void fn_803256C4(RPBowLane* pLane, BowlingPhysicsData* pData) {
    bool isSetterUp;
    RPBowThrowCopy* pThrow =
        reinterpret_cast<RPBowThrowCopy*>(&pLane->throwContext);

    if (pLane->unkPtr_0x1C != NULL) {
        fn_80327210(static_cast<RPBowMisc*>(pLane->unkPtr_0x1C),
                    pLane->laneStateTarget);
    }

    pLane->VF_0x18();

    bool isMain = false;
    int stepNum = 4;
    int type = pLane->field_0x2028;
    if (pLane->flag_0x2078 && type != 2) {
        stepNum = 2;
    } else {
        isMain = true;
    }
    if (fn_80327208(reinterpret_cast<RPBowMisc*>(pLane->pPinManager->pPinBodies[0]))) {
        stepNum = 2;
    }

    for (int step = 0; step < stepNum; step++) {
        if (pLane->unkPtr_0x18 != NULL) {
            RPBowThrowInput* pInput =
                reinterpret_cast<RPBowThrowInput*>(&pLane->vec_0x1EC8);

            if (pThrow->field_0xCC == pInput->pushFrame) {
                nw4r::math::VEC3 point =
                    static_cast<EGG::Vector3f&>(BALL(pLane)->GetPos()) +
                    EGG::Vector3f(
                        pInput->offset *
                        reinterpret_cast<RPSportsUtlModelRigidParam*>(
                            fn_80327200(reinterpret_cast<u8*>(pLane->unkPtr_0x18)))
                            ->radius);
                nw4r::math::VEC3 push = pInput->push * 0.25f;
                BALL(pLane)->ApplyContact(EGG::Vector3f(point), EGG::Vector3f(push),
                                   0.0f, 1.0f, 0.0f);
                pLane->ballHistory->addThrowPosStateB(1, &point, &push);
            }

            if (pThrow->field_0xCC == pInput->flipFrame) {
                nw4r::math::VEC3 spin(fn_803271D4(reinterpret_cast<u8*>(pLane->unkPtr_0x18)).x,
                                      -fn_803271D4(reinterpret_cast<u8*>(pLane->unkPtr_0x18)).y,
                                      -fn_803271D4(reinterpret_cast<u8*>(pLane->unkPtr_0x18)).z);
                fn_80327184(reinterpret_cast<u8*>(pLane->unkPtr_0x18), EGG::Vector3f(spin));
                fn_8032711C(pLane->ballHistory, 2, &spin);
            }

            if (pThrow->field_0xCC == pInput->spinFrame) {
                fn_803250B4(reinterpret_cast<u8*>(pLane->unkPtr_0x18), EGG::Vector3f(pInput->spin));
                fn_8032711C(pLane->ballHistory, 3, &pInput->spin);
            }
        }

        if (pThrow->throwState == 1 || pThrow->throwState == 2) {
            pLane->ballHistory->recordState(
                reinterpret_cast<BallPhysicsState*>(pLane->unkPtr_0x18));

            f32 friction = reinterpret_cast<f32&>(pThrow->param_0x98);
            reinterpret_cast<f32&>(pThrow->param_0x98) = pThrow->flag_0xB4 ? 0.002f : friction;
            fn_80323EC4(reinterpret_cast<u8*>(pLane->unkPtr_0x18),
                        reinterpret_cast<RPBowThrowRecord*>(&pThrow->param_0x80));
            BALL(pLane)->Step();
            reinterpret_cast<f32&>(pThrow->param_0x98) = friction;
        }

        if (step == 0) {
            if (!pThrow->flag_0xA0 && pThrow->throwState == 1 && isMain &&
                pLane->fn_80325144().z <= 0.0f &&
                (!(pLane->field_0x2074 > -100.0f) || !pThrow->flag_0xC8)) {
                // Save a replay frame
                pThrow->flag_0xC8 = true;
                pLane->field_1EC4++;
                fn_80327054(
                    reinterpret_cast<RPBowBodyMotion*>(pLane->unkPtr_0x18),
                    reinterpret_cast<RPBowBodySnapshot*>(
                        &pLane->arrayA[pLane->field_1EC0]));
                reinterpret_cast<RPBowThrowCopy&>(
                    pLane->arrayB[pLane->field_1EC0]) =
                    reinterpret_cast<RPBowThrowCopy&>(pLane->throwContext);
                for (int i = 0; i < pLane->pinCount; i++) {
                    reinterpret_cast<RPBowPinCopy&>(
                        pLane->array_0x1D30[i][pLane->field_1EC0]) =
                        reinterpret_cast<RPBowPinCopy&>(*pLane->pPinManager->pPinBodies[i]);
                }
                pLane->VF_0x44();
                if (++pLane->field_1EC0 == 15) {
                    pLane->field_1EC0 = 0;
                }
            }

            if (pThrow->flag_0xAC && isMain) {
                int slot = pLane->field_1EC0;
                bool isMissing = false;
                if (pLane->field_0x2074 > -100.0f) {
                    if (--slot < 0) {
                        slot = 14;
                    }
                    if (pLane->field_1EC4 < 1) {
                        isMissing = true;
                    }
                } else if (pLane->field_1EC4 < 16) {
                    isMissing = true;
                }

                if (isMissing) {
                    pThrow->flag_0xAC = false;
                } else {
                    // Go back to the saved frame
                    pLane->fn_80327330(&pLane->pinStatus);
                    fn_80326970(
                        reinterpret_cast<RPBowBodyMotion*>(pLane->unkPtr_0x18),
                        reinterpret_cast<RPBowBodySnapshot*>(
                            &pLane->arrayA[slot]));
                    *pThrow =
                        reinterpret_cast<RPBowThrowCopy&>(pLane->arrayB[slot]);
                    for (int i = 0; i < pLane->pinCount; i++) {
                        reinterpret_cast<RPBowPinCopy&>(*pLane->pPinManager->pPinBodies[i]) =
                            reinterpret_cast<RPBowPinCopy&>(
                                pLane->array_0x1D30[i][slot]);
                    }
                    pThrow->throwState = 1;
                    pThrow->flag_0xA0 = true;
                    pThrow->flag_0xAC = false;
                    pLane->setterAnimation.sequenceFrameCount = 0;
                    fn_80326958(
                        reinterpret_cast<RPBowResetPair*>(pLane->pPinSetter));
                    pLane->VF_0x48();
                }
            }

            if (pThrow->throwState == 2 &&
                pThrow->field_0x5C < pThrow->field_0xB0) {
                stepNum = 1;
            }
            if (pThrow->flag_0xD0) {
                stepNum = 1;
            }
        }

        isSetterUp = pLane->setterAnimation.animOffsetZ > 0.0f ? false : true;

        for (int i = 0; i < pLane->pinCount; i++) {
            fn_8032A0BC(pLane->pPinManager->pPinBodies[i], pThrow->field_0xE0);
            fn_803268EC(pLane->pPinManager->pPinBodies[i],
                        pLane->VF_0x40(
                            pLane->pPinManager->pPinBodies[i], pData,
                            fn_803268F4(pLane->pPinManager->pPinBodies[i])));
        }

        for (int i = 0; i < pLane->pinCount; i++) {
            if (fn_803248F0(pLane->pPinManager->pPinBodies[i])) {
                nw4r::math::MTX34 pose = fn_803268F4(pLane->pPinManager->pPinBodies[i]);
                nw4r::math::MTX34 rest = *fn_803268E4(pLane->pPinManager->pPinBodies[i]);
                nw4r::math::MTX34 inv;
                fn_80326814(&inv, &pose);
                fn_8032680C(reinterpret_cast<u8*>(pLane->pPinManager->pPinBodies[i]), inv);

                pLane->VF_0x34(pLane->pPinManager->pPinBodies[i], pData);
                pLane->VF_0x30(pLane->pPinManager->pPinBodies[i], &pose);

                if (reinterpret_cast<nw4r::math::VEC3*>(
                        fn_80326804(reinterpret_cast<u8*>(pLane->pPinManager->pPinBodies[i])))
                        ->z < pData->field_40) {
                    fn_803267FC(pLane->pPinManager->pPinBodies[i], false);
                }

                if (pThrow->throwState == 2) {
                    pLane->VF_0x24(pLane->pPinManager->pPinBodies[i], pData, reinterpret_cast<ThrowContext*>(pThrow), &pose, &rest,
                                   &inv, isSetterUp);
                }
                pLane->VF_0x20(pLane->pPinManager->pPinBodies[i], pData, reinterpret_cast<ThrowContext*>(pThrow), &pose, &rest,
                               &inv);

                if (pThrow->throwState == 1 || pThrow->throwState == 2) {
                    if (!fn_803267F4(pLane->pPinManager->pPinBodies[i]) && !fn_803267EC(pLane->pPinManager->pPinBodies[i])) {
                        pLane->VF_0x28(pLane->pPinManager->pPinBodies[i], pData, reinterpret_cast<ThrowContext*>(pThrow), &pose,
                                       &rest, &inv, pData->field_B8);
                    } else {
                        pLane->VF_0x2C(pLane->pPinManager->pPinBodies[i], pData, reinterpret_cast<ThrowContext*>(pThrow), &pose,
                                       &rest, &inv);
                    }
                }
            }
        }

        if (pThrow->throwState == 2) {
            pLane->VF_0x38(pData, reinterpret_cast<ThrowContext*>(pThrow));
        }

        if (pThrow->throwState == 1 || pThrow->throwState == 2) {
            pLane->VF_0x3C(pData, reinterpret_cast<ThrowContext*>(pThrow), isSetterUp);
            pLane->fn_803252FC();
            if (pThrow->throwState == 1) {
                pThrow->flag_0xD1 = false;
                if (BALL(pLane)->GetPos().x - pLane->laneXOffset < -pData->field_44 ||
                    BALL(pLane)->GetPos().x - pLane->laneXOffset >
                        1.0f + pData->field_44) {
                    pThrow->flag_0xD1 = true;
                }
            }
        }

        for (int i = 0; i < pLane->pinCount; i++) {
            fn_80328C00(pLane->pPinManager->pPinBodies[i]);
        }

        if (pThrow->throwState == 2) {
            if (++pThrow->field_0xE4 >
                reinterpret_cast<int&>(pData->field_138) * 4) {
                pThrow->field_0xE0 = 0.0f;
            }
        }
        if (pThrow->throwState == 1) {
            pThrow->field_0xCC++;
        }
    }

    if (pThrow->throwState == 1 &&
        pLane->fn_80325144().z < pData->field_10) {
        pThrow->throwState = 2;
        pThrow->vec_0x4C = BALL(pLane)->GetVec1C();
    }

    if (pThrow->throwState == 2) {
        int movingNum = 0;
        int standingNum = 0;
        pThrow->field_0x5C++;
        f32 end = pLane->field_0x2028 == 1 ? -250.0f : pData->field_10;

        if (pThrow->field_0x5C > 60 &&
            (fn_803255E4(reinterpret_cast<Vec*>(&BALL(pLane)->GetVec1C())) < 0.1f ||
             pLane->fn_80325144().z < end) &&
            pLane->fn_80325144().z < -10.0f) {
            f32 a = pData->field_20C * (pThrow->field_0x5C - 60) +
                    pData->field_204;
            f32 b = pData->field_210 * (pThrow->field_0x5C - 60) +
                    pData->field_208;

            for (int i = 0; i < pLane->pinCount; i++) {
                if (fn_803248F0(pLane->pPinManager->pPinBodies[i])) {
                    fn_803267D8(pLane->pPinManager->pPinBodies[i], a, b, pData->field_204,
                                pData->field_208);
                    fn_80329F18(pLane->pPinManager->pPinBodies[i]);
                    if (!fn_803267D0(reinterpret_cast<RPBowMisc*>(pLane->pPinManager->pPinBodies[i]))) {
                        movingNum++;
                    }
                    if (!fn_8032498C(pLane->pPinManager->pPinBodies[i])) {
                        standingNum++;
                    }
                }
            }

            bool isTimeUp = false;
            if (pThrow->field_0x104 != 0) {
                if (pThrow->field_0x104 < pLane->VF_0x4C()) {
                    isTimeUp = false;
                    movingNum = 9999;
                    standingNum = 9999;
                } else {
                    isTimeUp = true;
                }
            }

            if (movingNum == 0 || standingNum == 0 || isTimeUp) {
                pThrow->field_0x58 = true;
                pLane->triggerPinSetter(standingNum == 0);
            }
        }
    }

    if (pLane->field_0x2028 == 1) {
        if (pThrow->throwState == 1 || pThrow->throwState == 2) {
            pThrow->field_0xC4++;
        }
        if (pThrow->throwState == 1 && pThrow->field_0xC4 > 900) {
            pThrow->field_0x58 = true;
        }
        if (pThrow->throwState == 2 && pThrow->field_0xC4 > 2400) {
            pThrow->field_0x58 = true;
        }
    } else {
        if (pThrow->field_0x5C > 480 && !pThrow->field_0x58) {
            pThrow->field_0x58 = true;
            pLane->triggerPinSetter(false);
        }
        if (pThrow->throwState == 1 || pThrow->throwState == 2) {
            pThrow->field_0xC4++;
        }
        if (pThrow->throwState == 1 && pThrow->field_0xC4 > 900) {
            pThrow->field_0x58 = true;
        }
        if (pThrow->throwState == 2 && pThrow->field_0xC4 > 900) {
            pThrow->field_0x58 = true;
        }
    }

    // End the throw when the ball stops on the lane
    if (pThrow->throwState == 1 && pLane->fn_80325144().z < -10.0f) {
        if (pThrow->vec_0x34.z >= -0.05f) {
            if (++pThrow->field_0xB8 == 5) {
                pThrow->field_0xBC = 1;
            }
        } else {
            pThrow->field_0xB8 = 0;
        }
    }
    if (pThrow->field_0xBC != 0) {
        if (++pThrow->field_0xBC == 60) {
            pThrow->field_0x58 = true;
        }
    }

    if (pThrow->throwState == 1 && pThrow->field_0xC4 > 120 &&
        pLane->fn_80325144().z > pData->field_58) {
        pThrow->flag_0xF8 = true;
        pThrow->flag_0xB4 = true;
        if (pLane->field_0x2028 == 1) {
            pThrow->field_0x58 = true;
        }
    }

    for (int i = 0; i < pLane->pinCount; i++) {
        if (fn_803248F0(pLane->pPinManager->pPinBodies[i])) {
            fn_8032A0A0(pLane->pPinManager->pPinBodies[i]);
        }
    }

    static_cast<RPBowSoundView*>(pLane->unkPtr_0x1C)
        ->SetPosition(pLane->fn_80325144());

    // The pins' effects
    if (pLane->flag_0x2071) {
        if (!pLane->flag_0x2070) {
            for (int i = 0; i < pLane->pinCount; i++) {
                PIN_EFFECT(pLane, i)->create();
            }
            pLane->flag_0x2070 = true;
        }

        if (pThrow->throwState == 2) {
            for (int i = 0; i < pLane->pinCount; i++) {
                if (fn_803248F0(pLane->pPinManager->pPinBodies[i])) {
                    nw4r::math::MTX34 mtx = fn_803268F4(pLane->pPinManager->pPinBodies[i]);
                    f32 dist = -mtx._23;

                    f32 color;
                    if (dist <= pData->field_248) {
                        color = pData->field_250;
                    } else if (dist >= pData->field_24C) {
                        color = pData->field_254;
                    } else {
                        color = (pData->field_254 - pData->field_250) *
                                    ((dist - pData->field_248) /
                                     (pData->field_24C - pData->field_248)) +
                                pData->field_250;
                    }

                    f32 alpha;
                    if (dist <= pData->field_258) {
                        alpha = pData->field_260;
                    } else if (dist >= pData->field_25C) {
                        alpha = pData->field_264;
                    } else {
                        alpha = (pData->field_264 - pData->field_260) *
                                    ((dist - pData->field_258) /
                                     (pData->field_25C - pData->field_258)) +
                                pData->field_260;
                    }

                    int c = static_cast<int>(255.0f * color);
                    int a = static_cast<int>(255.0f * alpha);
                    mtx._03 -= mtx._01 * pData->field_90;
                    mtx._13 -= mtx._11 * pData->field_90;
                    mtx._23 -= mtx._21 * pData->field_90;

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

    UpdateControllerState(reinterpret_cast<u32*>(pLane->ballHistory));
}

/**
 * @brief Copies the ball's motion into the throw state
 */
void RPBowLane::fn_803252FC() {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    THROW_VEC(this, 0) = LANE_BALL->GetVec1C();
    THROW_VEC(this, 1) = *reinterpret_cast<nw4r::math::VEC3*>(
        fn_803256BC(reinterpret_cast<u8*>(unkPtr_0x18)));
    throwContext.ballMtx = nw4r::math::MTX34(
        static_cast<f32>(LANE_BALL->GetAxisX().x),
        static_cast<f32>(LANE_BALL->GetAxisY().x),
        static_cast<f32>(LANE_BALL->GetAxisZ().x),
        static_cast<f32>(LANE_BALL->GetPos().x),
        static_cast<f32>(LANE_BALL->GetAxisX().y),
        static_cast<f32>(LANE_BALL->GetAxisY().y),
        static_cast<f32>(LANE_BALL->GetAxisZ().y),
        static_cast<f32>(LANE_BALL->GetPos().y),
        static_cast<f32>(LANE_BALL->GetAxisX().z),
        static_cast<f32>(LANE_BALL->GetAxisY().z),
        static_cast<f32>(LANE_BALL->GetAxisZ().z),
        static_cast<f32>(LANE_BALL->GetPos().z));

    if (!throwContext.flag_0xA8 && LANE_BALL->GetPos().z < pData->field_30) {
        throwContext.flag_0xA8 = true;
        throwContext.field_0xA4 = fn_803255E4(reinterpret_cast<Vec*>(&THROW_VEC(this, 0)));
        throwContext.field_0xA4 /= 4.16665f;
        throwContext.field_0xA4 *= 1000.0f;
        throwContext.field_0xA4 *= 3600.0f;
        throwContext.field_0xA4 /= 10000.0f;
    }
}

/**
 * @brief Steps the pins, then draws the lane's debug outline when enabled
 */
void RPBowLane::fn_80325154() {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    fn_80329350(pLaneBvhData);

    for (int i = 0; i < pinCount; i++) {
        if (fn_803248F0(pPinManager->pPinBodies[i])) {
            fn_80329658(pPinManager->pPinBodies[i],
                        pData->flag_00 != 0,
                        pData->flag_01 != 0,
                        pData->flag_02 != 0);
        }
    }

    fn_803345F0();
    fn_80323A60(pData);

    if (pData->flag_04) {
        f32 halfWidth = 10.0f * pData->field_14;

        fn_801C3AD0(0xFF50FF50, 4, 1);
        fn_80323D08(-halfWidth, 10.0f, pData->field_2BC);
        fn_80323D08(halfWidth, 10.0f, pData->field_2BC);
        fn_80323D08(-halfWidth, pData->field_2C8,
                    pData->field_2C0);
        fn_80323D08(halfWidth, pData->field_2C8,
                    pData->field_2C0);
        fn_80323D04();

        fn_801C3AD0(0xFF50C050, 4, 1);
        fn_80323D08(-halfWidth, pData->field_2C8,
                    pData->field_2C0);
        fn_80323D08(halfWidth, pData->field_2C8,
                    pData->field_2C0);
        fn_80323D08(-halfWidth, pData->field_2CC,
                    pData->field_2C4);
        fn_80323D08(halfWidth, pData->field_2CC,
                    pData->field_2C4);
        fn_80323D04();
    }
}

/**
 * @brief Throws the ball
 */
void RPBowLane::fn_80324DD0(nw4r::math::VEC3* pVel, u8 flag) {
    ballHistory->reset();

    LANE_BALL->SetPos(EGG::Vector3f(fn_80325144()));
    LANE_BALL->SetAxisX(EGG::Vector3f(fn_803250F8()));
    LANE_BALL->SetAxisY(EGG::Vector3f(fn_803250E8()));
    LANE_BALL->SetAxisZ(EGG::Vector3f(fn_803250D8()));
    LANE_BALL->SetVec1C(EGG::Vector3f(nw4r::math::VEC3(0.0f, 0.0f, 0.0f)));
    fn_803250B4(reinterpret_cast<u8*>(unkPtr_0x18),
                EGG::Vector3f(nw4r::math::VEC3(0.0f, 0.0f, 0.0f)));
    LANE_BALL->UpdateMtx();

    nw4r::math::VEC3 point =
        fn_80325144() + -*pVel * gBowlingPhysicsData.field_110 * 0.25f;
    LANE_BALL->ApplyContact(EGG::Vector3f(point),
                            EGG::Vector3f(*pVel * 0.25f), 1.0f, 0.0f, 0.0f);

    addThrowPosStateB__16RPBowDebugRecordFUcPQ34nw4r4math4VEC3PQ34nw4r4math4VEC3(
        ballHistory, 0, &point, *pVel * 0.25f);

    throwContext.throwState = 1;
    throwContext.flag_0xB4 = flag;
    field_1EE0 = -1;
    field_1EE4 = -1;
    field_1EF4 = -1;
    throwContext.vec_0xD4 = *pVel;
    fn_803252FC();
    field_1EC0 = 0;
    field_1EC4 = 0;
}

/**
 * @brief Works out how strongly the ball curves from its first change of
 * direction
 */
extern "C" void fn_80324BA0(RPBowLane* pLane) {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    pLane->throwContext.throwState = 2;
    THROW_VEC(pLane, 2) =
        reinterpret_cast<RPSportsUtlModelRigid*>(pLane->unkPtr_0x18)
            ->GetVec1C();

    nw4r::math::VEC3 start(pLane->throwContext.vec_0xD4.x, 0.0f,
                           pLane->throwContext.vec_0xD4.z);
    nw4r::math::VEC3 now(THROW_VEC(pLane, 2).x, 0.0f,
                         THROW_VEC(pLane, 2).z);
    fn_80323A00(reinterpret_cast<Vec*>(&start), reinterpret_cast<Vec*>(&start));
    fn_80323A00(reinterpret_cast<Vec*>(&now), reinterpret_cast<Vec*>(&now));
    f32 dot = nw4r::math::VEC3Dot(&start, &now);

    f32 a = 1.0f - (dot - pData->field_130) /
                       (pData->field_134 - pData->field_130);
    if (a > 1.0f) {
        a = 1.0f;
    }
    if (a < 0.0f) {
        a = 0.0f;
    }

    f32 b = 1.0f - (dot - pData->field_144) /
                       (pData->field_148 - pData->field_144);
    if (b > 1.0f) {
        b = 1.0f;
    }
    if (b < 0.0f) {
        b = 0.0f;
    }

    f32 c = 1.0f - (dot - pData->field_14C) /
                       (pData->field_150 - pData->field_14C);
    if (c > 1.0f) {
        c = 1.0f;
    }
    if (c < 0.0f) {
        c = 0.0f;
    }

    bool isFullRack = true;
    for (int i = 0; i < pLane->pinCount; i++) {
        if (!fn_803248F0(pLane->pPinManager->pPinBodies[i])) {
            isFullRack = false;
            break;
        }
    }

    if (pData->flag_06) {
        pLane->throwContext.field_0xE0 = a;
        pLane->throwContext.field_0xE8 = isFullRack ? c : 1.0f;
        pLane->throwContext.field_0xEC = b;
    } else {
        pLane->throwContext.field_0xE0 = 0.0f;
        pLane->throwContext.field_0xE8 = 0.0f;
        pLane->throwContext.field_0xEC = 0.0f;
    }

    pLane->throwContext.field_0xF0 =
        pLane->throwContext.field_0xEC * (pData->field_13C - pData->field_BC) +
        pData->field_BC;
    pLane->throwContext.field_0xF4 =
        pLane->throwContext.field_0xE8 * (pData->field_140 - pData->field_E0) +
        pData->field_E0;
}

void RPBowLane::fn_80324B50(const nw4r::math::VEC3* v1,
                            const nw4r::math::VEC3* v2) {
    vec_0x1EC8 = *v1;
    vec_0x1ED4 = *v2;
    field_1EE0 = throwContext.field_0xCC;
}

void RPBowLane::fn_80324B18(const nw4r::math::VEC3* v) {
    vec_0x1EE8 = *v;
    field_1EF4 = throwContext.field_0xCC;
}

int RPBowLane::fn_80324B10() {
    return throwContext.field_0x58;
}

/**
 * @brief Gets a pin status with the pins that are still standing
 * @details Callers declare it as returning a PinStatus. RPBowIdQuad is this
 * unit's overlay for that struct: the original calls the PinStatus constructor
 * (0x80324AC0) out of line here.
 */
RPBowIdQuad fn_80324994(RPBowLane* pLane) {
    RPBowIdQuad status;
    RPBowPinLane* pPins = reinterpret_cast<RPBowPinLane*>(pLane);

    fn_80324AA8(&status);
    fn_80324AA0(&status, pPins->pinCount);

    switch (pPins->field_0x1FFC) {
    case 0:
        for (int i = 0; i < pPins->pinCount; i++) {
            if (fn_803248F0(pPins->ppPins[i]) &&
                !fn_8032498C(pPins->ppPins[i])) {
                fn_80324A54(reinterpret_cast<RPBowFlagSet*>(&status), i);
            }
        }
        break;
    }
    return status;
}

/**
 * @brief Counts the pins that are active and flagged
 */
extern "C" int fn_803248F8(RPBowPinList* pList) {
    int num = 0;
    for (int i = 0; i < pList->count; i++) {
        if (fn_803248F0(pList->ppPins[i]) && fn_8032498C(pList->ppPins[i])) {
            num++;
        }
    }

    return num;
}

extern "C" bool fn_80324548(void* /* pThis */, const nw4r::math::VEC3* pStart,
                            const nw4r::math::VEC3* pDir,
                            const nw4r::math::VEC3& rPoint, f32 margin);

/**
 * @brief Tells whether the front pins are on the left of the ball's path
 */
extern "C" bool fn_80324584(RPBowLane* pLane, const nw4r::math::VEC3* pStart,
                            const nw4r::math::VEC3* pDir, f32 margin) {
    nw4r::math::VEC3 target;
    f32 maxZ = -9999.0f;

    for (int i = 0; i < pLane->pinCount; i++) {
        if (fn_803248F0(pLane->pPinManager->pPinBodies[i]) &&
            maxZ < fn_803248E8(pLane->pPinManager->pPinBodies[i])->z) {
            maxZ = fn_803248E8(pLane->pPinManager->pPinBodies[i])->z;
        }
    }

    for (int i = 0; i < pLane->pinCount; i++) {
        if (fn_803248F0(pLane->pPinManager->pPinBodies[i]) &&
            maxZ == fn_803248E8(pLane->pPinManager->pPinBodies[i])->z) {
            int next = -1;
            for (int j = i + 1; j < pLane->pinCount; j++) {
                if (fn_803248F0(pLane->pPinManager->pPinBodies[j]) &&
                    maxZ == fn_803248E8(pLane->pPinManager->pPinBodies[j])->z) {
                    next = j;
                    break;
                }
            }

            int num = 0;
            for (int j = i + 1; j < pLane->pinCount; j++) {
                if (fn_803248F0(pLane->pPinManager->pPinBodies[j]) &&
                    maxZ == fn_803248E8(pLane->pPinManager->pPinBodies[j])->z) {
                    num++;
                }
            }

            bool isPair = num == 1 && next == i + 1;
            if (isPair) {
                target = (*fn_803248E8(pLane->pPinManager->pPinBodies[i]) +
                          *fn_803248E8(pLane->pPinManager->pPinBodies[next])) *
                         0.5f;
                break;
            }

            if (next == -1) {
                target = *fn_803248E8(pLane->pPinManager->pPinBodies[i]);
                break;
            }

            if (fn_80324548(
                    pLane, pStart, pDir,
                    (*fn_803248E8(pLane->pPinManager->pPinBodies[i]) +
                     *fn_803248E8(pLane->pPinManager->pPinBodies[next])) *
                        0.5f,
                    -margin)) {
                target = *fn_803248E8(pLane->pPinManager->pPinBodies[i]);
                break;
            }
        }
    }

    return fn_80324548(pLane, pStart, pDir, target, margin);
}

/**
 * @brief Tells whether a point passes left of a line
 */
extern "C" bool fn_80324548(void* /* pThis */, const nw4r::math::VEC3* pStart,
                 const nw4r::math::VEC3* pDir, const nw4r::math::VEC3& rPoint,
                 f32 margin) {
    f32 x = (rPoint.z - pStart->z) * (pDir->x / pDir->z);
    x += pStart->x;
    return x < rPoint.x + margin;
}

/**
 * @brief Sets the physics tuning to its defaults
 * @details The first five entries of both rows are cleared and then set again
 * below. The compiler drops most of the cleared values after scheduling, so
 * only three of the ten zero stores are left in the output.
 */
void RPBowLane::fn_80323F30() {
    std::memset(&gBowlingPhysicsData, 0, sizeof(BowlingPhysicsData));

    gBowlingPhysicsData.field_108 = 4.0f;
    gBowlingPhysicsData.field_10C = 0.004f;
    gBowlingPhysicsData.field_114 = 0.0001f;
    gBowlingPhysicsData.field_118 = 0.0f;
    gBowlingPhysicsData.field_11C = 0.3f;
    gBowlingPhysicsData.field_124 = 0.1f;
    gBowlingPhysicsData.field_128 = 0.0f;
    gBowlingPhysicsData.field_12C = 0.8f;
    gBowlingPhysicsData.field_120 = 0.1f;
    gBowlingPhysicsData.field_70 = -0.0055f;
    gBowlingPhysicsData.field_60 = 0.1f;
    gBowlingPhysicsData.field_64 = 0.6f;
    gBowlingPhysicsData.field_68 = 0.05f;
    gBowlingPhysicsData.field_6C = 0.5f;
    gBowlingPhysicsData.field_74 = 0.995f;
    gBowlingPhysicsData.field_78 = 0.99f;
    gBowlingPhysicsData.field_80 = 0.2f;
    gBowlingPhysicsData.field_84 = 1.5f;
    gBowlingPhysicsData.field_88 = 0.0f;
    gBowlingPhysicsData.field_94 = 0.15f;
    gBowlingPhysicsData.field_110 = 1.075f;
    gBowlingPhysicsData.field_8C = 3.9f;
    gBowlingPhysicsData.field_90 = 1.53f;
    gBowlingPhysicsData.field_7C = 3.0f;
    gBowlingPhysicsData.field_08 = 3.05f;
    gBowlingPhysicsData.field_0C = 2.642f;
    gBowlingPhysicsData.field_10 = -192.0f;
    gBowlingPhysicsData.field_5C = -193.0f;
    gBowlingPhysicsData.field_14 = 10.66f;
    gBowlingPhysicsData.field_18 = 182.88f;
    gBowlingPhysicsData.field_1C = 20.0f;
    gBowlingPhysicsData.field_20 = 1.2f;
    gBowlingPhysicsData.field_24 = 1.0f;
    gBowlingPhysicsData.field_28 = -208.6f;
    gBowlingPhysicsData.field_2C = -200.0f;
    gBowlingPhysicsData.field_30 = -120.0f;
    gBowlingPhysicsData.field_34 = 0.1f;
    gBowlingPhysicsData.field_38 = 0.3f;
    gBowlingPhysicsData.field_3C = 0.6f;
    gBowlingPhysicsData.field_40 = -210.0f;
    gBowlingPhysicsData.field_44 = 8.5f;
    gBowlingPhysicsData.field_48 = 7.6f;
    gBowlingPhysicsData.field_4C = 6.0f;
    gBowlingPhysicsData.field_50 = 11.0f;
    gBowlingPhysicsData.field_54 = -1.0f;
    gBowlingPhysicsData.field_58 = 3.5f;
    gBowlingPhysicsData.field_158 = 0.3f;
    gBowlingPhysicsData.field_15C = 0.45f;
    gBowlingPhysicsData.field_160 = 0.55f;
    gBowlingPhysicsData.field_164 = 0.62f;
    gBowlingPhysicsData.field_168 = 0.53f;
    gBowlingPhysicsData.field_16C = 0.5f;
    gBowlingPhysicsData.field_170 = 0.3f;
    gBowlingPhysicsData.field_174 = 0.32f;
    gBowlingPhysicsData.field_178 = 0.35f;
    gBowlingPhysicsData.field_17C = 0.3f;
    gBowlingPhysicsData.field_180 = 0.0f;
    gBowlingPhysicsData.field_184 = 0.35f;
    gBowlingPhysicsData.field_188 = 0.62f;
    gBowlingPhysicsData.field_18C = 0.65f;
    gBowlingPhysicsData.field_190 = 0.55f;
    gBowlingPhysicsData.field_194 = 0.35f;
    gBowlingPhysicsData.field_198 = 0.33f;
    gBowlingPhysicsData.field_19C = 0.37f;
    gBowlingPhysicsData.field_1A0 = 0.4f;
    gBowlingPhysicsData.field_1C4 = 0.4f;
    gBowlingPhysicsData.field_1C8 = 0.42f;
    gBowlingPhysicsData.field_1CC = 0.45f;
    gBowlingPhysicsData.field_1D0 = 0.45f;
    gBowlingPhysicsData.field_1D4 = 0.42f;
    gBowlingPhysicsData.field_1D8 = 0.42f;
    gBowlingPhysicsData.field_1DC = 0.4f;
    gBowlingPhysicsData.field_1E0 = 0.4f;
    gBowlingPhysicsData.field_1E4 = 1.0f;
    gBowlingPhysicsData.field_1E8 = 1.0f;
    gBowlingPhysicsData.field_1EC = 1.0f;
    gBowlingPhysicsData.field_1F0 = 1.0f;
    gBowlingPhysicsData.field_1F4 = 1.0f;
    gBowlingPhysicsData.field_1F8 = 1.0f;
    gBowlingPhysicsData.field_1FC = 1.0f;
    gBowlingPhysicsData.field_200 = 1.0f;
    gBowlingPhysicsData.field_F8 = 0.3f;
    gBowlingPhysicsData.field_98 = 0.002f;
    gBowlingPhysicsData.field_9C = 1.2f;
    gBowlingPhysicsData.field_A0 = 0.1f;
    gBowlingPhysicsData.field_A4 = 1.2f;
    gBowlingPhysicsData.field_E8 = 0.8f;
    gBowlingPhysicsData.field_EC = 0.0f;
    gBowlingPhysicsData.field_E0 = 0.5f;
    gBowlingPhysicsData.field_F0 = 0.3f;
    gBowlingPhysicsData.field_DC = 1.0f;
    gBowlingPhysicsData.field_D0 = 0.4f;
    gBowlingPhysicsData.field_D4 = 0.4f;
    gBowlingPhysicsData.field_D8 = 1.0f;
    gBowlingPhysicsData.field_FC = 0.3f;
    gBowlingPhysicsData.field_100 = 0.3f;
    gBowlingPhysicsData.field_E4 = 0.1f;
    gBowlingPhysicsData.field_BC = 0.35f;
    gBowlingPhysicsData.field_A8 = 1.9f;
    gBowlingPhysicsData.field_AC = 1.1f;
    gBowlingPhysicsData.field_B8 = 0.00015f;
    gBowlingPhysicsData.field_104 = 0.01f;
    gBowlingPhysicsData.field_B0 = 0.8f;
    gBowlingPhysicsData.field_B4 = 0.8f;
    gBowlingPhysicsData.field_C0 = 1.3f;
    gBowlingPhysicsData.field_C4 = 0.5f;
    gBowlingPhysicsData.field_C8 = 0.5f;
    gBowlingPhysicsData.field_F4 = 0.5f;
    gBowlingPhysicsData.field_CC = 0.6f;
    gBowlingPhysicsData.field_154 = 1.0f;
    gBowlingPhysicsData.field_204 = 0.001f;
    gBowlingPhysicsData.field_20C = gBowlingPhysicsData.field_204 / 120.0f;
    gBowlingPhysicsData.field_208 = 0.07f;
    gBowlingPhysicsData.field_210 = gBowlingPhysicsData.field_208 / 120.0f;
    gBowlingPhysicsData.field_214 = 0.014722f;
    gBowlingPhysicsData.field_218 = 0.27f;
    gBowlingPhysicsData.field_21C = 0.01f;
    gBowlingPhysicsData.field_220 = 0.3f;
    gBowlingPhysicsData.field_224 = 0.01f;
    gBowlingPhysicsData.field_228 = 0.1f;
    gBowlingPhysicsData.field_22C = 0.01f;
    gBowlingPhysicsData.field_230 = 0.1f;
    gBowlingPhysicsData.field_234 = 0.01f;
    gBowlingPhysicsData.field_238 = 0.3f;
    gBowlingPhysicsData.field_23C = 0.6f;
    gBowlingPhysicsData.field_244 = 1;
    gBowlingPhysicsData.field_245 = 1;
    gBowlingPhysicsData.field_246 = 1;
    gBowlingPhysicsData.field_247 = 1;
    reinterpret_cast<int&>(gBowlingPhysicsData.field_240) = 60;
    gBowlingPhysicsData.floats[0] = 0.0f;
    gBowlingPhysicsData.floats[10] = 0.0f;
    gBowlingPhysicsData.floats[1] = 0.0f;
    gBowlingPhysicsData.floats[11] = 0.0f;
    gBowlingPhysicsData.floats[2] = 0.0f;
    gBowlingPhysicsData.floats[12] = 0.0f;
    gBowlingPhysicsData.floats[3] = 0.0f;
    gBowlingPhysicsData.floats[13] = 0.0f;
    gBowlingPhysicsData.floats[4] = 0.0f;
    gBowlingPhysicsData.floats[14] = 0.0f;
    gBowlingPhysicsData.floats[5] = 0.02f;
    gBowlingPhysicsData.floats[15] = 0.02f;
    gBowlingPhysicsData.floats[6] = 0.03f;
    gBowlingPhysicsData.floats[16] = 0.03f;
    gBowlingPhysicsData.floats[7] = 0.03f;
    gBowlingPhysicsData.floats[17] = 0.03f;
    gBowlingPhysicsData.floats[8] = 0.01f;
    gBowlingPhysicsData.floats[18] = 0.01f;
    gBowlingPhysicsData.floats[9] = 0.01f;
    gBowlingPhysicsData.floats[19] = 0.01f;
    gBowlingPhysicsData.floats[0] = 0.007f;
    gBowlingPhysicsData.floats[10] = 0.007f;
    gBowlingPhysicsData.floats[1] = 0.007f;
    gBowlingPhysicsData.floats[11] = 0.007f;
    gBowlingPhysicsData.floats[2] = 0.007f;
    gBowlingPhysicsData.floats[12] = 0.007f;
    gBowlingPhysicsData.floats[3] = 0.008f;
    gBowlingPhysicsData.floats[13] = 0.008f;
    gBowlingPhysicsData.floats[4] = 0.009f;
    gBowlingPhysicsData.floats[14] = 0.009f;
    gBowlingPhysicsData.field_1A0 = 0.39999998f;
    gBowlingPhysicsData.field_130 = 0.9978f;
    gBowlingPhysicsData.field_134 = 0.9995f;
    reinterpret_cast<int&>(gBowlingPhysicsData.field_138) = 24;
    gBowlingPhysicsData.field_1A8 = 0.62f;
    gBowlingPhysicsData.field_1AC = 0.65f;
    gBowlingPhysicsData.field_1B0 = 0.55f;
    gBowlingPhysicsData.field_1B4 = 0.35f;
    gBowlingPhysicsData.field_1B8 = 0.33f;
    gBowlingPhysicsData.field_1BC = 0.37f;
    gBowlingPhysicsData.field_1A4 = 0.55f;
    gBowlingPhysicsData.field_1C0 = 0.8f;
    gBowlingPhysicsData.field_144 = 0.9982f;
    gBowlingPhysicsData.field_148 = 0.9995f;
    gBowlingPhysicsData.field_13C = 0.6f;
    gBowlingPhysicsData.field_14C = 0.9982f;
    gBowlingPhysicsData.field_150 = 0.9995f;
    gBowlingPhysicsData.field_140 = 1.15f;
    lbl_804BF9C8 = 0.5f;
    lbl_804BF9C0 = 0.05f;
    lbl_804BF9C4 = 0.1f;
    lbl_804BF9CC = 0.0f;
    gBowlingPhysicsData.field_2BC = -197.0f;
    gBowlingPhysicsData.field_2C0 = -197.0f;
    gBowlingPhysicsData.field_2C4 = -200.0f;
    gBowlingPhysicsData.field_2C8 = 1.7f;
    gBowlingPhysicsData.field_2CC = 0.8f;
    gBowlingPhysicsData.field_248 = 191.0f;
    gBowlingPhysicsData.field_24C = 192.0f;
    gBowlingPhysicsData.field_250 = 1.0f;
    gBowlingPhysicsData.field_254 = 0.0f;
    gBowlingPhysicsData.field_258 = 191.0f;
    gBowlingPhysicsData.field_25C = 192.0f;
    gBowlingPhysicsData.field_260 = 1.0f;
    gBowlingPhysicsData.field_264 = 0.0f;
    gBowlingPhysicsData.field_268 = 0.005f;
    gBowlingPhysicsData.flag_06 = 1;
    VF_0x18();
}

/**
 * @brief Copies the physics tuning into the throw state and every pin
 */
void RPBowLane::VF_0x18() {
    BowlingPhysicsData* pData = &gBowlingPhysicsData;

    throwContext.field_0x84 = (*pData).field_108;
    throwContext.field_0x88 = (*pData).field_10C;
    throwContext.field_0x8C = (*pData).field_110;
    throwContext.field_0x94 = (*pData).field_114;
    throwContext.field_0x98 = (*pData).field_118;
    reinterpret_cast<f32&>(throwContext.contact.field_00) = (*pData).field_11C;
    throwContext.contact.field_1C = (*pData).field_128;

    for (int i = 0; i < pinCount; i++) {
        fn_80323F28(reinterpret_cast<RPBowCamParams**>(pPinManager)[i], (*pData).field_74);
        fn_80323F20(reinterpret_cast<RPBowCamParams**>(pPinManager)[i], (*pData).field_78);
        fn_80323F18(reinterpret_cast<RPBowCamParams**>(pPinManager)[i], (*pData).field_7C);
        fn_80323F10(reinterpret_cast<RPBowCamParams**>(pPinManager)[i], (*pData).field_80);
    }

    if (unkPtr_0x18 != NULL) {
        fn_80323EC4(reinterpret_cast<u8*>(unkPtr_0x18),
                    reinterpret_cast<RPBowThrowRecord*>(&throwContext.field_0x80));
    }
}

/**
 * @brief Looks up two values from the tables for a distance
 */
void RPBowLane::fn_80323D0C(BowlingPhysicsData* bowlingPhysicsData,
                              float* out1, float* out2, float val) {
    f32 step = -192.0f;

    if (val > 0.0f) {
        *out1 = bowlingPhysicsData->floats[0];
        *out2 = bowlingPhysicsData->floats[10];
    }

    if (val > 0.0f || val < step) {
        *out1 = 0.0f;
        *out2 = 0.0f;
    } else {
        f32 t = 9.0f * (val / step);
        int idx = (int)t;
        f32 frac = t - idx;
        f32* p0 = &bowlingPhysicsData->floats[idx];
        f32* p1 = &bowlingPhysicsData->floats[idx + 1];
        *out1 = frac * (p1[0] - p0[0]) + p0[0];
        *out2 = frac * (p1[10] - p0[10]) + p0[10];
    }
}

/**
 * @brief Draws the lane's friction tables as colored strips
 */
void RPBowLane::fn_80323A60(BowlingPhysicsData* pData) {
    if (!pData->flag_03) {
        return;
    }

    f32 max = 0.0f;
    for (int i = 0; i < 10; i++) {
        if (pData->floats[i] > max) {
            max = pData->floats[i];
        }
        if (pData->floats[i + 10] > max) {
            max = pData->floats[i + 10];
        }
    }

    f32 scale = 250.0f / max;
    for (int i = 0; i < 32; i++) {
        f32 z0 = i / 32.0f * pData->field_10;
        f32 z1 = (i + 1) / 32.0f * pData->field_10;
        f32 value0;
        f32 value1;
        fn_80323D0C(pData, &value0, &value1, z0);

        int red = static_cast<int>(value0 * scale);
        int green = static_cast<int>(value1 * scale);

        fn_801C3AD0(0xFF000000 | red << 16, 4, 1);
        fn_80323D08(-3.0f, 0.1f, z0);
        fn_80323D08(-1.0f, 0.1f, z0);
        fn_80323D08(-3.0f, 0.1f, z1);
        fn_80323D08(-1.0f, 0.1f, z1);
        fn_80323D04();

        fn_801C3AD0(0xFF000000 | green << 8, 4, 1);
        fn_80323D08(1.0f, 0.1f, z0);
        fn_80323D08(3.0f, 0.1f, z0);
        fn_80323D08(1.0f, 0.1f, z1);
        fn_80323D08(3.0f, 0.1f, z1);
        fn_80323D04();
    }
}

/**
 * @brief Builds the sloped triangles behind the pins
 */
extern "C" void fn_80323790() {
    f32 w = 10.0f * gBowlingPhysicsData.field_14;
    BowlingPhysicsData* pData = &gBowlingPhysicsData;
    f32 vertices[4][3][3] = {
        {{-w, pData->field_2C8, pData->field_2C0},
         {w, 10.0f, pData->field_2BC},
         {-w, 10.0f, pData->field_2BC}},
        {{w, 10.0f, pData->field_2BC},
         {-w, pData->field_2C8, pData->field_2C0},
         {w, pData->field_2C8, pData->field_2C0}},
        {{-w, pData->field_2CC, pData->field_2C4},
         {w, pData->field_2C8, pData->field_2C0},
         {-w, pData->field_2C8, pData->field_2C0}},
        {{w, pData->field_2C8, pData->field_2C0},
         {-w, pData->field_2CC, pData->field_2C4},
         {w, pData->field_2CC, pData->field_2C4}},
    };

    for (int i = 0; i < 4; i++) {
        RPBowWallTriangle* pTri = &lbl_804AA0B8[i];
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
        fn_80323A00(reinterpret_cast<Vec*>(&pTri->normal),
                    reinterpret_cast<Vec*>(&pTri->normal));
        nw4r::math::VEC3Cross(&pTri->edge[0], &edge01, &pTri->normal);
        nw4r::math::VEC3Cross(&pTri->edge[1], &edge12, &pTri->normal);
        nw4r::math::VEC3Cross(&pTri->edge[2], &edge20, &pTri->normal);
        fn_80323A00(reinterpret_cast<Vec*>(&pTri->edge[0]),
                    reinterpret_cast<Vec*>(&pTri->edge[0]));
        fn_80323A00(reinterpret_cast<Vec*>(&pTri->edge[1]),
                    reinterpret_cast<Vec*>(&pTri->edge[1]));
        fn_80323A00(reinterpret_cast<Vec*>(&pTri->edge[2]),
                    reinterpret_cast<Vec*>(&pTri->edge[2]));

        nw4r::math::VEC3 edge10 = pTri->vertex[0] - pTri->vertex[1];
        pTri->edgeBias = -nw4r::math::VEC3Dot(&edge10, &pTri->edge[1]);
    }
}

/**
 * @brief Tells whether a point is outside the zone's inner box
 */
extern "C" bool fn_80323734(void* /* pThis */, const nw4r::math::VEC3* pPos,
                            const RPBowZone* pZone) {
    if (pPos->z < pZone->minZ) {
        return false;
    }

    if (pPos->x > pZone->minX && pPos->x < pZone->maxX &&
        pPos->z > pZone->innerMinZ && pPos->z < pZone->innerMaxZ) {
        return false;
    }

    return true;
}
