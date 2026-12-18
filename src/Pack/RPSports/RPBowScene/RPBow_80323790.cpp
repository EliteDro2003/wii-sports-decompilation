#include <Pack/RPSports/RPBowScene/bowling.h>

#include <Pack/RPAudio.h>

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

struct RPBowRecord28 {
    u8 data[0x28];
};

extern "C" void fn_801C3AB8(void* p);
extern "C" void fn_801C3ABC(void* p);
extern "C" void* fn_80325638(void* p);

// Work buffer for the lane physics, and the pointer to it
extern "C" u32 lbl_804AA218[0x12000 / 4];
extern "C" u32* lbl_804BF9B8;
extern "C" void fn_80326A64(void* p);

// A bit set that stores 30 flags per word
struct RPBowFlagSet {
    u32 words[4]; // at 0x0
    int count;    // at 0x10
};

struct RPBowThrowRecord {
    int id;          // at 0x0
    f32 values[7];   // at 0x4
};

extern "C" void fn_803256C4(void* pLane, BowlingPhysicsData* pData);

/**
 * @brief Runs the lane update once the pin setter allows it
 */
void LaneContext::fn_80327218() {
    if (UpdatePinSetter()) {
        ::fn_803256C4(this, &gBowlingPhysicsData);
    }
}

int LaneContext::fn_80324B10() {
    return throwContext.field_0x58;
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

void fn_80327E50() {
    lbl_804BF9B8 = lbl_804AA218;
}

u8* fn_80327200(u8* p) {
    return p + 0x60;
}

void* fn_80325608(void* p) {
    fn_80325638(p);
    return p;
}

#pragma push
#pragma dont_inline on
void fn_8032680C(u8* p) {
    fn_80325608(p + 0x138);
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

void fn_80323D08(void* p) {
    fn_801C3ABC(p);
}

void fn_80323D04(void* p) {
    fn_801C3AB8(p);
}

f32 fn_80327E60() {
    return gBowlingPhysicsData.field_90;
}

RPSndAudioMgr* fn_80327E18() {
    return RPSndAudioMgr::instance();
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

void fn_80326AF0() {}

PhysicsBody* fn_80326D1C(PhysicsBody* pDst, const PhysicsBody* pSrc) {
    *pDst = *pSrc;
    return pDst;
}

#pragma push
#pragma dont_inline on
void* fn_80326A34(void* p) {
    fn_80326A64(p);
    return p;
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

void fn_80326954() {}

void fn_803268EC(PinPhysicsBody* pBody, u8 value) {
    pBody->unkFlag_0x250 = value;
}

nw4r::math::VEC3* fn_803268E4(PinPhysicsBody* pBody) {
    return &pBody->unkVec_0x108;
}

void fn_8032685C() {}

void fn_803267FC(PinPhysicsBody* pBody, u8 value) {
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

int fn_803267C8() {
    return 0;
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
    f32 slope = pDir->x / pDir->z;
    f32 x = (pPoint->z - pStart->z) * slope;
    x += pStart->x;
    return x < pPoint->x + margin;
}

#pragma push
#pragma dont_inline on
RPBowIdQuad* fn_80324AC0(RPBowIdQuad* p) {
    fn_80324AF4(p, 10);
    return p;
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

u8 fn_8032498C(PinPhysicsBody* pBody) {
    return pBody->unkFlag_0x250;
}

u8 fn_803248F0(PinPhysicsBody* pBody) {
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

void fn_80323A5C() {}

void fn_80323A58() {}

} // extern "C"
