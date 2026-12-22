// NOTE: The value is inferred. RPTnsObjPool::FreeAll and the constructors of the
// pool are only called, not inlined, with a limit below the default. With 320,
// GetCell is inlined too.
#pragma inline_max_size(256)

#include <Pack/RPSports/RPTnsScene/RPTnsWall.h>

#include <Pack/RPGraphics.h>
#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsBallManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsField.h>
#include <Pack/RPSports/RPTnsScene/RPTnsMain.h>
#include <Pack/RPSports/RPTnsScene/RPTnsObjManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsPlayerMoveWalkBase.h>
#include <Pack/RPSports/RPTnsScene/RPTnsRuleKabeuchi.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSequenceManager.h>
#include <Pack/RPSports/RPTnsScene/RPTnsSound.h>
#include <Pack/RPUtility/RPUtlCollisionChecker.h>
#include <Pack/RPUtility/RPUtlGameResourceMgr.h>
#include <Pack/RPUtility/RPUtlRand.h>
#include <Pack/RPUtility/RPUtlSimpleShadow.h>

#include <egg/gfxe.h>

#include <nw4r/math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>
#include <revolution/OS.h>

#include <cstring>

// NOTE: The functions are written in reverse address order (-inline deferred).

// TODO: First draft. Not matched yet: GetCell, CollideBall, SubCalc, OnReset,
// and Collide, DrawFlying, DrawFixed, HitBall and the constructor of the block.
// The destructor of RPTnsWall must also come before the one of the block.

// TODO: use RPUtlCollisionBox.h
struct RPUtlBoxShape {
    nw4r::math::_VEC3 corners[8]; // at 0x0
    nw4r::math::_VEC3 normals[6]; // at 0x60
};
struct RPUtlBoxPushOut {
    nw4r::math::VEC3 normal; // at 0x0
    f32 depth;               // at 0xC
};
struct RPUtlBoxEdge {
    u8 corner; // at 0x0, index of the first corner
    u8 normal; // at 0x1, index of the direction
};
extern "C" {
extern const RPUtlBoxEdge lbl_80383990[12];
void fn_801CBE70(RPUtlBoxShape* pBox);
void fn_801CBB98(RPUtlBoxShape* pOut, const nw4r::math::VEC3& rCenter,
                 const RPUtlDir& rDir, const nw4r::math::VEC3& rHalf);
bool fn_801CBE74(const nw4r::math::VEC3& rPoint,
                 const nw4r::math::VEC3& rCenter, const RPUtlDir& rDir,
                 const nw4r::math::VEC3& rHalf, RPUtlBoxPushOut* pOut);
}

//! Vertices of a block (1.14 fixed point)
static const s16 sBlockPositions[8][3] ALIGN(32) = {
    {-0x2000, 0x2000, 0x2000},   {0x2000, 0x2000, 0x2000},
    {0x2000, 0x2000, -0x2000},   {-0x2000, 0x2000, -0x2000},
    {0x2000, -0x2000, -0x2000},  {-0x2000, -0x2000, -0x2000},
    {-0x2000, -0x2000, 0x2000},  {0x2000, -0x2000, 0x2000},
};
static const s16 sBlockNormals[6][3] ALIGN(32) = {
    {0, 0x4000, 0},  {0, 0, 0x4000},  {0x4000, 0, 0},
    {-0x4000, 0, 0}, {0, 0, -0x4000}, {0, -0x4000, 0},
};
static const s16 sBlockTexCoords[12][2] ALIGN(32) = {
    {0, 0},           {0x1555, 0},      {0x2AAA, 0},      {0x4000, 0},
    {0, 0x2000},      {0x1555, 0x2000}, {0x2AAA, 0x2000}, {0x4000, 0x2000},
    {0, 0x4000},      {0x1555, 0x4000}, {0x2AAA, 0x4000}, {0x4000, 0x4000},
};

//! Color of an intact block
static const GXColor sColorFull = {255, 255, 255, 255};
//! Color of a block without strength
static const GXColor sColorWeak = {64, 64, 64, 255};

/******************************************************************************
 *
 * RPTnsWallBlock
 *
 ******************************************************************************/
RPTnsWallBlock::RPTnsWallBlock() : mpOwner(NULL) {}

void RPTnsWallBlock::Move() {
    if (mState != EState_Flying) {
        return;
    }

    mVelocity.x *= 0.9985f;
    mVelocity.y *= 0.9985f;
    mVelocity.z *= 0.9985f;

    mAngularVelocity.x *= 0.9985f;
    mAngularVelocity.y *= 0.9985f;
    mAngularVelocity.z *= 0.9985f;

    mVelocity.y += -0.005f;

    mPos.x += mVelocity.x;
    mPos.y += mVelocity.y;
    mPos.z += mVelocity.z;

    f32 speed = nw4r::math::VEC3Len(&mAngularVelocity);

    if (speed > 0.0f) {
        nw4r::math::VEC3 axis;
        RPUtlDirMath::WorldToLocal(&axis, mDir, mAngularVelocity);

        nw4r::math::MTX34 mtx;
        nw4r::math::MTX34RotAxisRad(&mtx, &axis, speed);
        RPUtlDirMath::MultLocal(&mDir, mDir, mtx);
    }

    mPosRange.Clear();
    mVelocityRange.Clear();
    mAngularRange.Clear();
}

void RPTnsWallBlock::CollideField() {
    if (mState != EState_Flying) {
        return;
    }

    RPUtlCollisionChecker* pChecker = RPTnsMain::GetInstance()
                                          ->GetObjManager()
                                          ->mpField->GetCollision();

    nw4r::math::VEC3 size(4.0f, 4.0f, 4.0f);
    pChecker->SetBox(&mPos, &mDir.x, &size);

    RPUtlCollisionChecker::Hit hit;
    while (pChecker->Next(&hit)) {
        Collide(&hit.pos, &hit.normal, hit.depth, 0.5f, 0.1f);
    }
}

BOOL RPTnsWallBlock::HitBall(RPTnsBall* pBall, BOOL force) {
    if (mState != EState_Fixed) {
        return FALSE;
    }

    f32 dx = mPos.x - pBall->GetPos().x;
    f32 dy = mPos.y - pBall->GetPos().y;
    f32 range = 20.0f * pBall->mSpeedRate + 20.0f;

    f32 ratio = nw4r::math::FSqrt(dx * dx + dy * dy) / range;
    if (ratio >= 1.0f) {
        ratio = 1.0f;
    }

    f32 damage = 1.0f - ratio;
    damage *= damage;
    damage *= damage;

    mPos.z = -2.0f - 4.0f * (1.0f - mStrength);
    mStrength -= damage * (0.7f * pBall->mSpeedRate);

    if (force || mStrength < 0.0f) {
        mState = EState_Flying;
        mStrength = 0.0f;

        nw4r::math::VEC3 dir(dx, dy, -6.0f);
        if (!RPUtlDirMath::Normalize(&dir, dir)) {
            dir.x = dir.y = 0.0f;
            dir.z = -1.0f;
        }

        f32 lenSq = dir.x * dir.x + dir.y * dir.y;
        f32 speed;
        f32 spin;

        if (0.0f == lenSq) {
            speed = 0.5f;
            spin = 0.05f;
        } else {
            f32 power = pBall->mSpeedRate * pBall->mSpeedRate / lenSq;

            speed = 0.2f * power;
            if (speed > 0.5f) {
                speed = 0.5f;
            }

            spin = 0.01f * power;
            if (spin > 0.05f) {
                spin = 0.05f;
            }
        }

        mVelocity.x = dir.x * speed;
        mVelocity.y = dir.y * speed;
        mVelocity.z = dir.z * speed;

        nw4r::math::VEC3Cross(&mAngularVelocity, &mVelocity,
                              &RPUtlDirMath::VEC3_Z);
        if (!RPUtlDirMath::Normalize(&mAngularVelocity, mAngularVelocity)) {
            mAngularVelocity.x = RPUtlDirMath::VEC3_ZERO.x;
            mAngularVelocity.y = RPUtlDirMath::VEC3_ZERO.y;
            mAngularVelocity.z = RPUtlDirMath::VEC3_ZERO.z;
        } else {
            nw4r::math::VEC3Scale(&mAngularVelocity, &mAngularVelocity, spin);
        }

        RPSysEffect effect("Tns_wall_break", 0, 0);
        effect.create();
        effect.setPos(mPos);
        effect.update();
        return TRUE;
    }

    return FALSE;
}

void RPTnsWallBlock::DrawFixed(void* pDisplayList, u32 size) {
    if (mState != EState_Fixed) {
        return;
    }

    nw4r::math::MTX34 mtx;
    nw4r::math::VEC3 scale(4.0f, 4.0f, 4.0f);
    GXColor color;
    f32 weak = 1.0f - mStrength;
    color.r = sColorFull.r * mStrength + sColorWeak.r * weak;
    color.g = sColorFull.g * mStrength + sColorWeak.g * weak;
    color.b = sColorFull.b * mStrength + sColorWeak.b * weak;
    color.a = 0;

    RPUtlDirMath::MakeMtx(&mtx, mPos, mDir, scale);
    PSMTXConcat(RPUtlSimpleShadow::GetViewMtx(), mtx, mtx);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXLoadNrmMtxImm(mtx, GX_PNMTX0);
    GXSetChanMatColor(GX_COLOR0A0, color);
    GXCallDisplayList(pDisplayList, size);
}

void RPTnsWallBlock::DrawFlying(void* pDisplayList, u32 size) {
    if (mState != EState_Flying) {
        return;
    }

    nw4r::math::MTX34 mtx;
    nw4r::math::VEC3 scale(4.0f, 4.0f, 4.0f);
    GXColor color;
    f32 weak = 1.0f - mStrength;
    color.r = sColorFull.r * mStrength + sColorWeak.r * weak;
    color.g = sColorFull.g * mStrength + sColorWeak.g * weak;
    color.b = sColorFull.b * mStrength + sColorWeak.b * weak;
    color.a = mAlpha * (sColorFull.a * mStrength + sColorWeak.a * weak);

    RPUtlDirMath::MakeMtx(&mtx, mPos, mDir, scale);
    PSMTXConcat(RPUtlSimpleShadow::GetViewMtx(), mtx, mtx);
    GXLoadPosMtxImm(mtx, GX_PNMTX0);
    GXLoadNrmMtxImm(mtx, GX_PNMTX0);
    GXSetChanMatColor(GX_COLOR0A0, color);
    GXCallDisplayList(pDisplayList, size);
}

/**
 * @brief Random integer that uses every bit of the state
 */
static inline int RandInt() {
    RPUtlRand::NextLcg();
    RPUtlRand::NextLfsr();
    return (RPUtlRand::sLcgState ^ RPUtlRand::sLfsrState) >> 1;
}

void RPTnsWallBlock::Reset(const nw4r::math::VEC3& rPos) {
    mPos.x = RPUtlDirMath::VEC3_ZERO.x;
    mPos.y = RPUtlDirMath::VEC3_ZERO.y;
    mPos.z = RPUtlDirMath::VEC3_ZERO.z;
    mVelocity.x = RPUtlDirMath::VEC3_ZERO.x;
    mVelocity.y = RPUtlDirMath::VEC3_ZERO.y;
    mVelocity.z = RPUtlDirMath::VEC3_ZERO.z;
    mDir = RPUtlDirMath::DIR_IDENTITY;
    mAngularVelocity.x = RPUtlDirMath::VEC3_ZERO.x;
    mAngularVelocity.y = RPUtlDirMath::VEC3_ZERO.y;
    mAngularVelocity.z = RPUtlDirMath::VEC3_ZERO.z;
    mStrength = 1.0f;
    mAlpha = 1.0f;
    mState = EState_Fixed;
    mPos.x = rPos.x;
    mPos.y = rPos.y;
    mPos.z = rPos.z;

    switch (RandInt() % 6) {
    case 0: {
        mDir.x.x = RPUtlDirMath::VEC3_Y.x;
        mDir.x.y = RPUtlDirMath::VEC3_Y.y;
        mDir.x.z = RPUtlDirMath::VEC3_Y.z;
        mDir.y.x = RPUtlDirMath::VEC3_Z.x;
        mDir.y.y = RPUtlDirMath::VEC3_Z.y;
        mDir.y.z = RPUtlDirMath::VEC3_Z.z;
        mDir.z.x = RPUtlDirMath::VEC3_X.x;
        mDir.z.y = RPUtlDirMath::VEC3_X.y;
        mDir.z.z = RPUtlDirMath::VEC3_X.z;
        break;
    }

    case 1: {
        mDir = RPUtlDirMath::DIR_IDENTITY;
        break;
    }

    case 2: {
        mDir.x.x = RPUtlDirMath::VEC3_Z.x;
        mDir.x.y = RPUtlDirMath::VEC3_Z.y;
        mDir.x.z = RPUtlDirMath::VEC3_Z.z;
        mDir.y.x = RPUtlDirMath::VEC3_X.x;
        mDir.y.y = RPUtlDirMath::VEC3_X.y;
        mDir.y.z = RPUtlDirMath::VEC3_X.z;
        mDir.z.x = RPUtlDirMath::VEC3_Y.x;
        mDir.z.y = RPUtlDirMath::VEC3_Y.y;
        mDir.z.z = RPUtlDirMath::VEC3_Y.z;
        break;
    }

    case 3: {
        nw4r::math::VEC3Scale(&mDir.x, &RPUtlDirMath::VEC3_Z, -1.0f);
        mDir.y.x = RPUtlDirMath::VEC3_Y.x;
        mDir.y.y = RPUtlDirMath::VEC3_Y.y;
        mDir.y.z = RPUtlDirMath::VEC3_Y.z;
        mDir.z.x = RPUtlDirMath::VEC3_X.x;
        mDir.z.y = RPUtlDirMath::VEC3_X.y;
        mDir.z.z = RPUtlDirMath::VEC3_X.z;
        break;
    }

    case 4: {
        nw4r::math::VEC3Scale(&mDir.x, &RPUtlDirMath::VEC3_X, -1.0f);
        mDir.y.x = RPUtlDirMath::VEC3_Y.x;
        mDir.y.y = RPUtlDirMath::VEC3_Y.y;
        mDir.y.z = RPUtlDirMath::VEC3_Y.z;
        nw4r::math::VEC3Scale(&mDir.z, &RPUtlDirMath::VEC3_Z, -1.0f);
        break;
    }

    case 5: {
        mDir.x.x = RPUtlDirMath::VEC3_X.x;
        mDir.x.y = RPUtlDirMath::VEC3_X.y;
        mDir.x.z = RPUtlDirMath::VEC3_X.z;
        nw4r::math::VEC3Scale(&mDir.y, &RPUtlDirMath::VEC3_Z, -1.0f);
        mDir.z.x = RPUtlDirMath::VEC3_Y.x;
        mDir.z.y = RPUtlDirMath::VEC3_Y.y;
        mDir.z.z = RPUtlDirMath::VEC3_Y.z;
        break;
    }
    }
}

BOOL RPTnsWallBlock::Collide(const nw4r::math::VEC3* pPoint,
                             const nw4r::math::VEC3* pNormal, f32 depth,
                             f32 friction, f32 bounce) {
    nw4r::math::VEC3 push;
    push.x = pNormal->x * depth;
    push.y = pNormal->y * depth;
    push.z = pNormal->z * depth;
    mPosRange.Add(push);

    f32 speed = nw4r::math::VEC3Len(&mAngularVelocity);
    nw4r::math::VEC3 axis;
    if (speed > 0.0f) {
        f32 inv = 1.0f / speed;
        axis.x = mAngularVelocity.x * inv;
        axis.y = mAngularVelocity.y * inv;
        axis.z = mAngularVelocity.z * inv;
    } else {
        axis.x = RPUtlDirMath::VEC3_ZERO.x;
        axis.y = RPUtlDirMath::VEC3_ZERO.y;
        axis.z = RPUtlDirMath::VEC3_ZERO.z;
    }

    nw4r::math::VEC3 arm;
    nw4r::math::VEC3Sub(&arm, pPoint, &mPos);
    f32 armSq = arm.x * arm.x + arm.y * arm.y + arm.z * arm.z;

    // Speed of the block at the contact point
    f32 dot = arm.x * axis.x + arm.y * axis.y + arm.z * axis.z;
    f32 distSq = armSq - dot * dot;
    f32 dist = distSq > 0.0f ? nw4r::math::FSqrt(distSq) : 0.0f;
    f32 surface = speed * dist;
    nw4r::math::VEC3 tangent = RPUtlDirMath::VEC3_ZERO;
    nw4r::math::VEC3Cross(&tangent, &axis, &arm);
    f32 tangentLen = nw4r::math::VEC3Len(&tangent);
    if (0.0f == tangentLen) {
        tangent.x = RPUtlDirMath::VEC3_ZERO.x;
        tangent.y = RPUtlDirMath::VEC3_ZERO.y;
        tangent.z = RPUtlDirMath::VEC3_ZERO.z;
    } else {
        f32 scale = surface / tangentLen;
        tangent.x *= scale;
        tangent.y *= scale;
        tangent.z *= scale;
    }

    nw4r::math::VEC3 rel;
    rel.x = mVelocity.x + tangent.x;
    rel.y = mVelocity.y + tangent.y;
    rel.z = mVelocity.z + tangent.z;

    f32 power =
        -pNormal->x * rel.x - pNormal->y * rel.y - pNormal->z * rel.z;
    if (power <= 0.0f) {
        return FALSE;
    }

    nw4r::math::VEC3 slip;
    slip.x = pNormal->x * power + rel.x;
    slip.y = pNormal->y * power + rel.y;
    slip.z = pNormal->z * power + rel.z;

    f32 slipLen = nw4r::math::VEC3Len(&slip);
    f32 limit = power * friction;
    if (slipLen > limit) {
        f32 scale = limit / slipLen;
        slip.x *= scale;
        slip.y *= scale;
        slip.z *= scale;
    }

    power *= 1.0f + bounce;
    nw4r::math::VEC3 force;
    force.x = pNormal->x * power - slip.x;
    force.y = pNormal->y * power - slip.y;
    force.z = pNormal->z * power - slip.z;
    f32 forceLen = nw4r::math::VEC3Len(&force);
    if (0.0f == forceLen) {
        return FALSE;
    }

    // The closer the force passes to the center, the more it moves the block
    f32 inv = 1.0f / forceLen;
    nw4r::math::VEC3 dir;
    dir.x = force.x * inv;
    dir.y = force.y * inv;
    dir.z = force.z * inv;
    dot = dir.x * arm.x + dir.y * arm.y + dir.z * arm.z;
    distSq = armSq - dot * dot;
    dist = distSq > 0.0f ? nw4r::math::FSqrt(distSq) : 0.0f;
    f32 rate = (50.0f - dist) / 50.0f;
    if (rate < 0.0f) {
        rate = 0.0f;
    }

    push.x = force.x * rate;
    push.y = force.y * rate;
    push.z = force.z * rate;
    mVelocityRange.Add(push);

    force.x -= push.x;
    force.y -= push.y;
    force.z -= push.z;

    // The rest turns the block
    f32 armLen = nw4r::math::FSqrt(armSq);
    if (0.0f == armLen) {
        return TRUE;
    }

    inv = 1.0f / armLen;
    nw4r::math::VEC3 armDir;
    armDir.x = arm.x * inv;
    armDir.y = arm.y * inv;
    armDir.z = arm.z * inv;
    dot = armDir.x * force.x + armDir.y * force.y + armDir.z * force.z;
    force.x = (force.x - armDir.x * dot) * 2.5f;
    force.y = (force.y - armDir.y * dot) * 2.5f;
    force.z = (force.z - armDir.z * dot) * 2.5f;
    forceLen = nw4r::math::VEC3Len(&force);

    nw4r::math::VEC3 torque;
    nw4r::math::VEC3Cross(&torque, &arm, &force);
    f32 torqueLen = nw4r::math::VEC3Len(&torque);
    if (0.0f == torqueLen) {
        return TRUE;
    }

    f32 scale = forceLen / torqueLen;
    torque.x *= scale;
    torque.y *= scale;
    torque.z *= scale;
    mAngularRange.Add(torque);
    return TRUE;
}

/******************************************************************************
 *
 * RPTnsWall
 *
 ******************************************************************************/
RPTnsWall::RPTnsWall() {
    mpPool = new RPTnsObjPool<RPTnsWallBlock>(cBlockNum);

    int i = cBlockNum - 1;
    do {
        mpPool->Get(i)->mpOwner = this;
    } while (--i >= 0);

    CreateDisplayList();
}

void RPTnsWall::LoadResource() {
    mpTexture = static_cast<EGG::ResTIMG*>(
        RPUtlGameResourceMgr::instance()->GetFile(
            "bti/block.bti", RPUtlGameResourceMgr::EArchive_GameCommon));
}

void RPTnsWall::OnReset() {
    mpPool->FreeAll();

    nw4r::math::VEC3 pos;
    pos.z = -2.0f;

    int row = cRowNum - 1;
    do {
        pos.y = 4.0f * (0.5f + row);

        int col = cColNum - 1;
        do {
            mpPool->Alloc();
            pos.x = 4.0f * (-39.5f + col);
            GetBlock(col, row)->Reset(pos);
        } while (--col >= 0);
    } while (--row >= 0);

    unk18 = 0;
}

void RPTnsWall::SubCalc() {
    RPTnsWallBlock* pBlock;

    mpPool->Rewind();
    while ((pBlock = mpPool->Next()) != NULL) {
        pBlock->Move();
    }

    nw4r::math::VEC3 size(2.0f, 2.0f, 2.0f);
    f32 diagonal = nw4r::math::FSqrt(48.0f);

    int i = mpPool->GetNum() - 1;
    do {
        RPTnsWallBlock* pFlying = mpPool->Get(i);

        if (pFlying->mState == RPTnsWallBlock::EState_Flying) {
            RPUtlBoxShape box;
            fn_801CBE70(&box);
            fn_801CBB98(&box, pFlying->mPos, pFlying->mDir, size);

            f32 reach = 0.5f * diagonal;
            int left, top, right, bottom;
            GetCell(pFlying->mPos.x - reach, pFlying->mPos.y + reach, &left,
                    &top);
            GetCell(pFlying->mPos.x + reach, pFlying->mPos.y - reach, &right,
                    &bottom);

            for (int row = bottom; row <= top; row++) {
                for (int col = left; col <= right; col++) {
                    RPTnsWallBlock* pFixed = GetBlock(col, row);

                    if (pFixed->mState != RPTnsWallBlock::EState_Fixed) {
                        continue;
                    }

                    BOOL isHit = FALSE;

                    int edge = 11;
                    do {
                        const RPUtlBoxEdge& rEdge = lbl_80383990[edge];
                        const nw4r::math::VEC3& rCorner =
                            static_cast<const nw4r::math::VEC3&>(
                                box.corners[rEdge.corner]);
                        const nw4r::math::_VEC3& rNormal =
                            box.normals[rEdge.normal];

                        int step = 3;
                        do {
                            nw4r::math::VEC3 point = rCorner;
                            f32 dist = step * 0.25f;
                            point.x += rNormal.x * dist;
                            point.y += rNormal.y * dist;
                            point.z += rNormal.z * dist;

                            RPUtlBoxPushOut out;
                            if (fn_801CBE74(point, pFixed->mPos, pFixed->mDir,
                                            size, &out)) {
                                pFlying->Collide(&point, &out.normal,
                                                 out.depth, 0.3f, 0.1f);
                                isHit = TRUE;
                            }
                        } while (--step >= 0);
                    } while (--edge >= 0);

                    if (!isHit) {
                        nw4r::math::VEC3 diff;
                        nw4r::math::VEC3Sub(&diff, &pFlying->mPos,
                                            &pFixed->mPos);
                        f32 len = nw4r::math::VEC3Len(&diff);

                        if (len < 2.0f) {
                            f32 depth = 2.0f - len;
                            nw4r::math::VEC3 normal;

                            if (0.0f == len) {
                                normal.x = RPUtlDirMath::VEC3_Y.x;
                                normal.y = RPUtlDirMath::VEC3_Y.y;
                                normal.z = RPUtlDirMath::VEC3_Y.z;
                            } else {
                                f32 inv = 1.0f / len;
                                normal.x = diff.x * inv;
                                normal.y = diff.y * inv;
                                normal.z = diff.z * inv;
                            }

                            nw4r::math::VEC3 point;
                            point.x = pFlying->mPos.x - 2.0f * normal.x;
                            point.y = pFlying->mPos.y - 2.0f * normal.y;
                            point.z = pFlying->mPos.z - 2.0f * normal.z;
                            pFlying->Collide(&point, &normal, depth, 0.3f,
                                             0.1f);
                        }
                    }
                }
            }
        }
    } while (--i >= 0);

    mpPool->Rewind();
    while ((pBlock = mpPool->Next()) != NULL) {
        pBlock->CollideField();
    }

    mpPool->Rewind();
    while ((pBlock = mpPool->Next()) != NULL) {
        pBlock->ApplyCollision();
    }
}

void RPTnsWall::Calc() {
    mpPool->Rewind();

    RPTnsWallBlock* pBlock;
    while ((pBlock = mpPool->Next()) != NULL) {
        pBlock->Calc();
    }
}

void RPTnsWall::CollideBall(RPTnsBall* pBall, int isReal) {
    if (pBall->mHitFlags & RPTnsBall::EHit_Unk4) {
        return;
    }

    f32 radius = RPTnsMain::GetInstance()->GetBallManager()->mRadius;

    if (pBall->GetPos().z >= radius) {
        return;
    }
    if (pBall->GetPos().z <= -8.0f) {
        return;
    }

    f32 limit = 160.0f + radius;
    if (pBall->GetPos().x >= limit) {
        return;
    }
    if (pBall->GetPos().x <= -limit) {
        return;
    }
    if (pBall->GetPos().y >= 64.0f + radius) {
        return;
    }

    int left, top, right, bottom;
    f32 half = 0.5f * radius;
    GetCell(pBall->GetPos().x - half, pBall->GetPos().y + half, &left, &top);
    GetCell(pBall->GetPos().x + half, pBall->GetPos().y - half, &right,
            &bottom);

    int row, col;
    for (row = bottom; row <= top; row++) {
        for (col = left; col <= right; col++) {
            if (!GetBlock(col, row)->IsBroken()) {
                goto hit;
            }
        }
    }

    // The ball is in a hole
    if (isReal && pBall->GetPos().z < 0.0f) {
        BOOL isBreak = FALSE;
        GetCell(pBall->GetPos().x - radius, pBall->GetPos().y + radius, &left,
                &top);
        GetCell(pBall->GetPos().x + radius, pBall->GetPos().y - radius, &right,
                &bottom);

        for (row = bottom; row <= top; row++) {
            for (col = left; col <= right; col++) {
                RPTnsWallBlock* pBlock = GetBlock(col, row);
                if (!pBlock->IsBroken()) {
                    isBreak |= pBlock->HitBall(pBall, TRUE);
                }
            }
        }

        if (isBreak) {
            pBall->PlaySound(1, 0);
        }
    }
    return;

hit:
    if (pBall->Collide(&RPUtlDirMath::VEC3_Z, radius - pBall->GetPos().z, 0.0f,
                       0.8f)) {
        pBall->mpPlayer = NULL;
        pBall->AddHit(RPTnsBall::EHit_Wall);

        if (isReal) {
            GetCell(pBall->GetPos().x - 40.0f, pBall->GetPos().y + 40.0f,
                    &left, &top);
            GetCell(pBall->GetPos().x + 40.0f, pBall->GetPos().y - 40.0f,
                    &right, &bottom);

            BOOL isBreak = FALSE;
            for (row = bottom; row <= top; row++) {
                for (col = left; col <= right; col++) {
                    isBreak |= GetBlock(col, row)->HitBall(pBall, FALSE);
                }
            }

            RPTnsSound* pSound =
                static_cast<RPTnsSound*>(pBall->mpSoundObject);
            if (isBreak) {
                pSound->startSound(1u, 0);
            } else {
                pSound->startSound(26u, 0);
            }

            RPTnsMain::GetInstance()
                ->GetSequenceManager()
                ->mpRuleKabeuchi->NotifyBallEvent(pBall, 12);
        }
    }
}

void RPTnsWall::CollidePlayer(RPTnsPlayerMoveWalkBase* pMove,
                              const nw4r::math::VEC3* pPos, int part,
                              void* pArg, f32 radius) {
    if (pArg != NULL && part == 1 && unk18 != 0 && pPos->z < 40.0f + radius) {
        nw4r::math::VEC3 offset(0.0f, 0.0f, 20.0f - pPos->z);
        pMove->SetTargetRate(&offset, 0.0f);
        unk18 = 0;
    }
}

void RPTnsWall::GetCell(f32 x, f32 y, int* pCol, int* pRow) {
    x += 160.0f;
    int col = x * 0.25f;
    if (col < 0) {
        col = 0;
    } else if (col >= cColNum) {
        col = cColNum - 1;
    }

    int row = y * 0.25f;
    if (row < 0) {
        row = 0;
    } else if (row >= cRowNum) {
        row = cRowNum - 1;
    }

    *pCol = col;
    *pRow = row;
}

void RPTnsWall::Draw() {
    SetupGX();
    GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaUpdate(TRUE);

    mpPool->Rewind();

    RPTnsWallBlock* pBlock;
    while ((pBlock = mpPool->Next()) != NULL) {
        pBlock->DrawFixed(mpDisplayList, mDisplayListSize);
    }
}

void RPTnsWall::DrawAfterBall() {
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetAlphaUpdate(FALSE);

    mpPool->Rewind();

    RPTnsWallBlock* pBlock;
    while ((pBlock = mpPool->Next()) != NULL) {
        pBlock->DrawFlying(mpDisplayList, mDisplayListSize);
    }
}

void RPTnsWall::SetupGX() {
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX8);
    GXSetVtxDesc(GX_VA_NRM, GX_INDEX8);
    GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 14);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_S16, 14);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 14);
    GXSetArray(GX_VA_POS, sBlockPositions, sizeof(sBlockPositions[0]));
    GXSetArray(GX_VA_NRM, sBlockNormals, sizeof(sBlockNormals[0]));
    GXSetArray(GX_VA_TEX0, sBlockTexCoords, sizeof(sBlockTexCoords[0]));

    u32 lightMask;
    GXColor ambColor;
    RPGrpModelManager::GetCurrent()->GetLightManager(0)->LoadLightSetGD(
        0, &lightMask, NULL, NULL, NULL, &ambColor);

    GXSetChanAmbColor(GX_COLOR0A0, ambColor);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, TRUE, GX_SRC_REG, GX_SRC_REG,
                  static_cast<GXLightID>(lightMask), GX_DF_CLAMP, GX_AF_SPOT);
    GXSetChanCtrl(GX_COLOR1A1, FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL,
                  GX_DF_NONE, GX_AF_NONE);

    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    EGG::DrawGX::LoadTexture(mpTexture, GX_TEXMAP0);

    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC,
                    GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, TRUE,
                    GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA,
                    GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, TRUE,
                    GX_TEVPREV);

    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetCullMode(GX_CULL_BACK);
    GXSetZMode(TRUE, GX_LESS, TRUE);
}

static inline void BlockVertex(u8 pos, u8 nrm, u8 tex) {
    GXPosition1x8(pos);
    GXNormal1x8(nrm);
    GXTexCoord1x8(tex);
}

void RPTnsWall::CreateDisplayList() {
    u8 buffer[1024] ALIGN(32);
    std::memset(buffer, 0, sizeof(buffer));
    DCInvalidateRange(buffer, sizeof(buffer));

    GXBeginDisplayList(buffer, sizeof(buffer));
    GXBegin(GX_QUADS, GX_VTXFMT0, 24);
    {
        BlockVertex(3, 0, 4);
        BlockVertex(2, 0, 0);
        BlockVertex(1, 0, 1);
        BlockVertex(0, 0, 5);

        BlockVertex(0, 1, 1);
        BlockVertex(1, 1, 2);
        BlockVertex(7, 1, 6);
        BlockVertex(6, 1, 5);

        BlockVertex(1, 2, 3);
        BlockVertex(2, 2, 7);
        BlockVertex(4, 2, 6);
        BlockVertex(7, 2, 2);

        BlockVertex(6, 3, 9);
        BlockVertex(5, 3, 8);
        BlockVertex(3, 3, 4);
        BlockVertex(0, 3, 5);

        BlockVertex(5, 4, 10);
        BlockVertex(4, 4, 9);
        BlockVertex(2, 4, 5);
        BlockVertex(3, 4, 6);

        BlockVertex(4, 5, 11);
        BlockVertex(5, 5, 10);
        BlockVertex(6, 5, 6);
        BlockVertex(7, 5, 7);
    }
    GXEnd();

    mDisplayListSize = ROUND_UP(GXEndDisplayList(), 32);
    mpDisplayList = new (32) u8[mDisplayListSize];
    std::memcpy(mpDisplayList, buffer, mDisplayListSize);
    DCFlushRange(mpDisplayList, mDisplayListSize);
}
