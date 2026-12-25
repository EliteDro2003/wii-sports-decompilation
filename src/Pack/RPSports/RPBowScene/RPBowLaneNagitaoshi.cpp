#include <Pack/RPAudio/RPSndAudioMgr.h>
#include <Pack/RPAudio/archive/rp_Bow_sound.h>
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

//! Greatest number of contacts of the ball
static const int HIT_MAX = 64;
//! Number of collision spheres of a pin
static const int SPHERE_NUM = 8;
//! Index of the last row in the last stage, the only one with the switch
static const int LAST_STAGE_ROW = 12;
//! Physics steps that the top spheres of the pins stay large
static const int ENLARGE_STEPS = 40;

// The Power Throws copy of the physics tuning (defined in
// RPBowSequenceNagitaoshi)
extern "C" BowlingPhysicsData gBowlingPhysicsDataNagitaoshi;

extern "C" {
// Draws a triangle strip: end, vertex, and begin (in RPUtility)
void RPUtlDrawEndStrip();
void RPUtlDrawVertex3D(f32 x, f32 y, f32 z);
void RPUtlDrawBeginStrip(u32 color, int vertexNum, int zMode);

void RPBowLaneCalcFrame(void* pLane, BowlingPhysicsData* pData);
void fn_80329350(LaneBvhData* pBvh); // empty
extern f32 gPinSplitMinSpeed;

// RPBowPin.cpp: stands a pin up, draws its debug view, and sets it up
void RPBowPinStandUp(PinPhysicsBody* pBody);
void RPBowPinDebugDraw(PinPhysicsBody* pBody, bool flag0, bool flag1,
                       bool flag2);
void RPBowPinSetup(PinPhysicsBody* pBody, const nw4r::math::VEC3* pPos,
                   f32 param168, f32 param16C, void* p258, void* p260,
                   void* p254, f32 param294, void* p25C);
}

/**
 * @brief BowlingPhysicsData with its arrays grouped
 */
// MATCH: only this gives the original copy in RPBowLaneNagitaoshiInit. The
// shared struct has the arrays as single members.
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
 * @brief Gets how long the throw goes on after the hidden switch was hit
 * @details The throw ends 200 physics steps after the pins got large.
 */
int RPBowLaneNagitaoshi::GetSwitchWaitSteps() {
    if (isLiveThrow) {
        return liveSwitchSteps + 200;
    }

    return replaySwitchSteps + 200;
}

void RPBowLaneNagitaoshi::CollidePitPinWithBall(PinPhysicsBody*,
                                                BowlingPhysicsData*,
                                                ThrowContext*,
                                                nw4r::math::MTX34*,
                                                nw4r::math::MTX34*,
                                                nw4r::math::MTX34*) {}

RPBowLaneNagitaoshi::~RPBowLaneNagitaoshi() {}

/**
 * @brief Sets up the lane and its copy of the physics tuning
 */
extern "C" void RPBowLaneNagitaoshiInit(RPBowLaneNagitaoshi* pLane,
                                        RPBowPinsetter* pPinSetter) {
    pLane->Init(RPBowLane::EType_PowerThrows, RPBowLaneNagitaoshi::PIN_MAX,
                0.0f, pPinSetter);

    // Set the tuning of this class
    pLane->pinSpacingX = 3.05f;
    pLane->pinSpacingZ = 2.642f;
    pLane->fixedRowNum = 0;
    pLane->minLaneWidth = 10.0f;
    pLane->rackMargin = 2.0f;
    pLane->wallPushRate = 2.0f;
    pLane->pitBounce = 0.2f;
    pLane->meshWidth = 60.0f;
    pLane->wallWidth = 1.0f;
    pLane->wallHeight = 3.44131f;
    pLane->isDebugDraw = 0;
    pLane->wallTopInnerX = -0.4f;
    pLane->wallTopOuterX = 1.4f;
    pLane->wallTopPush = 0.001f;
    pLane->switchZ = -326.0f;
    pLane->switchMinY = 3.0f;
    pLane->wallSoundSpeedMin = 0.015f;
    pLane->wallSoundSpeedMax = 0.3f;
    pLane->replaySwitchSteps = 280;
    pLane->liveSwitchSteps = 540;
    pLane->switchDrawX = 20.9f;
    pLane->switchDrawY = 4.0f;
    pLane->switchDrawZ = -340.0f;
    pLane->switchDrawScale = 0.3f;
    GXColor* pColor = &pLane->switchColor;
    pColor->r = 150;
    pColor->g = 0;
    pColor->b = 0;
    pColor->a = 255;
    pLane->wallEffectSpeedMin = 0.01f;
    pLane->wallEffectScaleMin = 0.5f;
    pLane->wallEffectSpeedMax = 0.18f;
    pLane->wallEffectScaleMax = 1.0f;
    pLane->wallEffectEndZ = -260.0f;

    // Copy the shared tuning, then change what is different here
    BowlingPhysicsData* pData = &gBowlingPhysicsDataNagitaoshi;
    reinterpret_cast<RPBowPhysicsArrays&>(gBowlingPhysicsDataNagitaoshi) =
        reinterpret_cast<const RPBowPhysicsArrays&>(gBowlingPhysicsData);
    // For how many frames the pins are wider after the impact, at normal speed
    *reinterpret_cast<int*>(&pData->widePinFrames) = 30;
    // The radius of the outline at the foot of a pin
    pData->outlineRadius0 = 0.0f;
    // The end of the lane, and the Z behind which a pin is removed
    pData->laneEndZ = -330.0f;
    pData->pinRemoveZ = -400.0f;
    // Not used: RPBowLaneStartImpact reads the shared tuning
    pData->ballHitTurn = 0.6f;
    // The limits below which a pin comes to rest: lower, and always the same
    pData->restMoveGrowth = 0.0f;
    pData->restSpinGrowth = 0.0f;
    pData->restMaxMove *= 0.5f;
    pData->restMaxSpin *= 0.5f;
    // The push from the spin of the ball
    pData->spinPushRate = 0.00005f;
    // The gravity of the pins
    pData->pinGravity = -0.004f;
    pLane->lastRow = 0;
}

//! The shape of a wall before it is scaled: a box one unit deep
static const f32 sWallVertices[RPBowWall::TRIANGLE_NUM][3][3] = {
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

/**
 * @brief Copies some of the tuning into the collision data of the lane
 */
static inline void SetLaneBvhRange(LaneBvhData* pBvh, f32 a, f32 b, f32 c,
                                   f32 d, f32 e, f32 f) {
    pBvh->tuning10 = a;
    pBvh->tuning20 = b;
    pBvh->tuning24 = c;
    pBvh->tuning28 = d;
    pBvh->tuning2C = e;
    pBvh->backWallMinHeight = f;
}

/**
 * @brief Places the pins in rows, and builds the walls beside them
 *
 * The number of rows also decides the width of the lane and how hard the ball
 * hits the pins.
 */
void RPBowLaneNagitaoshi::SetupPinRack() {
    // Get the number of rows
    BowlingPhysicsData* pData = &gBowlingPhysicsDataNagitaoshi;
    int num = 0;
    int rows = lastRow + 1;
    if (fixedRowNum >= 1) {
        rows = fixedRowNum;
    }

    // Fit the width of the lane to the last row
    gBowlingPhysicsDataNagitaoshi.laneWidth =
        2.0f * (0.5f * ((rows - 1) * pinSpacingX) + rackMargin);
    if (gBowlingPhysicsDataNagitaoshi.laneWidth < minLaneWidth) {
        gBowlingPhysicsDataNagitaoshi.laneWidth = minLaneWidth;
    }

    // The ball hits harder when there are more rows: 1.9 with 4 rows, up to 2.5
    // with 11 or more
    f32 t = (lastRow - 3) / 7.0f;
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    pData->pinHitRate = 0.6f * t + 1.9f;

    // Set up the pins: row i has i + 1 pins
    for (int i = 0; i < rows; i++) {
        f32 z = -static_cast<f32>(i) * pinSpacingZ + -pData->headPinDistance;
        f32 x = 0.5f * (-static_cast<f32>(i) * pinSpacingX);

        for (int j = 0; j <= i; j++) {
            nw4r::math::VEC3 pos(x, 0.0f, z);
            RPBowPinSetup(pPinManager->pPinBodies[num++], &pos,
                          pData->pinHeight, pData->pinCenterHeight,
                          &pData->sphereRadius0, &pData->sphereSpacing0,
                          &pData->outlineRadius0, pData->pinSpinLimit,
                          &pData->wideSphereRadius0);
            x += pinSpacingX;
        }
    }

    SetLaneBvhRange(pLaneBvhData, pData->laneEndZ, pData->field_20,
                    pData->field_24, pData->field_28, pData->field_2C,
                    pData->backWallMinHeight);
    pinCount = num;

    // Build the walls. They reach from the foul line far behind the lane.
    for (int side = 0; side < 2; side++) {
        f32 depth = 500.0f;
        struct Vertices {
            f32 values[RPBowWall::TRIANGLE_NUM][3][3];
        } shape = *reinterpret_cast<const Vertices*>(sWallVertices);

        for (int i = 0; i < RPBowWall::TRIANGLE_NUM; i++) {
            RPBowWallTriangle* pTri = &walls[side][i];
            f32 offset;
            f32 width = wallWidth;
            f32 height = wallHeight;
            if (side == 0) {
                offset =
                    -(0.5f * gBowlingPhysicsDataNagitaoshi.laneWidth + width);
            } else {
                offset = 0.5f * gBowlingPhysicsDataNagitaoshi.laneWidth + width;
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

            // Cut off the half of the box that is away from the lane. The other
            // half ends at the edge of the lane.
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

            // Get the normals of the triangle and of its edges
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

    // Divide the height of a pin for its outline
    for (int i = 0; i < PIN_OUTLINE_NUM; i++) {
        PinPhysicsBody* pPin = pPinManager->pPinBodies[0];
        pinOutline[i] = nw4r::math::VEC3(
            0.0f, pPin->height / 10.0f * i - pPin->centerHeight, 0.0f);
    }
}

/**
 * @brief Runs one frame of the lane with its own physics tuning
 */
extern "C" void RPBowLaneNagitaoshiUpdate(void* pLane) {
    RPBowLaneCalcFrame(pLane, &gBowlingPhysicsDataNagitaoshi);
}

/**
 * @brief Collides the pin's outline with the floor and the two walls
 *
 * Here the floor and the walls are three planes without an end.
 */
void RPBowLaneNagitaoshi::CollidePinWithFloor(PinPhysicsBody* pPin,
                                              BowlingPhysicsData* pData,
                                              ThrowContext*,
                                              nw4r::math::MTX34* pMtx,
                                              nw4r::math::MTX34* pRestMtx,
                                              nw4r::math::MTX34* pInvMtx) {
    // Set up the planes, and test which walls are near
    nw4r::math::VEC3 normals[3] = {nw4r::math::VEC3(0.0f, 1.0f, 0.0f),
                                   nw4r::math::VEC3(1.0f, 0.0f, 0.0f),
                                   nw4r::math::VEC3(-1.0f, 0.0f, 0.0f)};
    nw4r::math::VEC3 points[3] = {
        nw4r::math::VEC3(0.0f, 0.0f, 0.0f),
        nw4r::math::VEC3(0.5f * -pData->laneWidth, 0.0f, 0.0f),
        nw4r::math::VEC3(0.5f * pData->laneWidth, 0.0f, 0.0f)};
    f32 rates[3] = {pData->floorPushBySpeed, wallPushRate, wallPushRate};
    bool isNear[3] = {true, false, false};

    if (pPin->state.position.x <
        0.5f * -pData->laneWidth +
            (pData->pinHeight - pData->pinCenterHeight)) {
        isNear[1] = true;
    }
    if (pPin->state.position.x >
        0.5f * pData->laneWidth -
            (pData->pinHeight - pData->pinCenterHeight)) {
        isNear[2] = true;
    }

    // The walls push less while the ball is near the pin
    nw4r::math::VEC3 toBall = BALL_POS - RPBowVector(pPin->state.position);
    if (nw4r::math::VEC3Len(&toBall) <
        1.5f + (pData->ballRadius +
                (pData->pinHeight - pData->pinCenterHeight))) {
        rates[1] = rates[2] = 1.0f;
    }

    for (int i = 0; i < 3; i++) {
        if (!isNear[i]) {
            continue;
        }

        // Find the direction, in the pin's space, from its axis toward the side
        // that is closest to the plane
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

        // Test every second point of the outline, and the foot on both sides
        for (int j = 0; j < PIN_OUTLINE_NUM; j += 2) {
            int isFirst = j == 0;
            for (int k = 0; k < isFirst + 1; k++) {
                RPBowPoint local;
                if (k != 0) {
                    const nw4r::math::VEC3& rCenter = pinOutline[j];
                    f32 radius = static_cast<f32*>(pPin->pOutlineRadii)[j];
                    local = rCenter + -out * radius;
                } else {
                    const nw4r::math::VEC3& rCenter = pinOutline[j];
                    f32 radius = static_cast<f32*>(pPin->pOutlineRadii)[j];
                    local = rCenter + out * radius;
                }

                nw4r::math::VEC3 point;
                nw4r::math::VEC3Transform(&point, pMtx, &local);
                nw4r::math::VEC3 rel = point - floor;
                f32 depth = -nw4r::math::VEC3Dot(&rel, &up);
                if (depth > 0.0f) {
                    // Move the pin out of the plane, and push the point back if
                    // it still moves in
                    nw4r::math::VEC3 prev;
                    nw4r::math::VEC3Transform(&prev, pRestMtx, &local);
                    nw4r::math::VEC3 vel = point - prev;
                    f32 speed = -nw4r::math::VEC3Dot(&vel, &up);
                    RPBowRigidAddMove(pPin,
                                      up * depth * pData->overlapFixRate);

                    if (speed < 0.0f) {
                        continue;
                    }
                    if (speed < depth) {
                        speed = depth;
                    }

                    RPBowRigidPush(pPin, point,
                                   up * (speed * rates[i] + pData->floorPush),
                                   pData->floorTurn, 1, 1);

                    // The foot of a pin makes no sound
                    if (!PIN_HIT(pPin)->hasLaneSound &&
                        pData->playPinLaneSound && j != 0) {
                        f32 volume =
                            (speed - pData->pinLaneMinSpeed) /
                            (pData->pinLaneMaxSpeed - pData->pinLaneMinSpeed);
                        if (volume > 0.0f) {
                            if (volume > 1.0f) {
                                volume = 1.0f;
                            }
                            RPBowSoundStartPinFloor(PIN_HIT(pPin)->pSound,
                                                    isSideLane, volume);
                            PIN_HIT(pPin)->hasLaneSound = true;
                        }
                    }

                    // Friction of the floor. It stops the slide at most.
                    if (i == 0) {
                        nw4r::math::VEC3 slide = vel;
                        slide.y = 0.0f;
                        if (0.0f != slide.x * slide.x + slide.z * slide.z) {
                            nw4r::math::VEC3 friction = -slide;
                            nw4r::math::VEC3Normalize(&friction, &friction);
                            friction *= pData->floorFriction * speed;
                            if (nw4r::math::VEC3Dot(&friction, &friction) >
                                nw4r::math::VEC3Dot(&slide, &slide)) {
                                RPBowRigidPush(pPin, point, -slide,
                                               pData->floorFrictionTurn, 1, 1);
                            } else {
                                RPBowRigidPush(pPin, point, friction,
                                               pData->floorFrictionTurn, 1, 1);
                            }
                        }
                    }
                }
            }
        }
    }
}

/**
 * @brief Collides the pins with each other
 *
 * At the end of a replay, it also stands up the pins that the real throw left.
 */
void RPBowLaneNagitaoshi::CollidePins(BowlingPhysicsData* pData,
                                      ThrowContext* pThrow) {
#define PIN(i) pPinManager->pPinBodies[i]
    if (pThrow->isEnding || pThrow->isOver) {
        for (int i = 0; i < pinCount; i++) {
            if (replayStandingPins.pinBits[i / 30] & 1 << i % 30) {
                RPBowPinStandUp(PIN(i));
            }
        }
    }

    // How close each sphere must be to the center of another pin
    f32 reachSq[16];
    for (int i = 0; i < SPHERE_NUM; i++) {
        f32 reach = 2.4f + PIN(0)->spheres[i].radius;
        reachSq[i] = reach * reach;
    }

    for (int i = 0; i < pinCount - 1; i++) {
        for (int j = i + 1; j < pinCount; j++) {
            // Skip pins that are too far apart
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

            // Find the spheres of each pin that can touch the other pin
            PinSphere* pVecsA = GetPinVecs(PIN(i));
            PinSphere* pVecsB = GetPinVecs(PIN(j));
            bool isNearA[16];
            bool isNearB[16];
            RPBowPoint diff;
            for (int k = 0; k < SPHERE_NUM; k++) {
                const f32& rReach = reachSq[k];
                diff = pVecsA[k].pos - PIN(j)->state.position;
                if (nw4r::math::VEC3Dot(&diff, &diff) < rReach) {
                    isNearA[k] = true;
                } else {
                    isNearA[k] = false;
                }
                diff = pVecsB[k].pos - PIN(i)->state.position;
                if (nw4r::math::VEC3Dot(&diff, &diff) < rReach) {
                    isNearB[k] = true;
                } else {
                    isNearB[k] = false;
                }
            }

            for (int k = 0; k < SPHERE_NUM; k++) {
                if (!isNearA[k]) {
                    continue;
                }

                for (int l = 0; l < SPHERE_NUM; l++) {
                    if (!isNearB[l]) {
                        continue;
                    }

                    // Test the two spheres
                    f32 reach = pVecsA[k].radius + pVecsB[l].radius;
                    nw4r::math::VEC3 delta;
                    delta.x = pVecsA[k].pos.x - pVecsB[l].pos.x;
                    if (delta.x < -reach || delta.x > reach) {
                        continue;
                    }
                    delta.y = pVecsA[k].pos.y - pVecsB[l].pos.y;
                    if (delta.y < -reach || delta.y > reach) {
                        continue;
                    }
                    delta.z = pVecsA[k].pos.z - pVecsB[l].pos.z;
                    if (delta.z < -reach || delta.z > reach) {
                        continue;
                    }

                    f32 distSq = nw4r::math::VEC3Dot(&delta, &delta);
                    if (distSq < reach * reach) {
                        // Push both pins away. The faster one gets less.
                        f32 dist = std::sqrt(distSq);
                        nw4r::math::VEC3 normal;
                        nw4r::math::VEC3Scale(&normal, &delta, 1.0f / dist);
                        nw4r::math::VEC3 relVel =
                            pVecsB[l].move - pVecsA[k].move;
                        f32 speed =
                            0.5f * nw4r::math::VEC3Dot(&normal, &relVel);
                        f32 speedA = static_cast<f32>(std::fabs(
                            nw4r::math::VEC3Dot(&normal, &pVecsA[k].move)));
                        f32 speedB = static_cast<f32>(std::fabs(
                            nw4r::math::VEC3Dot(&normal, &pVecsB[l].move)));
                        f32 depth = 0.5f * (pVecsA[k].radius +
                                            pVecsB[l].radius - dist);
                        if (speedA < gPinSplitMinSpeed) {
                            speedA = gPinSplitMinSpeed;
                        }
                        if (speedB < gPinSplitMinSpeed) {
                            speedB = gPinSplitMinSpeed;
                        }

                        f32 power = depth * pData->pinPushByDepth +
                                    speed * pData->pinPushBySpeed;
                        nw4r::math::VEC3 forceA =
                            normal * power * (speedB / (speedA + speedB));
                        nw4r::math::VEC3 forceB =
                            -normal * power * (speedA / (speedA + speedB));
                        if (speed > 0.0f) {
                            forceA += normal * pData->pinBounce * speed;
                            forceB += -normal * pData->pinBounce * speed;
                        }

                        RPBowRigidPush(PIN(i),
                                       pVecsA[k].pos -
                                           normal * pVecsA[k].radius,
                                       forceA, pData->pinHitTurn, 1, 1);
                        RPBowRigidPush(PIN(j),
                                       pVecsB[l].pos +
                                           normal * pVecsB[l].radius,
                                       forceB, pData->pinHitTurn, 1, 1);

                        // Play one sound for each pair of pins
                        if (!(PIN_HIT(PIN(i))->pinSoundFlags[j / 30] &
                              1 << j % 30) &&
                            pData->playPinPinSound) {
                            f32 volume =
                                (speed - pData->pinPinMinSpeed) /
                                (pData->pinPinMaxSpeed - pData->pinPinMinSpeed);
                            if (volume > 0.0f) {
                                if (volume > 1.0f) {
                                    volume = 1.0f;
                                }
                                RPBowSoundStartPinPin(PIN_HIT(PIN(i))->pSound,
                                                      isSideLane, volume,
                                                      volume);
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
 * @brief Collides a pin with the ball
 *
 * The spin of the ball does not push the pin while the ball is close to a wall.
 */
void RPBowLaneNagitaoshi::CollidePinWithBall(PinPhysicsBody* pPin,
                                             BowlingPhysicsData* pData,
                                             ThrowContext* pThrow,
                                             nw4r::math::MTX34* pMtx,
                                             nw4r::math::MTX34* pRestMtx,
                                             nw4r::math::MTX34* pInvMtx,
                                             f32 power) {
    f32 limit = 0.5f * pData->laneWidth -
                (pData->pinHeight - pData->pinCenterHeight) - 1.8f -
                pData->ballRadius;

    if (pBall->GetPos().x < -limit || pBall->GetPos().x > limit) {
        RPBowLane::CollidePinWithBall(pPin, pData, pThrow, pMtx, pRestMtx,
                                      pInvMtx, 0.0f);
    } else {
        RPBowLane::CollidePinWithBall(pPin, pData, pThrow, pMtx, pRestMtx,
                                      pInvMtx, power);
    }
}

/**
 * @brief Collides the ball with the lane and the walls, plays the sounds and
 * effects, and runs the hidden switch
 */
void RPBowLaneNagitaoshi::CollideBall(BowlingPhysicsData* pData,
                                      ThrowContext* pThrow, bool) {
    // Find the contacts with the lane
    RPBowLaneHit hits[HIT_MAX];
    int num = RPBowKColManagerCheckPowerThrows(
        pLaneBvhData, hits, HIT_MAX, &LANE_BALL->GetPos(),
        GetBallRadius(BALL_VIEW), meshWidth);
    bool isOnWall = false;

    // Find the contacts with the walls
    for (int side = 0; side < 2; side++) {
        for (int i = 0; i < RPBowWall::TRIANGLE_NUM; i++) {
            RPBowWallTriangle* pTri = &walls[side][i];
            RPBowWallContact contact;
            if (!RPBowKColTestTriangle(
                    &contact, &LANE_BALL->GetPos(), &pTri->vertex[0],
                    &pTri->normal, &pTri->edge[0], &pTri->edge[1],
                    &pTri->edge[2], GetBallRadius(BALL_VIEW),
                    pTri->edgeBias)) {
                continue;
            }

            if (num < HIT_MAX) {
                static_cast<RPBowPoint&>(hits[num].normal) = contact.normal;
                hits[num].depth = contact.depth;
                hits[num].pos.x = contact.pos.x;
                hits[num].pos.y = contact.pos.y;
                hits[num].pos.z = contact.pos.z;
                hits[num].type = RPBowLaneHit::EType_Wall;
                if (contact.normal.y > 0.8f) {
                    isOnWall = true;
                }
                num++;
            }

            // Play the effect, but not for the outer side of a wall
            f32 speed = -nw4r::math::VEC3Dot(&contact.normal,
                                             &LANE_BALL->GetVelocity());

            bool isInnerSide = true;
            if (LANE_BALL->GetPos().x > 0.0f) {
                if (contact.normal.x > 0.5f) {
                    isInnerSide = false;
                }
            } else if (contact.normal.x < -0.5f) {
                isInnerSide = false;
            }

            if (speed > 0.0f && contact.normal.y < 0.5f &&
                LANE_BALL->GetPos().z > wallEffectEndZ && isInnerSide) {
                f32 rate =
                    (speed - wallEffectSpeedMin) /
                    (wallEffectSpeedMax - wallEffectSpeedMin);
                if (rate > 0.0f) {
                    if (rate > 1.0f) {
                        rate = 1.0f;
                    }
                    f32 scale =
                        rate * (wallEffectScaleMax - wallEffectScaleMin) +
                        wallEffectScaleMin;
                    f32 radius = gBowlingPhysicsData.ballRadius;
                    nw4r::math::VEC3 pos =
                        GetThrowPos(&throwContext) +
                        -contact.normal * (radius - contact.depth);

                    RPSysEffect effect("Bow_wall_hit02", 0, 0);
                    effect.create();
                    effect.setPos(pos);
                    effect.setScale(nw4r::math::VEC3(scale, scale, scale));
                    effect.update();
                }
            }

            f32 volume = (speed - wallSoundSpeedMin) /
                         (wallSoundSpeedMax - wallSoundSpeedMin);
            if (volume > 0.0f) {
                if (volume > 1.0f) {
                    volume = 1.0f;
                }
                RPBowSoundStart(pSoundObject, SE_TR_Training_Nagitaoshi_HitWall,
                                0, volume);
            }
        }
    }

    // Set up the ball's contacts
    RPBowBallContact contacts[HIT_MAX];
    f32 staticFriction;
    f32 kineticFriction;
    if (pThrow->isDropped) {
        GetFriction(pData, &staticFriction, &kineticFriction, -150.0f);
    } else {
        f32 z = LANE_BALL->GetPos().z;
        GetFriction(pData, &staticFriction, &kineticFriction, z);
    }

    for (int i = 0; i < num; i++) {
        contacts[i] = pThrow->contact;
        contacts[i].normal.x = hits[i].normal.x;
        contacts[i].normal.y = hits[i].normal.y;
        contacts[i].normal.z = hits[i].normal.z;
        contacts[i].depth = hits[i].depth;
        contacts[i].staticFriction = staticFriction;
        contacts[i].kineticFriction = kineticFriction;

        // Behind the lane
        if (LANE_BALL->GetPos().z < pData->laneEndZ) {
            contacts[i].staticFriction = 0.05f;
            contacts[i].kineticFriction = 0.05f;
            contacts[i].restitution = pitBounce;
            contacts[i].spinFriction = 2.0f;
            hasTouchedPit = true;
        }

        if (!pThrow->isBackWallSoundPlayed &&
            hits[i].type == RPBowLaneHit::EType_BackWall) {
            f32 volume =
                (-LANE_BALL->GetVelocity().z - pData->backWallMinSpeed) /
                (pData->backWallMaxSpeed - pData->backWallMinSpeed);
            if (volume > 0.0f) {
                void* pSound = pSoundObject;
                if (volume > 1.0f) {
                    volume = 1.0f;
                }
                RPBowSoundStartBallWall(pSound, isSideLane, volume);
                pThrow->isBackWallSoundPlayed = true;
            }
        }
    }

    // Slow down a dropped ball, a ball behind the lane, and any ball while the
    // throw ends
    if (pThrow->isDropped || pThrow->isEnding ||
        LANE_BALL->GetPos().z < pData->laneEndZ) {
        nw4r::math::VEC3 vel = LANE_BALL->GetVelocity();
        vel.x *= 0.98f;
        vel.z *= 0.98f;
        LANE_BALL->SetVelocity(RPBowVector(vel));
    }

    if (num != 0) {
        if (LANE_BALL->GetPos().z < pData->laneEndZ) {
            BALL_VIEW->spin = BALL_VIEW->spin * 0.95f;
        }

        // Solve the contacts, and add the result to the ball
        EGG::Vector3f response[3];
        LANE_BALL->Collide(
            num, reinterpret_cast<RPSportsUtlModelRigidContact*>(contacts),
            response, NULL, 1);

        f32 volume;
        f32 velY = LANE_BALL->GetVelocity().y;
        LANE_BALL->SetPos(BALL_POS + response[0]);
        LANE_BALL->SetVelocity(BALL_VEL + response[1]);
        BALL_VIEW->spin = BALL_VIEW->spin + response[2];

        // Keep a ball that rolls forward above the minimum speed
        if (LANE_BALL->GetPos().z > pData->laneEndZ && !pThrow->isDropped &&
            !hasTouchedPit && !pThrow->isEnding &&
            LANE_BALL->GetVelocity().z < 0.0f) {
            f32 speed = nw4r::math::VEC3Len(&LANE_BALL->GetVelocity());
            if (0.0f == speed) {
                LANE_BALL->SetVelocity(RPBowVector(
                    nw4r::math::VEC3(0.0f, 0.0f, -pData->ballMinSpeed)));
            } else if (speed < pData->ballMinSpeed) {
                nw4r::math::VEC3 dir;
                nw4r::math::VEC3Normalize(&dir, &LANE_BALL->GetVelocity());
                LANE_BALL->SetVelocity(RPBowVector(dir * pData->ballMinSpeed));
            }
        }

        // Play the sound of a ball that fell onto the lane, or that rolls
        if (LANE_BALL->GetPos().z > pData->laneEndZ) {
            volume = (-velY - pData->ballFallMinSpeed) /
                     (pData->ballFallMaxSpeed - pData->ballFallMinSpeed);
            if (volume > 0.0f) {
                RPBowSoundStartFalloff(pSoundObject, SE_TR_HitFloor,
                                       pThrow->stepCount / 4, volume);
                RPBowSoundStart(pSoundObject, SE_TR_HitFloor_TVSP, isSideLane,
                                volume);
            } else {
                RPBowSoundHoldRoll(pSoundObject, SE_LV_BowlRoll, isSideLane,
                                   nw4r::math::VEC3Len(&LANE_BALL->GetVelocity()) /
                                       pData->rollMaxSpeed);
            }
        }
    }

    // After the first hit, the ball cannot get faster
    if (pThrow->throwState == ThrowContext::EState_Impact) {
        if (nw4r::math::VEC3Len(&LANE_BALL->GetVelocity()) >
            nw4r::math::VEC3Len(reinterpret_cast<nw4r::math::VEC3*>(
                &pThrow->impactVelocity))) {
            nw4r::math::VEC3 dir = LANE_BALL->GetVelocity();
            nw4r::math::VEC3Normalize(&dir, &dir);
            LANE_BALL->SetVelocity(RPBowVector(
                dir * nw4r::math::VEC3Len(reinterpret_cast<nw4r::math::VEC3*>(
                          &pThrow->impactVelocity))));
        }
        pThrow->impactVelocity = LANE_BALL->GetVelocity();
    }

    // The throw is over when the ball leaves the lane over a wall
    f32 edge = 0.5f * gBowlingPhysicsDataNagitaoshi.laneWidth + 2.0f;
    if (LANE_BALL->GetPos().x < -edge || LANE_BALL->GetPos().x > edge) {
        if (pThrow->switchSteps == 0) {
            pThrow->isOver = true;
            hasLeftLane = true;
        }
    }

    // On top of a wall, push the ball down to one side, except in the middle
    if (isOnWall) {
        f32 x = LANE_BALL->GetPos().x;
        f32 half = 0.5f * pData->laneWidth;
        nw4r::math::VEC3 push(0.0f, 0.0f, 0.0f);
        if (x > 0.0f) {
            if (x < half + wallTopInnerX) {
                push.x = -wallTopPush;
            }
            if (x > half + wallTopOuterX) {
                push.x = wallTopPush;
            }
        } else {
            if (x > -half - wallTopInnerX) {
                push.x = wallTopPush;
            }
            if (x < -half - wallTopOuterX) {
                push.x = -wallTopPush;
            }
        }
        LANE_BALL->SetVelocity(BALL_VEL + RPBowVector(push));
    }

    // Test whether the ball hits the hidden switch, or count until the pins get
    // large
    if (pThrow->switchSteps == 0) {
        if (LANE_BALL->GetPos().z < switchZ &&
            LANE_BALL->GetPos().y > switchMinY && lastRow == LAST_STAGE_ROW) {
            pThrow->switchSteps = 1;
            RP_GET_INSTANCE(RPSndAudioMgr)
                ->startSystemSe(SE_TR_Training_Nagitaoshi_YamiSwOn);
        }
    } else {
        pThrow->switchSteps++;
        if (pThrow->switchSteps ==
            (isLiveThrow ? liveSwitchSteps : replaySwitchSteps)) {
            for (int i = 0; i < pinCount; i++) {
                PIN_HIT(pPinManager->pPinBodies[i])->enlargeSteps =
                    ENLARGE_STEPS;
            }
        }
    }
}

/**
 * @brief Applies the gravity to a pin
 */
void RPBowLaneNagitaoshi::MovePin(PinPhysicsBody* pPin,
                                  BowlingPhysicsData* pData) {
    nw4r::math::VEC3 point(0.0f, pData->pinGravity, 0.0f);
    RPBowRigidAddVelocity(pPin, point);
}

void RPBowLaneNagitaoshi::CollidePinWithSweeper(PinPhysicsBody*,
                                                nw4r::math::MTX34*) {}

/**
 * @brief Does nothing: CollidePinWithFloor also handles the walls
 */
void RPBowLaneNagitaoshi::CollidePinWithLane(PinPhysicsBody*,
                                             BowlingPhysicsData*, ThrowContext*,
                                             nw4r::math::MTX34*,
                                             nw4r::math::MTX34*,
                                             nw4r::math::MTX34*, bool) {}

static inline void DrawVertex(f32 x, f32 y, f32 z) {
    RPUtlDrawVertex3D(x, y, z);
}

/**
 * @brief Draws the spheres of the hidden switch, and the debug view of the lane
 *
 * The spheres are there in all stages, but the switch works only in the last.
 */
extern "C" void RPBowLaneNagitaoshiDraw(RPBowLaneNagitaoshi* pLane) {
    BowlingPhysicsData* pData = &gBowlingPhysicsDataNagitaoshi;

    fn_80329350(pLane->pLaneBvhData);

    for (int i = 0; i < pLane->pinCount; i++) {
        if (pLane->pPinManager->pPinBodies[i]->isActive) {
            RPBowPinDebugDraw(pLane->pPinManager->pPinBodies[i],
                              pData->drawPinSpheres != 0,
                              pData->drawPinOutlines != 0,
                              pData->drawPinMarkers != 0);
        }
    }

    pLane->fn_803345F0();
    pLane->DebugDrawFriction(pData);

    if (pLane->isDebugDraw) {
        // Two planes beside the lane
        f32 width = pLane->meshWidth;
        RPUtlDrawBeginStrip(0x8080FF80, 4, 1);
        RPUtlDrawVertex3D(-width, 0.0f, 0.0f);
        RPUtlDrawVertex3D(-width, 0.0f, -300.0f);
        RPUtlDrawVertex3D(-width, 10.0f, 0.0f);
        RPUtlDrawVertex3D(-width, 10.0f, -300.0f);
        RPUtlDrawEndStrip();

        RPUtlDrawBeginStrip(0x8080FF80, 4, 1);
        RPUtlDrawVertex3D(width, 0.0f, 0.0f);
        RPUtlDrawVertex3D(width, 10.0f, 0.0f);
        RPUtlDrawVertex3D(width, 0.0f, -300.0f);
        RPUtlDrawVertex3D(width, 10.0f, -300.0f);
        RPUtlDrawEndStrip();

        // Across the lane: where the pins are removed, the end of the lane, and
        // where the wall effect ends
        width = 50.0f;
        RPUtlDrawBeginStrip(0x8080FF80, 4, 1);
        DrawVertex(-width, 0.0f, pData->pinRemoveZ);
        DrawVertex(-width, 5.0f, pData->pinRemoveZ);
        DrawVertex(width, 0.0f, pData->pinRemoveZ);
        DrawVertex(width, 5.0f, pData->pinRemoveZ);
        RPUtlDrawEndStrip();

        RPUtlDrawBeginStrip(0x80FF8080, 4, 1);
        DrawVertex(-width, 0.0f, pData->laneEndZ);
        DrawVertex(-width, 5.0f, pData->laneEndZ);
        DrawVertex(width, 0.0f, pData->laneEndZ);
        DrawVertex(width, 5.0f, pData->laneEndZ);
        RPUtlDrawEndStrip();

        RPUtlDrawBeginStrip(0x80FFFF80, 4, 1);
        DrawVertex(-width, 0.0f, pLane->wallEffectEndZ);
        DrawVertex(-width, 5.0f, pLane->wallEffectEndZ);
        DrawVertex(width, 0.0f, pLane->wallEffectEndZ);
        DrawVertex(width, 5.0f, pLane->wallEffectEndZ);
        RPUtlDrawEndStrip();

        // The walls, brighter where they face the light
        nw4r::math::VEC3 light(-1.0f, 1.0f, -1.0f);
        nw4r::math::VEC3Normalize(&light, &light);

        for (int side = 0; side < 2; side++) {
            for (int i = 0; i < RPBowWall::TRIANGLE_NUM; i++) {
                RPBowWallTriangle* pTri = &pLane->walls[side][i];
                f32 shade = nw4r::math::VEC3Dot(&pTri->normal, &light);
                if (shade < 0.0f) {
                    shade = 0.0f;
                }

                f32 level = 0.7f * shade + 0.3f;
                int c = 255.0f * level;
                RPUtlDrawBeginStrip(0x80000000 | c | c << 8 | c << 16, 3, 1);
                DrawVertex(pTri->vertex[0].x, pTri->vertex[0].y,
                           pTri->vertex[0].z);
                DrawVertex(pTri->vertex[1].x, pTri->vertex[1].y,
                           pTri->vertex[1].z);
                DrawVertex(pTri->vertex[2].x, pTri->vertex[2].y,
                           pTri->vertex[2].z);
                RPUtlDrawEndStrip();
            }
        }

        // The limits of the push on top of the wall at the positive X side
        f32 line = 0.5f * pData->laneWidth + pLane->wallTopInnerX;
        RPUtlDrawBeginStrip(0x80FFFF80, 4, 1);
        RPUtlDrawVertex3D(line, 0.0f, 0.0f);
        RPUtlDrawVertex3D(line, 0.0f, -300.0f);
        RPUtlDrawVertex3D(line, 10.0f, 0.0f);
        RPUtlDrawVertex3D(line, 10.0f, -300.0f);
        RPUtlDrawEndStrip();

        line = 0.5f * pData->laneWidth + pLane->wallTopOuterX;
        RPUtlDrawBeginStrip(0x80FFFF80, 4, 1);
        RPUtlDrawVertex3D(line, 0.0f, 0.0f);
        RPUtlDrawVertex3D(line, 0.0f, -300.0f);
        RPUtlDrawVertex3D(line, 10.0f, 0.0f);
        RPUtlDrawVertex3D(line, 10.0f, -300.0f);
        RPUtlDrawEndStrip();
    }

    // The hidden switch
    EGG::DrawGX::BeginDrawSphere();
    for (int i = 0; i < 2; i++) {
        nw4r::math::MTX34 mtx;
        PSMTXIdentity(mtx);
        nw4r::math::VEC3 scale(pLane->switchDrawScale, pLane->switchDrawScale,
                               pLane->switchDrawScale);
        nw4r::math::MTX34Scale(&mtx, &scale, &mtx);
        f32 z = pLane->switchDrawZ;
        f32 y = pLane->switchDrawY;
        f32 x = i == 0 ? pLane->switchDrawX : -pLane->switchDrawX;
        nw4r::math::VEC3 pos(x, y, z);
        nw4r::math::MTX34Trans(&mtx, &pos, &mtx);
        EGG::DrawGX::DrawDLWorld(EGG::DrawGX::DL_SPHERE_8X16, mtx,
                                 pLane->switchColor);
    }
}
