#include <Pack/RPSports/RPBowScene/RPBowLane.h>

#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>

#include <Pack/RPAudio.h>

#include <cstring>

// NOTE: No official symbols exist for this unit. It holds the lane context
// and many small accessors of the lane, pin and ball classes. Names are
// guesses.
// TODO: Only the small accessors are decompiled. Classes that are not
// identified use local overlay structs.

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

// Twelve words copied as one block
struct RPBowBlock30 {
    u32 words[12];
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

// Work buffer for the lane physics, and the pointer to it
extern "C" u32 lbl_804AA218[0x12000 / 4];
extern "C" u32* lbl_804BF9B8;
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
    nw4r::math::VEC3 pos;  // at 0xC
    f32 value18;           // at 0x18
    f32 value1C;           // at 0x1C
};

// A saved copy of a physics body's motion state
struct RPBowBodySnapshot {
    RPBowThrowRecord record;   // at 0x0
    u8 mtxA[0x30];             // at 0x20
    u8 mtxB[0x30];             // at 0x50
    nw4r::math::VEC3 vecE0;    // at 0x80
    f32 valueEC;               // at 0x8C
    nw4r::math::VEC3 vecF0;    // at 0x90
    nw4r::math::VEC3 vecs[6];  // at 0x9C
    f32 value58;               // at 0xE4
};

// The same fields where they sit in the body
struct RPBowBodyMotion {
    u8 _00[0x10];
    nw4r::math::VEC3 vecs[6];  // at 0x10
    f32 value58;               // at 0x58
    u8 _5C[0x4];
    RPBowThrowRecord record;   // at 0x60
    u8 mtxA[0x30];             // at 0x80
    u8 mtxB[0x30];             // at 0xB0
    nw4r::math::VEC3 vecE0;    // at 0xE0
    f32 valueEC;               // at 0xEC
    nw4r::math::VEC3 vecF0;    // at 0xF0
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

extern "C" void fn_803256C4(void* pLane, BowlingPhysicsData* pData);

/**
 * @brief Runs the lane update once the pin setter allows it
 */
void RPBowLane::fn_80327218() {
    if (updatePinSetter()) {
        ::fn_803256C4(this, &gBowlingPhysicsData);
    }
}

int RPBowLane::fn_80324B10() {
    return throwContext.field_0x58;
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

extern "C" void fn_80323F28(RPBowCamParams* p, f32 value);
extern "C" void fn_80323F20(RPBowCamParams* p, f32 value);
extern "C" void fn_80323F18(RPBowCamParams* p, f32 value);
extern "C" void fn_80323F10(RPBowCamParams* p, f32 value);
extern "C" void fn_80323EC4(u8* p, const RPBowThrowRecord* pSrc);

#pragma push
#pragma dont_inline on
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
    throwContext.field_0x60 = (*pData).field_11C;
    throwContext.field_0x7C = (*pData).field_128;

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
#pragma pop

extern "C" void fn_8032781C(RPBowLane* pLane);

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

extern "C" {

/**
 * @brief Takes a block from the physics work buffer
 * @details Sizes round up to the next multiple of 32 bytes.
 */
u32* fn_80327E24(int size) {
    u32* pBlock = lbl_804BF9B8;
    lbl_804BF9B8 = pBlock + ((size / 32 + 1) * 32) / 4;
    return pBlock;
}

RPBowBlock30* fn_80325638(RPBowBlock30* pDst, const RPBowBlock30* pSrc) {
    *pDst = *pSrc;
    return pDst;
}

RPBowBlock30* fn_80326860(RPBowBlock30* pDst, const RPBowBlock30* pSrc) {
    *pDst = *pSrc;
    return pDst;
}

void fn_80327E50() {
    lbl_804BF9B8 = lbl_804AA218;
}

u8* fn_80327200(u8* p) {
    return p + 0x60;
}

#pragma push
#pragma dont_inline on
void* fn_80325608(void* pDst, const void* pSrc) {
    fn_80325638(static_cast<RPBowBlock30*>(pDst),
                static_cast<const RPBowBlock30*>(pSrc));
    return pDst;
}
#pragma pop

#pragma push
#pragma dont_inline on
void fn_8032680C(u8* p, const void* pSrc) {
    fn_80325608(p + 0x138, pSrc);
}
#pragma pop

u8* fn_80326804(u8* p) {
    return p + 0x4;
}

u8* fn_803256BC(u8* p) {
    return p + 0xE0;
}

void fn_803250BC(nw4r::math::VEC3* pDst, const nw4r::math::VEC3* pSrc);

#pragma push
#pragma dont_inline on
void fn_803250B4(u8* p, const nw4r::math::VEC3* pSrc) {
    fn_803250BC(reinterpret_cast<nw4r::math::VEC3*>(p + 0xE0), pSrc);
}
#pragma pop

void fn_80323ECC(RPBowThrowRecord* pDst, const RPBowThrowRecord* pSrc) {
    pDst->id = pSrc->id;
    pDst->values[0] = pSrc->values[0];
    pDst->values[1] = pSrc->values[1];
    pDst->values[2] = pSrc->values[2];
    pDst->values[3] = pSrc->values[3];
    pDst->values[4] = pSrc->values[4];
    pDst->values[5] = pSrc->values[5];
    pDst->values[6] = pSrc->values[6];
}

#pragma push
#pragma dont_inline on
void fn_80323EC4(u8* p, const RPBowThrowRecord* pSrc) {
    fn_80323ECC(reinterpret_cast<RPBowThrowRecord*>(p + 0x60), pSrc);
}
#pragma pop

void* fn_80326A34(void* pDst, const void* pSrc);

#pragma push
#pragma dont_inline on
/**
 * @brief Saves a body's motion state
 */
void fn_80327054(RPBowBodyMotion* pBody, RPBowBodySnapshot* pOut) {
    fn_80323ECC(&pOut->record, &pBody->record);
    fn_80326A34(pOut->mtxA, pBody->mtxA);
    fn_80326A34(pOut->mtxB, pBody->mtxB);
    fn_803250BC(&pOut->vecE0, &pBody->vecE0);
    pOut->valueEC = pBody->valueEC;
    fn_803250BC(&pOut->vecF0, &pBody->vecF0);
    fn_803250BC(&pOut->vecs[0], &pBody->vecs[0]);
    fn_803250BC(&pOut->vecs[1], &pBody->vecs[1]);
    fn_803250BC(&pOut->vecs[2], &pBody->vecs[2]);
    fn_803250BC(&pOut->vecs[3], &pBody->vecs[3]);
    fn_803250BC(&pOut->vecs[4], &pBody->vecs[4]);
    fn_803250BC(&pOut->vecs[5], &pBody->vecs[5]);
    pOut->value58 = pBody->value58;
}

/**
 * @brief Restores a body's motion state
 */
void fn_80326970(RPBowBodyMotion* pBody, const RPBowBodySnapshot* pIn) {
    fn_80323ECC(&pBody->record, &pIn->record);
    fn_80326A34(pBody->mtxA, pIn->mtxA);
    fn_80326A34(pBody->mtxB, pIn->mtxB);
    fn_803250BC(&pBody->vecE0, &pIn->vecE0);
    pBody->valueEC = pIn->valueEC;
    fn_803250BC(&pBody->vecF0, &pIn->vecF0);
    fn_803250BC(&pBody->vecs[0], &pIn->vecs[0]);
    fn_803250BC(&pBody->vecs[1], &pIn->vecs[1]);
    fn_803250BC(&pBody->vecs[2], &pIn->vecs[2]);
    fn_803250BC(&pBody->vecs[3], &pIn->vecs[3]);
    fn_803250BC(&pBody->vecs[4], &pIn->vecs[4]);
    fn_803250BC(&pBody->vecs[5], &pIn->vecs[5]);
    pBody->value58 = pIn->value58;
}
#pragma pop

/**
 * @brief Records into the next slot of the ring
 */
void fn_8032725C(RPBowRecorderRing* pRing, void* pSource) {
    pRing->slots[pRing->next]->Prepare();
    pRing->slots[pRing->next]->Reset();
    pRing->slots[pRing->next]->Record(pSource);
    pRing->slots[pRing->next]->Finish();

    if (++pRing->next >= 16) {
        pRing->next = 0;
    }
}

void fn_80323D08(f32 x, f32 y, f32 z) {
    fn_801C3ABC(x, y, z);
}

void fn_80323D04() {
    fn_801C3AB8();
}

RPSndAudioMgr* fn_80327E18() {
    return RPSndAudioMgr::GetInstance();
}

void* fn_80327E10(RPBowMisc* p) {
    return p->field_0x5A4;
}

RPBowRecord28* fn_80327E04(RPBowRecord28* pRecords, int idx) {
    return &pRecords[idx];
}

void fn_80327798(RPBowRange6* p, f32 a, f32 b, f32 c, f32 d, f32 e, f32 f) {
    p->values[0] = a;
    p->values[1] = b;
    p->values[2] = c;
    p->values[3] = d;
    p->values[4] = e;
    p->values[5] = f;
}

bool fn_80327504(const RPBowFlagSet* pSet, int idx) {
    return pSet->words[idx / 30] & (1 << (idx % 30));
}

void fn_803274A4(RPBowIdQuad* pDst, const RPBowIdQuad* pSrc) {
    *pDst = *pSrc;
}

void fn_80327210(RPBowMisc* p, int value) {
    p->field_0x80 = value;
}

int fn_80327208(RPBowMisc* p) {
    return p->field_0x2B0;
}

nw4r::math::VEC3 fn_803271E4(const nw4r::math::VEC3* pSrc) {
    return *pSrc;
}

PhysicsBody* fn_80326D1C(PhysicsBody* pDst, const PhysicsBody* pSrc) {
    *pDst = *pSrc;
    return pDst;
}

#pragma push
#pragma dont_inline on
void* fn_80326A34(void* pDst, const void* pSrc) {
    fn_80326A64(static_cast<f32*>(pDst), (f32*)pSrc);
    return pDst;
}
#pragma pop

Vec* fn_80323A58(Vec* p);
Vec* fn_80323A5C(Vec* p);
void fn_803250BC(nw4r::math::VEC3* pDst, const nw4r::math::VEC3* pSrc);
int* fn_80326AE4(int* pArray, int idx);
f32 fn_80326AD8(f32* pArray, int idx);

#pragma push
#pragma dont_inline on
/**
 * @brief Writes the normalized source into the destination
 */
Vec* fn_80323A00(Vec* pDst, Vec* pSrc) {
    Vec* pOut = fn_80323A58(pDst);
    PSVECNormalize(fn_80323A5C(pSrc), pOut);
    return pDst;
}

// A pointer to a 3x4 matrix
typedef f32 (*RPBowMtxPtr)[4];

RPBowMtxPtr fn_8032685C(RPBowMtxPtr p);
// Multiplies a vector by a matrix (in RPUtility)
void fn_801C3250(void* pOut, const void* pMtx, const void* pVec);

/**
 * @brief Resets a matrix to identity
 */
RPBowMtxPtr fn_803274D0(RPBowMtxPtr p) {
    PSMTXIdentity(fn_8032685C(p));
    return p;
}

/**
 * @brief Transforms the body's offset vector by its matrix
 */
void fn_803271D4(void* pOut, u8* pBody) {
    fn_801C3250(pOut, pBody + 0x80, pBody + 0xE0);
}

/**
 * @brief Gets the length of a vector
 */
f32 fn_803255E4(Vec* p) {
    return PSVECMag(fn_80323A5C(p));
}

/**
 * @brief Gets an absolute value
 */
f32 fn_80327E20(f32 x) {
    return fabsf(x);
}

/**
 * @brief Copies a throw sample
 */
RPBowThrowSample* fn_80326FE8(RPBowThrowSample* pDst,
                              const RPBowThrowSample* pSrc) {
    pDst->id = pSrc->id;
    pDst->value4 = pSrc->value4;
    pDst->value8 = pSrc->value8;
    fn_803250BC(&pDst->pos, &pSrc->pos);
    pDst->value18 = pSrc->value18;
    pDst->value1C = pSrc->value1C;
    return pDst;
}

/**
 * @brief Copies twelve floats one by one
 */
void fn_80326A64(f32* pDst, f32* pSrc) {
    for (int i = 0; i < 12; i++) {
        *reinterpret_cast<f32*>(fn_80326AE4(reinterpret_cast<int*>(pDst), i)) =
            fn_80326AD8(pSrc, i);
    }
}
#pragma pop

int* fn_80326AE4(int* pArray, int idx) {
    return &pArray[idx];
}

f32 fn_80326AD8(f32* pArray, int idx) {
    return pArray[idx];
}

void fn_80326958(RPBowResetPair* p) {
    p->field_0x40 = 0;
    p->field_0x3C = 0;
    p->field_0x48 = 0.0f;
}

void fn_803268EC(PinPhysicsBody* pBody, bool value) {
    pBody->unkFlag_0x250 = value;
}

nw4r::math::MTX34* fn_803268E4(PinPhysicsBody* pBody) {
    return &pBody->restMtx;
}

RPBowMtxPtr fn_8032685C(RPBowMtxPtr p) {
    return p;
}

void fn_803267FC(PinPhysicsBody* pBody, bool value) {
    pBody->isActive = value;
}

u8 fn_803267F4(PinPhysicsBody* pBody) {
    return pBody->flag_0x290;
}

u8 fn_803267EC(PinPhysicsBody* pBody) {
    return pBody->flag_0x29C;
}

void fn_803267D8(PinPhysicsBody* pBody, f32 a, f32 b, f32 c, f32 d) {
    pBody->field_0x27C = a;
    pBody->field_0x280 = b;
    pBody->field_0x284 = c;
    pBody->field_0x288 = d;
}

u8 fn_803267D0(RPBowMisc* p) {
    return p->field_0x2A8;
}

void* fn_803267C0(PinPhysicsBody* pBody) {
    return pBody->unkPtr_0x2A0;
}

void fn_803250BC(nw4r::math::VEC3* pDst, const nw4r::math::VEC3* pSrc) {
    pDst->x = pSrc->x;
    pDst->y = pSrc->y;
    pDst->z = pSrc->z;
}

void fn_80324AF4(RPBowIdQuad* p, int extra);
bool fn_803248F0(PinPhysicsBody* pBody);
bool fn_8032498C(PinPhysicsBody* pBody);

#pragma push
#pragma dont_inline on
/**
 * @brief Counts the pins that are active and flagged
 */
int fn_803248F8(RPBowPinList* pList) {
    int num = 0;
    for (int i = 0; i < pList->count; i++) {
        if (fn_803248F0(pList->ppPins[i]) && fn_8032498C(pList->ppPins[i])) {
            num++;
        }
    }

    return num;
}
#pragma pop

/**
 * @brief Sets one flag
 */
void fn_80324A54(RPBowFlagSet* pSet, int idx) {
    pSet->words[idx / 30] |= 1 << (idx % 30);
}

/**
 * @brief Tells whether a point passes left of a line
 */
bool fn_80324548(void* /* pThis */, const nw4r::math::VEC3* pStart,
                 const nw4r::math::VEC3* pDir, const nw4r::math::VEC3* pPoint,
                 f32 margin) {
    f32 x = (pPoint->z - pStart->z) * (pDir->x / pDir->z);
    x += pStart->x;
    return x < pPoint->x + margin;
}

#pragma push
#pragma dont_inline on
RPBowIdQuad::RPBowIdQuad() {
    fn_80324AF4(this, 10);
}
#pragma pop

void fn_80324AF4(RPBowIdQuad* p, int extra) {
    p->extra = extra;
    p->ids[3] = -1;
    p->ids[2] = -1;
    p->ids[1] = -1;
    p->ids[0] = -1;
}

void fn_80324AA8(RPBowIdQuad* p) {
    p->ids[3] = 0;
    p->ids[2] = 0;
    p->ids[1] = 0;
    p->ids[0] = 0;
}

void fn_80324AA0(RPBowIdQuad* p, int extra) {
    p->extra = extra;
}

#pragma push
#pragma dont_inline on
/**
 * @brief Resets the lane's pins to a full rack
 */
void fn_8032781C(RPBowLane* pLane) {
    RPBowIdQuad status;
    pLane->fn_80327330(reinterpret_cast<PinStatus*>(&status));
}
#pragma pop

bool fn_8032498C(PinPhysicsBody* pBody) {
    return pBody->unkFlag_0x250;
}

bool fn_803248F0(PinPhysicsBody* pBody) {
    return pBody->isActive;
}

nw4r::math::VEC3* fn_803248E8(PinPhysicsBody* pBody) {
    return &pBody->field_0xFC;
}

void fn_80323F28(RPBowCamParams* p, f32 value) {
    p->field_0x58 = value;
}

void fn_80323F20(RPBowCamParams* p, f32 value) {
    p->field_0xEC = value;
}

void fn_80323F18(RPBowCamParams* p, f32 value) {
    p->field_0xF4 = value;
}

void fn_80323F10(RPBowCamParams* p, f32 value) {
    p->field_0xF0 = value;
}

Vec* fn_80323A5C(Vec* p) {
    return p;
}

Vec* fn_80323A58(Vec* p) {
    return p;
}

} // extern "C"

extern "C" void fn_80329350(LaneBvhData* pBvh);
extern "C" void fn_80329658(PinPhysicsBody* pBody, bool flag0, bool flag1,
                            bool flag2);
extern "C" void fn_801C3AD0(u32 color, int arg1, int arg2);

// The original calls fn_803248F0 here instead of inlining it
#pragma push
#pragma dont_inline on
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

        pPinManager->pPinBodies[i]->VF_0x0C();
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
#pragma pop

// The lane fields read by the pin status refresh
struct RPBowPinLane {
    u8 _00[0x4];
    PinPhysicsBody** ppPins; // at 0x4
    u8 _08[0xC];
    int pinCount;            // at 0x14
    u8 _18[0x1FE4];
    int field_0x1FFC;        // at 0x1FFC
};

#pragma push
#pragma dont_inline on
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
#pragma pop

f32 RPBowLane::VF_0x14() {
    return gBowlingPhysicsData.field_90;
}

void RPBowLane::VF_0x44() {}

void RPBowLane::VF_0x48() {}

int RPBowLane::VF_0x4C() {
    return 0;
}
