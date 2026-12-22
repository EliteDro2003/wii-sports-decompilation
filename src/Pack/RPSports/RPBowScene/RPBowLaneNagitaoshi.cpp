#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneCollision.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>
#include <Pack/RPUtility/RPSportsUtlModelRigid.h>
#include <Pack/RPUtility/RPUtlRandom.h>

#include <egg/gfxe.h>

#include <cmath>

// NOTE: No official symbols exist for this unit. Names are guesses.
// The functions are in reverse order: the compiler emits them last to first.

// The Power Throws copy of the physics tuning (defined in
// RPBowSequenceNagitaoshi)
extern "C" BowlingPhysicsData lbl_804BCE80;

extern "C" {
void fn_801C3AB8();
void fn_801C3ABC(f32 x, f32 y, f32 z);
void fn_801C3AD0(u32 color, int arg1, int arg2);
void fn_803256C4(void* pLane, BowlingPhysicsData* pData);
void fn_80329350(LaneBvhData* pBvh);
extern f32 lbl_804BF9C0;
void fn_80329E04(PinPhysicsBody* pBody);
void fn_80329658(PinPhysicsBody* pBody, bool flag0, bool flag1, bool flag2);
void fn_8032A7E4(PinPhysicsBody* pBody, const nw4r::math::VEC3* pPos,
                 f32 param168, f32 param16C, void* p258, void* p260,
                 void* p254, f32 param294, void* p25C);
}

// BowlingPhysicsData with its arrays grouped. The assignment below only gives
// the original copy with the arrays in place, and the shared struct still has
// them as single members.
struct RPBowPhysicsArrays {
    u8 flag_00;
    u8 flag_01;
    u8 flag_02;
    u8 flag_03;
    u8 flag_04;
    u8 flag_05;
    u8 flag_06;
    f32 field_08;
    f32 field_0C;
    f32 field_10;
    f32 field_14;
    f32 field_18;
    f32 field_1C;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2C;
    f32 field_30;
    f32 field_34;
    f32 field_38;
    f32 field_3C;
    f32 field_40;
    f32 field_44;
    f32 field_48;
    f32 field_4C;
    f32 field_50;
    f32 field_54;
    f32 field_58;
    f32 field_5C;
    f32 field_60;
    f32 field_64;
    f32 field_68;
    f32 field_6C;
    f32 field_70;
    f32 field_74;
    f32 field_78;
    f32 field_7C;
    f32 field_80;
    f32 field_84;
    f32 field_88;
    f32 field_8C;
    f32 field_90;
    f32 field_94;
    f32 field_98;
    f32 field_9C;
    f32 field_A0;
    f32 field_A4;
    f32 field_A8;
    f32 field_AC;
    f32 field_B0;
    f32 field_B4;
    f32 field_B8;
    f32 field_BC;
    f32 field_C0;
    f32 field_C4;
    f32 field_C8;
    f32 field_CC;
    f32 field_D0;
    f32 field_D4;
    f32 field_D8;
    f32 field_DC;
    f32 field_E0;
    f32 field_E4;
    f32 field_E8;
    f32 field_EC;
    f32 field_F0;
    f32 field_F4;
    f32 field_F8;
    f32 field_FC;
    f32 field_100;
    f32 field_104;
    f32 field_108;
    f32 field_10C;
    f32 field_110;
    f32 field_114;
    f32 field_118;
    f32 field_11C;
    f32 field_120;
    f32 field_124;
    f32 field_128;
    f32 field_12C;
    f32 field_130;
    f32 field_134;
    int field_138;
    f32 field_13C;
    f32 field_140;
    f32 field_144;
    f32 field_148;
    f32 field_14C;
    f32 field_150;
    f32 field_154;
    f32 field_158[11];
    f32 field_184[8];
    f32 field_1A4[8];
    f32 field_1C4[16];
    f32 field_204;
    f32 field_208;
    f32 field_20C;
    f32 field_210;
    f32 field_214;
    f32 field_218;
    f32 field_21C;
    f32 field_220;
    f32 field_224;
    f32 field_228;
    f32 field_22C;
    f32 field_230;
    f32 field_234;
    f32 field_238;
    f32 field_23C;
    int field_240;
    u8 field_244;
    u8 field_245;
    u8 field_246;
    u8 field_247;
    f32 field_248;
    f32 field_24C;
    f32 field_250;
    f32 field_254;
    f32 field_258;
    f32 field_25C;
    f32 field_260;
    f32 field_264;
    f32 field_268;
    f32 field_26C[10];
    f32 field_294[10];
    f32 field_2BC;
    f32 field_2C0;
    f32 field_2C4;
    f32 field_2C8;
    f32 field_2CC;
};

/**
 * @brief Gets the number of frames to wait before the next ball
 */
int RPBowLaneNagitaoshi::VF_0x4C() {
    if (field_0x29D8) {
        return field_0x20E0 + 200;
    }

    return field_0x20DC + 200;
}

void RPBowLaneNagitaoshi::VF_0x2C(PinPhysicsBody*, BowlingPhysicsData*,
                                  ThrowContext*, nw4r::math::MTX34*,
                                  nw4r::math::MTX34*, nw4r::math::MTX34*) {}

RPBowLaneNagitaoshi::~RPBowLaneNagitaoshi() {}

/**
 * @brief Sets up the lane and its copy of the physics tuning
 */
extern "C" void fn_8033AC68(RPBowLaneNagitaoshi* pLane,
                            RPBowPinsetter* pPinSetter) {
    pLane->fn_80327858(1, 91, 0.0f, pPinSetter);

    pLane->field_0x2080 = 3.05f;
    pLane->field_0x2084 = 2.642f;
    pLane->field_0x2088 = 0;
    pLane->field_0x2090 = 10.0f;
    pLane->field_0x208C = 2.0f;
    pLane->field_0x2094 = 2.0f;
    pLane->field_0x2098 = 0.2f;
    pLane->field_0x209C = 60.0f;
    pLane->field_0x20A4 = 1.0f;
    pLane->field_0x20A0 = 3.44131f;
    pLane->field_0x20A8 = 0;
    pLane->field_0x20AC = -0.4f;
    pLane->field_0x20B0 = 1.4f;
    pLane->field_0x20B4 = 0.001f;
    pLane->field_0x20D0 = -326.0f;
    pLane->field_0x20CC = 3.0f;
    pLane->field_0x20D4 = 0.015f;
    pLane->field_0x20D8 = 0.3f;
    pLane->field_0x20DC = 280;
    pLane->field_0x20E0 = 540;
    pLane->field_0x20E4 = 20.9f;
    pLane->field_0x20E8 = 4.0f;
    pLane->field_0x20EC = -340.0f;
    pLane->field_0x20F0 = 0.3f;
    GXColor* pColor = &pLane->field_0x20F4;
    pColor->r = 150;
    pColor->g = 0;
    pColor->b = 0;
    pColor->a = 255;
    pLane->field_0x20B8 = 0.01f;
    pLane->field_0x20BC = 0.5f;
    pLane->field_0x20C0 = 0.18f;
    pLane->field_0x20C4 = 1.0f;
    pLane->field_0x20C8 = -260.0f;

    BowlingPhysicsData* pData = &lbl_804BCE80;
    reinterpret_cast<RPBowPhysicsArrays&>(lbl_804BCE80) =
        reinterpret_cast<const RPBowPhysicsArrays&>(gBowlingPhysicsData);
    *reinterpret_cast<int*>(&pData->field_138) = 30;
    pData->field_158 = 0.0f;
    pData->field_10 = -330.0f;
    pData->field_40 = -400.0f;
    pData->field_BC = 0.6f;
    pData->field_20C = 0.0f;
    pData->field_210 = 0.0f;
    pData->field_204 *= 0.5f;
    pData->field_208 *= 0.5f;
    pData->field_B8 = 0.00005f;
    pData->field_70 = -0.004f;
    pLane->field_0x294C = 0;
}

// The shape of a wall before it is scaled: a box one unit deep
static const f32 sWallVertices[12][3][3] = {
    {{-1.0f, -1.0f, 0.0f}, {1.0f, -1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}},
    {{-1.0f, -1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {-1.0f, 1.0f, 0.0f}},
    {{-1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, -1.0f}},
    {{-1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, -1.0f}, {-1.0f, 1.0f, -1.0f}},
    {{-1.0f, 1.0f, -1.0f}, {1.0f, 1.0f, -1.0f}, {1.0f, -1.0f, -1.0f}},
    {{-1.0f, 1.0f, -1.0f}, {1.0f, -1.0f, -1.0f}, {-1.0f, -1.0f, -1.0f}},
    {{-1.0f, -1.0f, -1.0f}, {1.0f, -1.0f, -1.0f}, {1.0f, -1.0f, 0.0f}},
    {{-1.0f, -1.0f, -1.0f}, {1.0f, -1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}},
    {{1.0f, -1.0f, 0.0f}, {1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, -1.0f}},
    {{1.0f, -1.0f, 0.0f}, {1.0f, 1.0f, -1.0f}, {1.0f, 1.0f, 0.0f}},
    {{-1.0f, -1.0f, -1.0f}, {-1.0f, -1.0f, 0.0f}, {-1.0f, 1.0f, 0.0f}},
    {{-1.0f, -1.0f, -1.0f}, {-1.0f, 1.0f, 0.0f}, {-1.0f, 1.0f, -1.0f}}};

static inline void SetLaneBvhRange(LaneBvhData* pBvh, f32 a, f32 b, f32 c,
                                   f32 d, f32 e, f32 f) {
    pBvh->field_0x0 = a;
    pBvh->field_0x4 = b;
    pBvh->field_0x8 = c;
    pBvh->field_0xC = d;
    pBvh->field_0x10 = e;
    pBvh->field_0x14 = f;
}

/**
 * @brief Places the pins in rows and rebuilds the walls around them
 */
void RPBowLaneNagitaoshi::VF_0x1C() {
    BowlingPhysicsData* pData = &lbl_804BCE80;
    int num = 0;
    int rows = field_0x294C + 1;
    if (field_0x2088 >= 1) {
        rows = field_0x2088;
    }

    lbl_804BCE80.field_14 =
        2.0f * (0.5f * ((rows - 1) * field_0x2080) + field_0x208C);
    if (lbl_804BCE80.field_14 < field_0x2090) {
        lbl_804BCE80.field_14 = field_0x2090;
    }

    f32 t = (field_0x294C - 3) / 7.0f;
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    pData->field_A8 = 0.6f * t + 1.9f;

    for (int i = 0; i < rows; i++) {
        f32 z = -static_cast<f32>(i) * field_0x2084 + -pData->field_18;
        f32 x = 0.5f * (-static_cast<f32>(i) * field_0x2080);

        for (int j = 0; j <= i; j++) {
            nw4r::math::VEC3 pos(x, 0.0f, z);
            fn_8032A7E4(pPinManager->pPinBodies[num++], &pos, pData->field_8C,
                        pData->field_90, &pData->field_184, &pData->field_1C4,
                        &pData->field_158, pData->field_94, &pData->field_1A4);
            x += field_0x2080;
        }
    }

    SetLaneBvhRange(pLaneBvhData, pData->field_10, pData->field_20,
                    pData->field_24, pData->field_28, pData->field_2C,
                    pData->field_34);
    pinCount = num;

    for (int side = 0; side < 2; side++) {
        f32 depth = 500.0f;
        struct Vertices {
            f32 values[12][3][3];
        } shape = *reinterpret_cast<const Vertices*>(sWallVertices);

        for (int i = 0; i < 12; i++) {
            RPBowWallTriangle* pTri = &walls[side][i];
            f32 offset;
            f32 width = field_0x20A4;
            f32 height = field_0x20A0;
            if (side == 0) {
                offset = -(0.5f * lbl_804BCE80.field_14 + width);
            } else {
                offset = 0.5f * lbl_804BCE80.field_14 + width;
            }

            pTri->vertex[0] = nw4r::math::VEC3(width * shape.values[i][0][0],
                                               height * shape.values[i][0][1],
                                               depth * shape.values[i][0][2]);
            pTri->vertex[1] = nw4r::math::VEC3(width * shape.values[i][1][0],
                                               height * shape.values[i][1][1],
                                               depth * shape.values[i][1][2]);
            pTri->vertex[2] = nw4r::math::VEC3(width * shape.values[i][2][0],
                                               height * shape.values[i][2][1],
                                               depth * shape.values[i][2][2]);

            if (side == 1) {
                for (int j = 0; j < 3; j++) {
                    if (pTri->vertex[j].x > 0.0f) {
                        pTri->vertex[j].x = 0.0f;
                    }
                }
            } else {
                for (int j = 0; j < 3; j++) {
                    if (pTri->vertex[j].x < 0.0f) {
                        pTri->vertex[j].x = 0.0f;
                    }
                }
            }

            pTri->vertex[0].x += offset;
            pTri->vertex[1].x += offset;
            pTri->vertex[2].x += offset;

            nw4r::math::VEC3 edge01 = pTri->vertex[1] - pTri->vertex[0];
            nw4r::math::VEC3 edge02 = pTri->vertex[2] - pTri->vertex[0];
            nw4r::math::VEC3 edge12 = pTri->vertex[2] - pTri->vertex[1];
            nw4r::math::VEC3 edge20 = pTri->vertex[0] - pTri->vertex[2];

            nw4r::math::VEC3Cross(&pTri->normal, &edge01, &edge02);
            nw4r::math::VEC3Normalize(&pTri->normal, &pTri->normal);
            nw4r::math::VEC3Cross(&pTri->edge[0], &edge01, &pTri->normal);
            nw4r::math::VEC3Cross(&pTri->edge[1], &edge12, &pTri->normal);
            nw4r::math::VEC3Cross(&pTri->edge[2], &edge20, &pTri->normal);
            nw4r::math::VEC3Normalize(&pTri->edge[0], &pTri->edge[0]);
            nw4r::math::VEC3Normalize(&pTri->edge[1], &pTri->edge[1]);
            nw4r::math::VEC3Normalize(&pTri->edge[2], &pTri->edge[2]);

            nw4r::math::VEC3 edge10 = pTri->vertex[0] - pTri->vertex[1];
            pTri->edgeBias = -nw4r::math::VEC3Dot(&edge10, &pTri->edge[1]);
        }
    }

    for (int i = 0; i < MAX_ROWS; i++) {
        PinPhysicsBody* pPin = pPinManager->pPinBodies[0];
        field_0x2954[i] = nw4r::math::VEC3(
            0.0f, pPin->field_0x168 / 10.0f * i - pPin->field_0x16C, 0.0f);
    }
}

/**
 * @brief Runs the lane update with this lane's physics data
 */
extern "C" void fn_8033A558(void* pLane) {
    fn_803256C4(pLane, &lbl_804BCE80);
}

/**
 * @brief Collides the pin's outline with the floor and the two walls
 */
void RPBowLaneNagitaoshi::VF_0x20(PinPhysicsBody* pPin,
                                  BowlingPhysicsData* pData, ThrowContext*,
                                  nw4r::math::MTX34* pMtx,
                                  nw4r::math::MTX34* pRestMtx,
                                  nw4r::math::MTX34* pInvMtx) {
    nw4r::math::VEC3 normals[3] = {nw4r::math::VEC3(0.0f, 1.0f, 0.0f),
                                   nw4r::math::VEC3(1.0f, 0.0f, 0.0f),
                                   nw4r::math::VEC3(-1.0f, 0.0f, 0.0f)};
    nw4r::math::VEC3 points[3] = {
        nw4r::math::VEC3(0.0f, 0.0f, 0.0f),
        nw4r::math::VEC3(0.5f * -pData->field_14, 0.0f, 0.0f),
        nw4r::math::VEC3(0.5f * pData->field_14, 0.0f, 0.0f)};
    f32 rates[3] = {pData->field_9C, field_0x2094, field_0x2094};
    bool isNear[3] = {true, false, false};

    if (pPin->state.position.x <
        0.5f * -pData->field_14 + (pData->field_8C - pData->field_90)) {
        isNear[1] = true;
    }
    if (pPin->state.position.x >
        0.5f * pData->field_14 - (pData->field_8C - pData->field_90)) {
        isNear[2] = true;
    }

    nw4r::math::VEC3 toBall = BALL_POS - RPBowVector(pPin->state.position);
    if (nw4r::math::VEC3Len(&toBall) <
        1.5f + (pData->field_110 + (pData->field_8C - pData->field_90))) {
        rates[1] = rates[2] = 1.0f;
    }

    for (int i = 0; i < 3; i++) {
        if (!isNear[i]) {
            continue;
        }

        nw4r::math::VEC3 up = normals[i];
        nw4r::math::VEC3 floor = points[i];
        nw4r::math::VEC3 localUp;
        nw4r::math::VEC3TransformNormal(&localUp, pInvMtx, &up);

        nw4r::math::VEC3 out;
        nw4r::math::VEC3 side;
        nw4r::math::VEC3 axis(0.0f, 1.0f, 0.0f);
        if (nw4r::math::VEC3Dot(&axis, &localUp) >= 0.999999f) {
            side = nw4r::math::VEC3(1.0f, 0.0f, 0.0f);
        } else {
            nw4r::math::VEC3Cross(&side, &axis, &localUp);
            nw4r::math::VEC3Normalize(&side, &side);
        }
        nw4r::math::VEC3Cross(&out, &axis, &side);
        nw4r::math::VEC3Normalize(&out, &out);

        for (int j = 0; j < MAX_ROWS; j += 2) {
            int isFirst = j == 0;
            for (int k = 0; k < isFirst + 1; k++) {
                RPBowPoint local;
                if (k != 0) {
                    const nw4r::math::VEC3& rCenter = field_0x2954[j];
                    f32 radius = static_cast<f32*>(pPin->unkPtr_0x254)[j];
                    local = rCenter +
                            -out * radius;
                } else {
                    const nw4r::math::VEC3& rCenter = field_0x2954[j];
                    f32 radius = static_cast<f32*>(pPin->unkPtr_0x254)[j];
                    local = rCenter +
                            out * radius;
                }

                nw4r::math::VEC3 point;
                nw4r::math::VEC3Transform(&point, pMtx, &local);
                nw4r::math::VEC3 rel = point - floor;
                f32 depth = -nw4r::math::VEC3Dot(&rel, &up);
                if (depth > 0.0f) {
                    nw4r::math::VEC3 prev;
                    nw4r::math::VEC3Transform(&prev, pRestMtx, &local);
                    nw4r::math::VEC3 vel = point - prev;
                    f32 speed = -nw4r::math::VEC3Dot(&vel, &up);
                    fn_80328918(PIN_BOUNDS(pPin), up * depth * pData->field_154);

                    if (speed < 0.0f) {
                        continue;
                    }
                    if (speed < depth) {
                        speed = depth;
                    }

                    fn_803281C4(pPin, point,
                                up * (speed * rates[i] + pData->field_98),
                                pData->field_F8, 1, 1);

                    if (!PIN_HIT(pPin)->hasLaneSound && pData->field_246 &&
                        j != 0) {
                        f32 volume = (speed - pData->field_22C) /
                                     (pData->field_230 - pData->field_22C);
                        if (volume > 0.0f) {
                            if (volume > 1.0f) {
                                volume = 1.0f;
                            }
                            fn_80316070(PIN_HIT(pPin)->pSound, flag_0x2078,
                                        volume);
                            PIN_HIT(pPin)->hasLaneSound = true;
                        }
                    }

                    if (i == 0) {
                        nw4r::math::VEC3 slide = vel;
                        slide.y = 0.0f;
                        if (0.0f != slide.x * slide.x + slide.z * slide.z) {
                            nw4r::math::VEC3 friction = -slide;
                            nw4r::math::VEC3Normalize(&friction, &friction);
                            friction *= pData->field_A0 * speed;
                            if (nw4r::math::VEC3Dot(&friction, &friction) >
                                nw4r::math::VEC3Dot(&slide, &slide)) {
                                fn_803281C4(pPin, point, -slide,
                                            pData->field_A4, 1, 1);
                            } else {
                                fn_803281C4(pPin, point, friction,
                                            pData->field_A4, 1, 1);
                            }
                        }
                    }
                }
            }
        }
    }
}

static inline bool IsNear(const nw4r::math::VEC3& rDiff, const f32& rReachSq) {
    return nw4r::math::VEC3Dot(&rDiff, &rDiff) < rReachSq;
}

static inline nw4r::math::VEC3 GetOffset(const PinSubVecs& rVecs, const PinPhysicsBody* pPin) {
    return rVecs.vec1 - pPin->state.position;
}

/**
 * @brief Collides the pins with each other
 */
void RPBowLaneNagitaoshi::VF_0x38(BowlingPhysicsData* pData,
                                  ThrowContext* pThrow) {
#define PIN(i) pPinManager->pPinBodies[i]
    if (pThrow->flag_0xFB || pThrow->field_0x58) {
        for (int i = 0; i < pinCount; i++) {
            if (field_0x2938.pinBits[i / 30] & 1 << i % 30) {
                fn_80329E04(PIN(i));
            }
        }
    }

    f32 reachSq[16];
    for (int i = 0; i < 8; i++) {
        f32 reach = 2.4f + PIN(0)->pinVecs[i].field_0x18;
        reachSq[i] = reach * reach;
    }

    for (int i = 0; i < pinCount - 1; i++) {
        for (int j = i + 1; j < pinCount; j++) {
            f32 x = PIN(i)->state.position.x - PIN(j)->state.position.x;
            if (x < -4.7f || x > 4.7f) {
                continue;
            }
            f32 z = PIN(i)->state.position.z - PIN(j)->state.position.z;
            if (z < -4.7f || z > 4.7f) {
                continue;
            }
            if (x * x + z * z > 22.089998f) {
                continue;
            }

            PinSubVecs* pVecsA = GetPinVecs(PIN(i));
            PinSubVecs* pVecsB = GetPinVecs(PIN(j));
            bool isNearA[16];
            bool isNearB[16];
            RPBowPoint diff;
            for (int k = 0; k < 8; k++) {
                diff = pVecsA[k].vec1 - PIN(j)->state.position;
                if (nw4r::math::VEC3Dot(&diff, &diff) < reachSq[k]) {
                    isNearA[k] = true;
                } else {
                    isNearA[k] = false;
                }
                diff = pVecsB[k].vec1 - PIN(i)->state.position;
                if (nw4r::math::VEC3Dot(&diff, &diff) < reachSq[k]) {
                    isNearB[k] = true;
                } else {
                    isNearB[k] = false;
                }
            }

            for (int k = 0; k < 8; k++) {
                if (!isNearA[k]) {
                    continue;
                }

                for (int l = 0; l < 8; l++) {
                    if (!isNearB[l]) {
                        continue;
                    }

                    f32 reach = pVecsA[k].field_0x18 + pVecsB[l].field_0x18;
                    nw4r::math::VEC3 delta;
                    delta.x = pVecsA[k].vec1.x - pVecsB[l].vec1.x;
                    if (delta.x < -reach || delta.x > reach) {
                        continue;
                    }
                    delta.y = pVecsA[k].vec1.y - pVecsB[l].vec1.y;
                    if (delta.y < -reach || delta.y > reach) {
                        continue;
                    }
                    delta.z = pVecsA[k].vec1.z - pVecsB[l].vec1.z;
                    if (delta.z < -reach || delta.z > reach) {
                        continue;
                    }

                    f32 distSq = nw4r::math::VEC3Dot(&delta, &delta);
                    if (distSq < reach * reach) {
                        f32 dist = std::sqrt(distSq);
                        nw4r::math::VEC3 normal;
                        nw4r::math::VEC3Scale(&normal, &delta, 1.0f / dist);
                        nw4r::math::VEC3 relVel =
                            pVecsB[l].vec2 - pVecsA[k].vec2;
                        f32 speed =
                            0.5f * nw4r::math::VEC3Dot(&normal, &relVel);
                        f32 speedA = static_cast<f32>(std::fabs(
                            nw4r::math::VEC3Dot(&normal, &pVecsA[k].vec2)));
                        f32 speedB = static_cast<f32>(std::fabs(
                            nw4r::math::VEC3Dot(&normal, &pVecsB[l].vec2)));
                        f32 depth = 0.5f * (pVecsA[k].field_0x18 +
                                            pVecsB[l].field_0x18 - dist);
                        if (speedA < lbl_804BF9C0) {
                            speedA = lbl_804BF9C0;
                        }
                        if (speedB < lbl_804BF9C0) {
                            speedB = lbl_804BF9C0;
                        }

                                                f32 power =
                            depth * pData->field_68 + speed * pData->field_6C;
                        nw4r::math::VEC3 forceA = normal * power * (speedB / (speedA + speedB));
                        nw4r::math::VEC3 forceB = -normal * power * (speedA / (speedA + speedB));
                        if (speed > 0.0f) {
                            forceA += normal * pData->field_C0 * speed;
                            forceB += -normal * pData->field_C0 * speed;
                        }

                        fn_803281C4(PIN(i),
                                    pVecsA[k].vec1 -
                                        normal * pVecsA[k].field_0x18,
                                    forceA, pData->field_C4, 1, 1);
                        fn_803281C4(PIN(j),
                                    pVecsB[l].vec1 +
                                        normal * pVecsB[l].field_0x18,
                                    forceB, pData->field_C4, 1, 1);

                        if (!(PIN_HIT(PIN(i))->pinSoundFlags[j / 30] &
                              1 << j % 30) &&
                            pData->field_245) {
                            f32 volume = (speed - pData->field_224) /
                                         (pData->field_228 - pData->field_224);
                            if (volume > 0.0f) {
                                if (volume > 1.0f) {
                                    volume = 1.0f;
                                }
                                fn_8031617C(PIN_HIT(PIN(i))->pSound,
                                            flag_0x2078, volume, volume);
                                PIN_HIT(PIN(i))->pinSoundFlags[j / 30] |=
                                    1 << j % 30;
                                PIN_HIT(PIN(j))->pinSoundFlags[i / 30] |=
                                    1 << i % 30;
                            }
                        }
                    }
                }
            }
        }
    }
#undef PIN
}

/**
 * @brief Collides a pin with the ball, without power once the ball is in a
 * gutter
 */
void RPBowLaneNagitaoshi::VF_0x28(PinPhysicsBody* pPin,
                                  BowlingPhysicsData* pData,
                                  ThrowContext* pThrow, nw4r::math::MTX34* pMtx,
                                  nw4r::math::MTX34* pRestMtx,
                                  nw4r::math::MTX34* pInvMtx, f32 power) {
    f32 limit = 0.5f * pData->field_14 - (pData->field_8C - pData->field_90) -
                1.8f - pData->field_110;

    if (*unkPtr_0x18->vfunc_0x34() < -limit ||
        *unkPtr_0x18->vfunc_0x34() > limit) {
        RPBowLane::VF_0x28(pPin, pData, pThrow, pMtx, pRestMtx, pInvMtx, 0.0f);
    } else {
        RPBowLane::VF_0x28(pPin, pData, pThrow, pMtx, pRestMtx, pInvMtx, power);
    }
}

ThrowPosState_A::ThrowPosState_A() {}

/**
 * @brief Collides the ball with the lane and the walls, and tests whether it
 * hit the hidden switch behind the pins
 */
void RPBowLaneNagitaoshi::VF_0x3C(BowlingPhysicsData* pData,
                                  ThrowContext* pThrow, bool) {
    RPBowLaneHit hits[64];
    int num = fn_80329480(pLaneBvhData, hits, 64, &LANE_BALL->GetPos(),
                          GetBallRadius(BALL_VIEW), field_0x209C);
    bool isOnWall = false;

    for (int side = 0; side < 2; side++) {
        for (int i = 0; i < 12; i++) {
            RPBowWallTriangle* pTri = &walls[side][i];
            RPBowWallContact contact;
            if (!fn_803349E0(&contact, &LANE_BALL->GetPos(), &pTri->vertex[0],
                             &pTri->normal, &pTri->edge[0], &pTri->edge[1],
                             &pTri->edge[2], GetBallRadius(BALL_VIEW),
                             pTri->edgeBias)) {
                continue;
            }

            if (num < 64) {
                static_cast<RPBowPoint&>(hits[num].normal) = contact.normal;
                hits[num].depth = contact.depth;
                hits[num].pos.x = contact.pos.x;
                hits[num].pos.y = contact.pos.y;
                hits[num].pos.z = contact.pos.z;
                hits[num].type = 2;
                if (contact.normal.y > 0.8f) {
                    isOnWall = true;
                }
                num++;
            }

            f32 speed =
                -nw4r::math::VEC3Dot(&contact.normal, &LANE_BALL->GetVec1C());

            bool isInnerSide = true;
            if (LANE_BALL->GetPos().x > 0.0f) {
                if (contact.normal.x > 0.5f) {
                    isInnerSide = false;
                }
            } else if (contact.normal.x < -0.5f) {
                isInnerSide = false;
            }

            if (speed > 0.0f && contact.normal.y < 0.5f &&
                LANE_BALL->GetPos().z > field_0x20C8 && isInnerSide) {
                f32 rate =
                    (speed - field_0x20B8) / (field_0x20C0 - field_0x20B8);
                if (rate > 0.0f) {
                    if (rate > 1.0f) {
                        rate = 1.0f;
                    }
                    f32 scale =
                        rate * (field_0x20C4 - field_0x20BC) + field_0x20BC;
                    f32 radius = gBowlingPhysicsData.field_110;
                    nw4r::math::VEC3 pos =
                        GetThrowPos(&throwContext) +
                        -contact.normal *
                            (radius - contact.depth);

                    RPSysEffect effect("Bow_wall_hit02", 0, 0);
                    effect.create();
                    effect.setPos(pos);
                    effect.setScale(nw4r::math::VEC3(scale, scale, scale));
                    effect.update();
                }
            }

            f32 volume = (speed - field_0x20D4) / (field_0x20D8 - field_0x20D4);
            if (volume > 0.0f) {
                if (volume > 1.0f) {
                    volume = 1.0f;
                }
                fn_80315A88(unkPtr_0x1C, 0x2C, 0, volume);
            }
        }
    }

    ThrowPosState_A contacts[64];
    f32 staticFriction;
    f32 kineticFriction;
    if (pThrow->flag_0xB4) {
        fn_80323D0C(pData, &staticFriction, &kineticFriction, -150.0f);
    } else {
        f32 z = LANE_BALL->GetPos().z;
        fn_80323D0C(pData, &staticFriction, &kineticFriction, z);
    }

    for (int i = 0; i < num; i++) {
        contacts[i] = *reinterpret_cast<ThrowPosState_A*>(&pThrow->field_0x60);
        contacts[i].field_0C = hits[i].normal.x;
        contacts[i].field_10 = hits[i].normal.y;
        contacts[i].field_14 = hits[i].normal.z;
        contacts[i].field_18 = hits[i].depth;
        contacts[i].field_04 = staticFriction;
        contacts[i].field_08 = kineticFriction;

        if (LANE_BALL->GetPos().z < pData->field_10) {
            contacts[i].field_04 = 0.05f;
            contacts[i].field_08 = 0.05f;
            reinterpret_cast<f32&>(contacts[i].field_00) = field_0x2098;
            contacts[i].field_1C = 2.0f;
            field_0x2951 = true;
        }

        if (!pThrow->flag_0xA9 && hits[i].type == 3) {
            f32 volume = (-LANE_BALL->GetVec1C().z - pData->field_234) /
                         (pData->field_238 - pData->field_234);
            if (volume > 0.0f) {
                void* pSound = unkPtr_0x1C;
                if (volume > 1.0f) {
                    volume = 1.0f;
                }
                fn_80315F14(pSound, flag_0x2078, volume);
                pThrow->flag_0xA9 = true;
            }
        }
    }

    if (pThrow->flag_0xB4 || pThrow->flag_0xFB ||
        LANE_BALL->GetPos().z < pData->field_10) {
        nw4r::math::VEC3 vel = LANE_BALL->GetVec1C();
        vel.x *= 0.98f;
        vel.z *= 0.98f;
        LANE_BALL->SetVec1C(RPBowVector(vel));
    }

    if (num != 0) {
        if (LANE_BALL->GetPos().z < pData->field_10) {
            BALL_VIEW->spin = BALL_VIEW->spin * 0.95f;
        }

        EGG::Vector3f response[3];
        LANE_BALL->Collide(
            num, reinterpret_cast<RPSportsUtlModelRigidContact*>(contacts),
            response, NULL, 1);

        f32 volume;
        f32 velY = LANE_BALL->GetVec1C().y;
        LANE_BALL->SetPos(BALL_POS + response[0]);
        LANE_BALL->SetVec1C(BALL_VEL + response[1]);
        BALL_VIEW->spin = BALL_VIEW->spin + response[2];

        if (LANE_BALL->GetPos().z > pData->field_10 && !pThrow->flag_0xB4 &&
            !field_0x2951 && !pThrow->flag_0xFB &&
            LANE_BALL->GetVec1C().z < 0.0f) {
            f32 speed = nw4r::math::VEC3Len(&LANE_BALL->GetVec1C());
            if (0.0f == speed) {
                LANE_BALL->SetVec1C(RPBowVector(nw4r::math::VEC3(0.0f, 0.0f, -pData->field_124)));
            } else if (speed < pData->field_124) {
                nw4r::math::VEC3 dir;
                nw4r::math::VEC3Normalize(&dir, &LANE_BALL->GetVec1C());
                LANE_BALL->SetVec1C(RPBowVector(dir * pData->field_124));
            }
        }

        if (LANE_BALL->GetPos().z > pData->field_10) {
            volume = (-velY - pData->field_214) /
                     (pData->field_218 - pData->field_214);
            if (volume > 0.0f) {
                fn_80315998(unkPtr_0x1C, 1, pThrow->field_0xCC / 4, volume);
                fn_80315A88(unkPtr_0x1C, 2, flag_0x2078, volume);
            } else {
                fn_80315C58(unkPtr_0x1C, 0x11, flag_0x2078,
                            nw4r::math::VEC3Len(&LANE_BALL->GetVec1C()) /
                                pData->field_23C);
            }
        }
    }

    if (pThrow->throwState == 2) {
        if (nw4r::math::VEC3Len(&LANE_BALL->GetVec1C()) >
            nw4r::math::VEC3Len(reinterpret_cast<nw4r::math::VEC3*>(&pThrow->vecs_0x34[2]))) {
            nw4r::math::VEC3 dir = LANE_BALL->GetVec1C();
            nw4r::math::VEC3Normalize(&dir, &dir);
            LANE_BALL->SetVec1C(RPBowVector(dir * nw4r::math::VEC3Len(reinterpret_cast<nw4r::math::VEC3*>(&pThrow->vecs_0x34[2]))));
        }
        pThrow->vecs_0x34[2] = LANE_BALL->GetVec1C();
    }

    f32 edge = 0.5f * lbl_804BCE80.field_14 + 2.0f;
    if (LANE_BALL->GetPos().x < -edge || LANE_BALL->GetPos().x > edge) {
        if (pThrow->field_0x104 == 0) {
            pThrow->field_0x58 = true;
            field_0x2950 = true;
        }
    }

    if (isOnWall) {
        f32 x = LANE_BALL->GetPos().x;
        f32 half = 0.5f * pData->field_14;
        nw4r::math::VEC3 push(0.0f, 0.0f, 0.0f);
        if (x > 0.0f) {
            if (x < half + field_0x20AC) {
                push.x = -field_0x20B4;
            }
            if (x > half + field_0x20B0) {
                push.x = field_0x20B4;
            }
        } else {
            if (x > -half - field_0x20AC) {
                push.x = field_0x20B4;
            }
            if (x < -half - field_0x20B0) {
                push.x = -field_0x20B4;
            }
        }
        LANE_BALL->SetVec1C(BALL_VEL + RPBowVector(push));
    }

    if (pThrow->field_0x104 == 0) {
        if (LANE_BALL->GetPos().z < field_0x20D0 &&
            LANE_BALL->GetPos().y > field_0x20CC && field_0x294C == 12) {
            pThrow->field_0x104 = 1;
            RP_GET_INSTANCE(RPSndAudioMgr)->startSystemSe(0x2D);
        }
    } else {
        pThrow->field_0x104++;
        if (pThrow->field_0x104 ==
            (field_0x29D8 ? field_0x20E0 : field_0x20DC)) {
            for (int i = 0; i < pinCount; i++) {
                PIN_HIT(pPinManager->pPinBodies[i])->field_0x2B0 = 40;
            }
        }
    }
}

/**
 * @brief Keeps a pin above the floor
 */
void RPBowLaneNagitaoshi::VF_0x34(PinPhysicsBody* pPin,
                                  BowlingPhysicsData* pData) {
    nw4r::math::VEC3 point(0.0f, pData->field_70, 0.0f);
    fn_8032889C(reinterpret_cast<RPBowBoundsPair*>(pPin), point);
}

void RPBowLaneNagitaoshi::VF_0x30(PinPhysicsBody*, nw4r::math::MTX34*) {}

void RPBowLaneNagitaoshi::VF_0x24(PinPhysicsBody*, BowlingPhysicsData*,
                                  ThrowContext*, nw4r::math::MTX34*,
                                  nw4r::math::MTX34*, nw4r::math::MTX34*,
                                  bool) {}

static inline void DrawVertex(f32 x, f32 y, f32 z) {
    fn_801C3ABC(x, y, z);
}

/**
 * @brief Steps the pins, then draws the lane's debug shapes when enabled
 */
extern "C" void fn_803381DC(RPBowLaneNagitaoshi* pLane) {
    BowlingPhysicsData* pData = &lbl_804BCE80;

    fn_80329350(pLane->pLaneBvhData);

    for (int i = 0; i < pLane->pinCount; i++) {
        if (pLane->pPinManager->pPinBodies[i]->isActive) {
            fn_80329658(pLane->pPinManager->pPinBodies[i], pData->flag_00 != 0,
                        pData->flag_01 != 0, pData->flag_02 != 0);
        }
    }

    pLane->fn_803345F0();
    pLane->fn_80323A60(pData);

    if (pLane->field_0x20A8) {
        f32 width = pLane->field_0x209C;
        fn_801C3AD0(0x8080FF80, 4, 1);
        fn_801C3ABC(-width, 0.0f, 0.0f);
        fn_801C3ABC(-width, 0.0f, -300.0f);
        fn_801C3ABC(-width, 10.0f, 0.0f);
        fn_801C3ABC(-width, 10.0f, -300.0f);
        fn_801C3AB8();

        fn_801C3AD0(0x8080FF80, 4, 1);
        fn_801C3ABC(width, 0.0f, 0.0f);
        fn_801C3ABC(width, 10.0f, 0.0f);
        fn_801C3ABC(width, 0.0f, -300.0f);
        fn_801C3ABC(width, 10.0f, -300.0f);
        fn_801C3AB8();

        width = 50.0f;
        fn_801C3AD0(0x8080FF80, 4, 1);
        DrawVertex(-width, 0.0f, pData->field_40);
        DrawVertex(-width, 5.0f, pData->field_40);
        DrawVertex(width, 0.0f, pData->field_40);
        DrawVertex(width, 5.0f, pData->field_40);
        fn_801C3AB8();

        fn_801C3AD0(0x80FF8080, 4, 1);
        DrawVertex(-width, 0.0f, pData->field_10);
        DrawVertex(-width, 5.0f, pData->field_10);
        DrawVertex(width, 0.0f, pData->field_10);
        DrawVertex(width, 5.0f, pData->field_10);
        fn_801C3AB8();

        fn_801C3AD0(0x80FFFF80, 4, 1);
        DrawVertex(-width, 0.0f, pLane->field_0x20C8);
        DrawVertex(-width, 5.0f, pLane->field_0x20C8);
        DrawVertex(width, 0.0f, pLane->field_0x20C8);
        DrawVertex(width, 5.0f, pLane->field_0x20C8);
        fn_801C3AB8();

        nw4r::math::VEC3 light(-1.0f, 1.0f, -1.0f);
        nw4r::math::VEC3Normalize(&light, &light);

        for (int side = 0; side < 2; side++) {
            for (int i = 0; i < 12; i++) {
                RPBowWallTriangle* pTri = &pLane->walls[side][i];
                f32 shade = nw4r::math::VEC3Dot(&pTri->normal, &light);
                if (shade < 0.0f) {
                    shade = 0.0f;
                }

                int c = 255.0f * (0.7f * shade + 0.3f);
                fn_801C3AD0(0x80000000 | c | c << 8 | c << 16, 3, 1);
                DrawVertex(pTri->vertex[0].x, pTri->vertex[0].y,
                           pTri->vertex[0].z);
                DrawVertex(pTri->vertex[1].x, pTri->vertex[1].y,
                           pTri->vertex[1].z);
                DrawVertex(pTri->vertex[2].x, pTri->vertex[2].y,
                           pTri->vertex[2].z);
                fn_801C3AB8();
            }
        }

        f32 line = 0.5f * pData->field_14 + pLane->field_0x20AC;
        fn_801C3AD0(0x80FFFF80, 4, 1);
        fn_801C3ABC(line, 0.0f, 0.0f);
        fn_801C3ABC(line, 0.0f, -300.0f);
        fn_801C3ABC(line, 10.0f, 0.0f);
        fn_801C3ABC(line, 10.0f, -300.0f);
        fn_801C3AB8();

        line = 0.5f * pData->field_14 + pLane->field_0x20B0;
        fn_801C3AD0(0x80FFFF80, 4, 1);
        fn_801C3ABC(line, 0.0f, 0.0f);
        fn_801C3ABC(line, 0.0f, -300.0f);
        fn_801C3ABC(line, 10.0f, 0.0f);
        fn_801C3ABC(line, 10.0f, -300.0f);
        fn_801C3AB8();
    }

    EGG::DrawGX::BeginDrawSphere();
    for (int i = 0; i < 2; i++) {
        nw4r::math::MTX34 mtx;
        PSMTXIdentity(mtx);
        nw4r::math::VEC3 scale(pLane->field_0x20F0, pLane->field_0x20F0,
                               pLane->field_0x20F0);
        nw4r::math::MTX34Scale(&mtx, &scale, &mtx);
        f32 z = pLane->field_0x20EC;
        f32 y = pLane->field_0x20E8;
        f32 x = i == 0 ? pLane->field_0x20E4 : -pLane->field_0x20E4;
        nw4r::math::VEC3 pos(x, y, z);
        nw4r::math::MTX34Trans(&mtx, &pos, &mtx);
        EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_8X16, mtx,
                                 pLane->field_0x20F4);
    }
}
