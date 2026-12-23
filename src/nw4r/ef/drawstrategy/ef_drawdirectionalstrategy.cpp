#include <nw4r/ef.h>
#include <nw4r/math.h>

#include <revolution/GX.h>

#include <limits>

namespace nw4r {
namespace ef {

inline math::MTX34 CalcLocalTransform(u8 pivotType, f32 px, f32 py, f32 sx,
                                      f32 sy, f32 rate,
                                      const nw4r::math::MTX34& rRot);

inline math::MTX34 CalcRotate(Particle* pParticle, u8 axis);

static u8 directional_tex0_u8[] ALIGN(32) = {0x00, 0x01, 0x00, 0x00,
                                                       0x01, 0x00, 0x01, 0x01};

DrawDirectionalStrategy::DrawDirectionalStrategy() {}

static void DrawQuad(const math::MTX34& rMtx, const math::_VEC3* pPosArray,
                     bool texCoord) {

    math::VEC3 p0, p1, p2, p3;

    math::VEC3Transform(&p0, &rMtx,
                        static_cast<const math::VEC3*>(&pPosArray[0]));
    math::VEC3Transform(&p1, &rMtx,
                        static_cast<const math::VEC3*>(&pPosArray[1]));
    math::VEC3Transform(&p2, &rMtx,
                        static_cast<const math::VEC3*>(&pPosArray[2]));
    math::VEC3Transform(&p3, &rMtx,
                        static_cast<const math::VEC3*>(&pPosArray[3]));

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    {
        GXPosition(p0);
        if (texCoord) {
            GXTexCoord1x8(0);
        }

        GXPosition(p1);
        if (texCoord) {
            GXTexCoord1x8(1);
        }

        GXPosition(p2);
        if (texCoord) {
            GXTexCoord1x8(2);
        }

        GXPosition(p3);
        if (texCoord) {
            GXTexCoord1x8(3);
        }
    }
    GXEnd();
}

static void DrawQuad(const math::VEC3& rP, const math::VEC3& rD1,
                     const math::VEC3& rD2, bool texCoord) {

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    {
        GXPosition(rP - rD1);
        if (texCoord) {
            GXTexCoord1x8(0);
        }

        GXPosition(rP - rD2);
        if (texCoord) {
            GXTexCoord1x8(1);
        }

        GXPosition(rP + rD1);
        if (texCoord) {
            GXTexCoord1x8(2);
        }

        GXPosition(rP + rD2);
        if (texCoord) {
            GXTexCoord1x8(3);
        }
    }
    GXEnd();
}

void DrawDirectionalStrategy::Draw(const DrawInfo& rInfo,
                                   ParticleManager* pManager) {

    InitGraphics(rInfo, pManager);

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    switch (rSetting.typeOption2 & 3) {
    case 0:
    default: {
        DrawDirectional(rInfo, pManager);
        break;
    }

    case 1: {
        DrawDirectionalBillboard(rInfo, pManager);
        break;
    }
    }
}

void DrawDirectionalStrategy::DrawDirectional(const DrawInfo& rInfo,
                                              ParticleManager* pManager) {

    InitGraphics(rInfo, pManager);

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    AheadContext context(*rInfo.GetViewMtx(), pManager);
    CalcAheadFunc pCalcAheadFunc = GetCalcAheadFunc(pManager);

    math::MTX34 glbMtx;
    math::MTX34 posMtx;

    pManager->CalcGlobalMtx(&glbMtx);
    math::MTX34Mult(&posMtx, rInfo.GetViewMtx(), &glbMtx);
    GXLoadPosMtxImm(posMtx, GX_PNMTX0);

    math::MTX34 emitterMtx;
    math::MTX34 glbMtxInv;

    pManager->mManagerEM->CalcGlobalMtx(&emitterMtx);
    math::MTX34Inv(&glbMtxInv, &glbMtx);
    math::MTX34Mult(&emitterMtx, &glbMtxInv, &emitterMtx);

    math::VEC3 emitterAxisY;
    math::VEC3 emitterAxisZ;

    emitterAxisY =
        math::VEC3(emitterMtx._01, emitterMtx._11, emitterMtx._21);
    emitterAxisZ =
        math::VEC3(emitterMtx._02, emitterMtx._12, emitterMtx._22);

    Normalize(&emitterAxisZ);

    for (Particle* pIt = GetYoungestParticle(pManager);
         pIt != NULL && pIt->mPrevAxis.x > 1.0f;
         pIt = GetElderParticle(pManager, pIt)) {

        pIt->mPrevAxis = emitterAxisY;
    }

    f32 px = rSetting.pivotX / 100.0f;
    f32 py = rSetting.pivotY / 100.0f;

    GetFirstDrawParticleFunc pGetFirstFunc = GetGetFirstDrawParticleFunc(
        rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER);

    GetNextDrawParticleFunc pGetNextFunc = GetGetNextDrawParticleFunc(
        rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER);

    bool first = true;

    for (Particle* pParticle = pGetFirstFunc(pManager); pParticle != NULL;
         pParticle = pGetNextFunc(pManager, pParticle)) {

        f32 sx = pParticle->Draw_GetSizeX();
        if (sx < NW4R_MATH_FLT_EPSILON) {
            continue;
        }

        f32 sy = pParticle->Draw_GetSizeY();
        if (sy < NW4R_MATH_FLT_EPSILON) {
            continue;
        }

        f32 rate = 1.0f;

        if (rSetting.typeOption0 != 0) {
            math::VEC3 moveDir;
            pParticle->GetMoveDir(&moveDir);

            rate += 0.5f * math::FSqrt(math::VEC3Dot(&moveDir, &moveDir)) / sy;
        }

        SetupGP(pParticle, rSetting, rInfo, first, false);
        first = false;

        math::MTX34 rotMtx = CalcRotate(pParticle, rSetting.typeAxis);
        math::MTX34 locMtx = CalcLocalTransform(rSetting.typeOption1, px, py,
                                                sx, sy, rate, rotMtx);

        math::VEC3 axisX;
        math::VEC3 axisY;
        math::VEC3 axisZ;

        pCalcAheadFunc(&axisY, &context, pParticle);

        math::VEC3Cross(&axisZ, &pParticle->mPrevAxis, &axisY);
        if (!Normalize(&axisZ)) {
            axisZ = emitterAxisZ;
        }

        math::VEC3Cross(&axisX, &axisY, &axisZ);
        pParticle->mPrevAxis = axisX;

        math::VEC3 pos = pParticle->mParameter.mPosition;

        // clang-format off
        math::MTX34 dirMtx(
            axisX.x, axisY.x, axisZ.x, pos.x,
            axisX.y, axisY.y, axisZ.y, pos.y,
            axisX.z, axisY.z, axisZ.z, pos.z);
        // clang-format on

        math::MTX34 drawMtx;
        math::MTX34Mult(&drawMtx, &dirMtx, &locMtx);

        // clang-format off
        static const math::_VEC3 p[4] = {
            -1.0f, -1.0f, 0.0f,
            -1.0f,  1.0f, 0.0f,
             1.0f,  1.0f, 0.0f,
             1.0f, -1.0f, 0.0f
        };
        // clang-format on

        DrawQuad(drawMtx, p, mNumTexmap > 0);

        if (rSetting.typeOption == EmitterDrawSetting::TYPE_CMN_CROSS) {
            // clang-format off
            static const math::_VEC3 px[4] = {
                0.0f, -1.0f,  1.0f,
                0.0f,  1.0f,  1.0f,
                0.0f,  1.0f, -1.0f,
                0.0f, -1.0f, -1.0f
            };
            // clang-format on

            DrawQuad(drawMtx, px, mNumTexmap > 0);
        }
    }
}

inline math::MTX34 CalcRotate(Particle* pParticle, u8 axis) {
    math::VEC3 rot;
    pParticle->Draw_GetRotate(&rot);

    f32 sx = 0.0f;
    f32 cx = 1.0f;
    f32 sy = 0.0f;
    f32 cy = 1.0f;
    f32 sz = 0.0f;
    f32 cz = 1.0f;

    switch (axis) {
    case AXIS_X: {
        if (rot.x != 0.0f) {
            math::SinCosRad(&sx, &cx, -rot.x);
        }

        // clang-format off
        return math::MTX34(
            1.0f, 0.0f, 0.0f, 0.0f,
            0.0f,   cx,  -sx, 0.0f,
            0.0f,   sx,   cx, 0.0f);
        // clang-format on
    }

    case AXIS_Y: {
        if (rot.y != 0.0f) {
            math::SinCosRad(&sy, &cy, -rot.y);
        }

        // clang-format off
        return math::MTX34(
              cy, 0.0f,   sy, 0.0f,
            0.0f, 1.0f, 0.0f, 0.0f,
             -sy, 0.0f,   cy, 0.0f);
        // clang-format on
    }

    case AXIS_Z: {
        if (rot.z != 0.0f) {
            math::SinCosRad(&sz, &cz, -rot.z);
        }

        // clang-format off
        return math::MTX34(
              cz,  -sz, 0.0f, 0.0f,
              sz,   cz, 0.0f, 0.0f,
            0.0f, 0.0f, 1.0f, 0.0f);
        // clang-format on
    }

    default: {
        if (rot.x != 0.0f) {
            math::SinCosRad(&sx, &cx, -rot.x);
        }

        if (rot.y != 0.0f) {
            math::SinCosRad(&sy, &cy, -rot.y);
        }

        if (rot.z != 0.0f) {
            math::SinCosRad(&sz, &cz, -rot.z);
        }

        f32 sx_sy = sx * sy;
        f32 cx_sy = cx * sy;

        // clang-format off
        return math::MTX34(
            cy * cz,  sx_sy * cz - cx * sz,  cx_sy * cz + sx * sz,  0.0f,
            cy * sz,  sx_sy * sz + cx * cz,  cx_sy * sz - sx * cz,  0.0f,
                -sy,               cy * sx,               cx * cy,  0.0f);
        // clang-format on
    }
    }
}

inline math::MTX34 CalcLocalTransform(u8 pivotType, f32 px, f32 py, f32 sx,
                                      f32 sy, f32 rate,
                                      const nw4r::math::MTX34& rRot) {

    switch (pivotType) {
    case 0: {
        f32 sx_px = sx * px;
        f32 sy_py = sy * (py + rate - 1.0f);
        f32 sy_rate = sy * rate;

        // clang-format off
        return math::MTX34(
            rRot._00 * sx,  rRot._01 * sy_rate,  rRot._02 * sx,  -rRot._00 * sx_px - rRot._01 * sy_py + px,
            rRot._10 * sx,  rRot._11 * sy_rate,  rRot._12 * sx,  -rRot._10 * sx_px - rRot._11 * sy_py + py,
            rRot._20 * sx,  rRot._21 * sy_rate,  rRot._22 * sx,  -rRot._20 * sx_px - rRot._21 * sy_py);
        // clang-format on
    }

    case 1:
    default: {
        f32 sx_px = sx * px;
        f32 sy_py = sy * py;

        // clang-format off
        return math::MTX34(
            rRot._00 * sx,  rRot._02 * sy,  rRot._01 * sx,  -rRot._00 * sx_px - rRot._02 * sy_py + px,
            rRot._10 * sx,  rRot._12 * sy,  rRot._11 * sx,  -rRot._10 * sx_px - rRot._12 * sy_py,
            rRot._20 * sx,  rRot._22 * sy,  rRot._21 * sx,  -rRot._20 * sx_px - rRot._22 * sy_py - py);
        // clang-format on
    }
    }
}

void DrawDirectionalStrategy::DrawDirectionalBillboard(
    const DrawInfo& rInfo, ParticleManager* pManager) {

    InitGraphics(rInfo, pManager);

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    AheadContext context(*rInfo.GetViewMtx(), pManager);
    CalcAheadFunc pCalcAheadFunc = GetCalcAheadFunc(pManager);

    math::MTX34 viewMtx;
    math::MTX34 glbMtx;

    pManager->CalcGlobalMtx(&glbMtx);
    math::MTX34Mult(&viewMtx, rInfo.GetViewMtx(), &glbMtx);
    GXLoadPosMtxImm(mIdentityMtx, GX_PNMTX0);

    f32 vx = math::FSqrt(viewMtx._00 * viewMtx._00 + viewMtx._10 * viewMtx._10 +
                         viewMtx._20 * viewMtx._20);

    f32 vy = math::FSqrt(viewMtx._01 * viewMtx._01 + viewMtx._11 * viewMtx._11 +
                         viewMtx._21 * viewMtx._21);

    f32 vz = math::FSqrt(viewMtx._02 * viewMtx._02 + viewMtx._12 * viewMtx._12 +
                         viewMtx._22 * viewMtx._22);

    for (Particle* pIt = GetYoungestParticle(pManager);
         pIt != NULL && pIt->mPrevAxis.x > 1.0f;
         pIt = GetElderParticle(pManager, pIt)) {

        pIt->mPrevAxis = mZeroVec;
    }

    f32 px = rSetting.pivotX / 100.0f;
    f32 py = rSetting.pivotY / 100.0f;

    GetFirstDrawParticleFunc pGetFirstFunc = GetGetFirstDrawParticleFunc(
        rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER);

    GetNextDrawParticleFunc pGetNextFunc = GetGetNextDrawParticleFunc(
        rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER);

    bool first = true;

    for (Particle* pParticle = pGetFirstFunc(pManager); pParticle != NULL;
         pParticle = pGetNextFunc(pManager, pParticle)) {

        f32 sx = pParticle->Draw_GetSizeX();
        if (sx < NW4R_MATH_FLT_EPSILON) {
            continue;
        }

        f32 sy = pParticle->Draw_GetSizeY();
        if (sy < NW4R_MATH_FLT_EPSILON) {
            continue;
        }

        f32 rate = 1.0f;

        if (rSetting.typeOption0 != 0) {
            math::VEC3 moveDir;
            pParticle->GetMoveDir(&moveDir);

            rate += 0.5f * math::FSqrt(math::VEC3Dot(&moveDir, &moveDir)) / sy;
        }

        SetupGP(pParticle, rSetting, rInfo, first, false);
        first = false;

        math::MTX34 rotMtx = CalcRotate(pParticle, rSetting.typeAxis);
        math::MTX34 locMtx = CalcLocalTransform(rSetting.typeOption1, px, py,
                                                sx, sy, rate, rotMtx);

        math::VEC3 axisX;
        math::VEC3 axisY;
        math::VEC3 axisZ;
        math::VEC3 ahead;

        pCalcAheadFunc(&ahead, &context, pParticle);
        math::VEC3TransformNormal(&ahead, &viewMtx, &ahead);

        axisY = ahead;
        Normalize(&axisY);

        axisX = math::VEC3(ahead.y, -ahead.x, 0.0f);

        if (Normalize(&axisX)) {
            axisZ = math::VEC3(-ahead.x * ahead.z, -ahead.y * ahead.z,
                               ahead.x * ahead.x + ahead.y * ahead.y);
        } else {
            math::VEC3Cross(&axisX, &ahead, &pParticle->mPrevAxis);
            if (!Normalize(&axisX)) {
                axisX = mXUnitVec;
            }

            math::VEC3Cross(&axisZ, &axisX, &ahead);
        }

        Normalize(&axisZ);
        pParticle->mPrevAxis = axisZ;

        math::VEC3 pos;
        math::VEC3Transform(&pos, &viewMtx, &pParticle->mParameter.mPosition);

        // clang-format off
        math::MTX34 dirMtx(
            vx * axisX.x, vy * axisY.x, vz * axisZ.x, pos.x,
            vx * axisX.y, vy * axisY.y, vz * axisZ.y, pos.y,
            vx * axisX.z, vy * axisY.z, vz * axisZ.z, pos.z);
        // clang-format on

        math::MTX34 drawMtx;
        math::MTX34Mult(&drawMtx, &dirMtx, &locMtx);

        math::VEC3 center(drawMtx._03, drawMtx._13, drawMtx._23);

        math::VEC3 d1(drawMtx._00 + drawMtx._01, drawMtx._10 + drawMtx._11,
                      drawMtx._20 + drawMtx._21);
        math::VEC3 d2(drawMtx._00 - drawMtx._01, drawMtx._10 - drawMtx._11,
                      drawMtx._20 - drawMtx._21);

        DrawQuad(center, d1, d2, mNumTexmap > 0);

        if (rSetting.typeOption == EmitterDrawSetting::TYPE_CMN_CROSS) {
            math::VEC3 d1(drawMtx._01 + drawMtx._02, drawMtx._11 + drawMtx._12,
                          drawMtx._21 + drawMtx._22);
            math::VEC3 d2(drawMtx._01 - drawMtx._02, drawMtx._11 - drawMtx._12,
                          drawMtx._21 - drawMtx._22);

            DrawQuad(center, d1, d2, mNumTexmap > 0);
        }
    }
}

void DrawDirectionalStrategy::InitGraphics(const DrawInfo& rInfo,
                                           ParticleManager* pManager) {

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    InitTexture(rSetting);
    InitTev(rSetting, rInfo);
    InitColor(pManager, rSetting, rInfo);

    GXEnableTexOffsets(GX_TEXCOORD0, TRUE, TRUE);

    GXSetArray(GX_VA_TEX0, directional_tex0_u8, 2);

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);

    if (mNumTexmap > 0) {
        GXSetVtxDesc(GX_VA_TEX0, GX_INDEX8);
    }

    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U8, 0);

    GXSetCurrentMtx(GX_PNMTX0);
}

DrawStrategyImpl::CalcAheadFunc
DrawDirectionalStrategy::GetCalcAheadFunc(ParticleManager* pManager) {

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    switch (rSetting.typeDir) {
    case EmitterDrawSetting::AHEAD_DIR_SPEED: {
        return CalcAhead_Speed;
    }

    case EmitterDrawSetting::AHEAD_DIR_EMITTER_CENTER: {
        return CalcAhead_EmitterCenter;
    }

    case EmitterDrawSetting::AHEAD_DIR_EMITTER_DESIGN: {
        return CalcAhead_EmitterDesign;
    }

    case EmitterDrawSetting::AHEAD_DIR_PARTICLE: {
        return CalcAhead_Particle;
    }

    case EmitterDrawSetting::AHEAD_CMN_NODESIGN: {
        return CalcAhead_NoDesign;
    }

    case EmitterDrawSetting::AHEAD_DIR_PARTICLE_BOTH: {
        return CalcAhead_ParticleBoth;
    }

    default: {
        return CalcAhead_Speed;
    }
    }
}

} // namespace ef
} // namespace nw4r
