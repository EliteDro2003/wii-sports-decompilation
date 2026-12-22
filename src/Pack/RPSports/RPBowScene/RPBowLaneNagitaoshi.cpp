#include <Pack/RPSports/RPBowScene/RPBowDebugRecord.h>
#include <Pack/RPSports/RPBowScene/RPBowLaneNagitaoshi.h>
#include <Pack/RPSports/RPBowScene/RPBowPhysics.h>

#include <egg/gfxe.h>

// NOTE: No official symbols exist for this unit. Names are guesses.
// TODO: VF_0x20, VF_0x38 and VF_0x3C are not decompiled.
// The functions are in reverse order: the compiler emits them last to first.

struct RPBowBoundsPair;

// The Power Throws copy of the physics tuning (defined in
// RPBowSequenceNagitaoshi)
extern "C" BowlingPhysicsData lbl_804BCE80;

extern "C" {
void fn_801C3AB8();
void fn_801C3ABC(f32 x, f32 y, f32 z);
void fn_801C3AD0(u32 color, int arg1, int arg2);
void fn_803256C4(void* pLane, BowlingPhysicsData* pData);
void fn_8032889C(RPBowBoundsPair* pBounds, const nw4r::math::VEC3* pPoint);
void fn_80329350(LaneBvhData* pBvh);
void fn_80329658(PinPhysicsBody* pBody, bool flag0, bool flag1, bool flag2);
void fn_8032A7E4(PinPhysicsBody* pBody, const nw4r::math::VEC3* pPos,
                 f32 param168, f32 param16C, void* p258, void* p260,
                 void* p254, f32 param294, void* p25C);
}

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
    pLane->field_0x20F4.r = 150;
    pLane->field_0x20F4.g = 0;
    pLane->field_0x20F4.b = 0;
    pLane->field_0x20F4.a = 255;
    pLane->field_0x20B8 = 0.01f;
    pLane->field_0x20BC = 0.5f;
    pLane->field_0x20C0 = 0.18f;
    pLane->field_0x20C4 = 1.0f;
    pLane->field_0x20C8 = -260.0f;

    BowlingPhysicsData* pData = &lbl_804BCE80;
    lbl_804BCE80 = gBowlingPhysicsData;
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
            fn_8032A7E4(pPinManager->pPinBodies[num], &pos, pData->field_8C,
                        pData->field_90, &pData->field_184, &pData->field_1C4,
                        &pData->field_158, pData->field_94, &pData->field_1A4);
            num++;
            x += field_0x2080;
        }
    }

    SetLaneBvhRange(pLaneBvhData, pData->field_10, pData->field_20,
                    pData->field_24, pData->field_28, pData->field_2C,
                    pData->field_34);
    pinCount = num;

    for (int side = 0; side < 2; side++) {
        struct Vertices {
            f32 values[12][3][3];
        } shape = *reinterpret_cast<const Vertices*>(sWallVertices);

        for (int i = 0; i < 12; i++) {
            RPBowWallTriangle* pTri = &walls[side][i];
            f32 width = field_0x20A4;
            f32 height = field_0x20A0;
            f32 offset;
            if (side == 0) {
                offset = -(0.5f * lbl_804BCE80.field_14 + width);
            } else {
                offset = 0.5f * lbl_804BCE80.field_14 + width;
            }

            pTri->vertex[0] = nw4r::math::VEC3(width * shape.values[i][0][0],
                                               height * shape.values[i][0][1],
                                               500.0f * shape.values[i][0][2]);
            pTri->vertex[1] = nw4r::math::VEC3(width * shape.values[i][1][0],
                                               height * shape.values[i][1][1],
                                               500.0f * shape.values[i][1][2]);
            pTri->vertex[2] = nw4r::math::VEC3(width * shape.values[i][2][0],
                                               height * shape.values[i][2][1],
                                               500.0f * shape.values[i][2][2]);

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
 * @brief Keeps a pin above the floor
 */
void RPBowLaneNagitaoshi::VF_0x34(PinPhysicsBody* pPin,
                                  BowlingPhysicsData* pData) {
    nw4r::math::VEC3 point(0.0f, pData->field_70, 0.0f);
    fn_8032889C(reinterpret_cast<RPBowBoundsPair*>(pPin), &point);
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
