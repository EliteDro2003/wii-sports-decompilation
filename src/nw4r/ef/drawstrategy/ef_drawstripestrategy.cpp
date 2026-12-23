#include <nw4r/ef.h>
#include <nw4r/math.h>

#include <revolution/GX.h>

namespace nw4r {
namespace ef {

DrawStripeStrategy::DrawStripeStrategy() {}

// The name of this function is a guess, the caller inlines it.
static inline math::MTX34 CalcLocalMtx(Particle* pParticle, f32 pivotX) {
    math::VEC3 rot;
    pParticle->Draw_GetRotate(&rot);

    f32 size = pParticle->Draw_GetSizeX();
    f32 cx = size * math::CosRad(rot.y);
    f32 sx = size * math::SinRad(rot.y);

    // clang-format off
    return math::MTX34(
          cx, 0.0f,  -sx, pivotX - cx * pivotX,
        0.0f, 1.0f, 0.0f, 0.0f,
          sx, 0.0f,   cx, -sx * pivotX);
    // clang-format on
}

inline void DrawStripeStrategy::DrawParticle(AheadContextStripe* pContext, int flags,
                                      Particle* pParticle,
                                      CalcAheadStripeFunc pCalcAheadFunc,
                                      const math::VEC3& rPos,
                                      const math::VEC3& rEdge0,
                                      const math::VEC3& rEdge1, f32 pivotX,
                                      f32 texCoord) {

    if (pParticle == NULL) {
        pParticle = GetYoungestDrawParticle(pContext->mCommon.mParticleManager);
    }

    math::VEC3 ahead;
    pCalcAheadFunc(&ahead, pContext, pParticle);

    math::MTX34 drawMtx;
    math::MTX34 axisMtx = CalcAxisMtx(pContext, flags, pParticle, ahead, rPos);
    math::MTX34 locMtx = CalcLocalMtx(pParticle, pivotX);
    math::MTX34Mult(&drawMtx, &axisMtx, &locMtx);

    math::VEC3 p0;
    math::VEC3 p1;
    math::VEC3Transform(&p0, &drawMtx, &rEdge0);
    math::VEC3Transform(&p1, &drawMtx, &rEdge1);

    GXPosition3f32(p0.x, p0.y, p0.z);
    if (flags & STRIPE_FLAG_TEXTURE) {
        GXTexCoord2f32(1.0f, texCoord);
    }

    GXPosition3f32(p1.x, p1.y, p1.z);
    if (flags & STRIPE_FLAG_TEXTURE) {
        GXTexCoord2f32(0.0f, texCoord);
    }
}

void DrawStripeStrategy::DrawStripe(AheadContextStripe* pContext, int flags,
                                    const math::VEC3& rEdge0,
                                    const math::VEC3& rEdge1) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER;

    GetFirstDrawParticleFunc pGetFirstFunc =
        GetGetFirstDrawParticleFunc(drawOrder);

    GetNextDrawParticleFunc pGetNextFunc =
        GetGetNextDrawParticleFunc(drawOrder);

    int num = GetNumDrawParticle(pManager);
    f32 pivotX = 0.01f * rSetting.pivotX;

    int connect = rSetting.typeOption2 & EmitterDrawSetting::STRIPE_CONNECT_MASK;
    bool connectRing = connect == EmitterDrawSetting::STRIPE_CONNECT_RING;
    bool connectEmitter = connect == EmitterDrawSetting::STRIPE_CONNECT_EMITTER;

    if (connectRing || connectEmitter) {
        num++;
    }

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, num * 2);

    f32 texRate;

    switch (GetStripeTexmapType(rSetting)) {
    case EmitterDrawSetting::STRIPE_TEXMAP_STRETCH:
    default: {
        texRate = 1.0f / (num - 1);
        break;
    }

    case EmitterDrawSetting::STRIPE_TEXMAP_REPEAT: {
        texRate = 1.0f;
        break;
    }
    }

    int idx;
    int step;

    switch (rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER) {
    case 0: {
        idx = 0;
        step = 1;
        break;
    }

    case 1:
    default: {
        idx = num - 1;
        step = -1;
        break;
    }
    }

    if (connectEmitter && drawOrder == 0) {
        DrawParticle(pContext, flags, NULL, pCalcAheadFunc,
                     pContext->mCommon.mEmitterCenter, rEdge0, rEdge1, pivotX,
                     texRate * idx);
        idx += step;
    }

    for (Particle* pIt = pGetFirstFunc(pManager); pIt != NULL;
         pIt = pGetNextFunc(pManager, pIt), idx += step) {

        DrawParticle(pContext, flags, pIt, pCalcAheadFunc,
                     pIt->mParameter.mPosition, rEdge0, rEdge1, pivotX,
                     texRate * idx);
    }

    if (connectRing) {
        Particle* pFirst = pGetFirstFunc(pManager);

        DrawParticle(pContext, flags, pFirst, pCalcAheadFunc,
                     pFirst->mParameter.mPosition, rEdge0, rEdge1, pivotX,
                     texRate * idx);
    }

    if (connectEmitter && drawOrder != 0) {
        DrawParticle(pContext, flags, NULL, pCalcAheadFunc,
                     pContext->mCommon.mEmitterCenter, rEdge0, rEdge1, pivotX,
                     texRate * idx);
    }

    GXEnd();
}

void DrawStripeStrategy::CalcVertexTube(
    VertexTube* pVertex, AheadContextStripe* pContext, int flags,
    Particle* pParticle, CalcAheadStripeFunc pCalcAheadFunc, f32 pivotX,
    f32 pivotY, f32 texCoord) {

    math::VEC3 ahead;
    pCalcAheadFunc(&ahead, pContext, pParticle);

    math::MTX34 axisMtx = CalcAxisMtx(pContext, flags, pParticle, ahead,
                                      pParticle->mParameter.mPosition);

    math::VEC3 rot;
    pParticle->Draw_GetRotate(&rot);

    f32 sizeX = pParticle->Draw_GetSizeX();
    f32 sizeY = pParticle->Draw_GetSizeY();

    f32 s, c;
    math::SinCosRad(&s, &c, rot.y);

    // clang-format off
    math::MTX34 locMtx(
        c * sizeX, 0.0f, -s * sizeY, pivotX - pivotX * (c * sizeX) + pivotY * (s * sizeY),
             0.0f, 1.0f,       0.0f, 0.0f,
        s * sizeX, 0.0f,  c * sizeY, pivotY - pivotX * (s * sizeX) - pivotY * (c * sizeY));
    // clang-format on

    math::MTX34 drawMtx;
    math::MTX34Mult(&drawMtx, &axisMtx, &locMtx);

    pVertex->mCenter = math::VEC3(drawMtx._03, drawMtx._13, drawMtx._23);
    math::VEC3TransformNormal(&pVertex->mX, &drawMtx, &mXUnitVec);
    math::VEC3TransformNormal(&pVertex->mZ, &drawMtx, &mZUnitVec);
    pVertex->mTexCoord = texCoord;
}

void DrawStripeStrategy::DrawTubeSegment(const VertexTube& rVertex0,
                                         const VertexTube& rVertex1, int flags,
                                         int numDivision,
                                         const Trigonometric* pTrigonometric) {

    f32 texRate = 1.0f / numDivision;

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, numDivision * 2 + 2);

    if (flags & STRIPE_FLAG_ELDERS_FIRST) {
        for (int i = 0; i <= numDivision; pTrigonometric++, i++) {
            f32 s = pTrigonometric->mSin;
            f32 c = pTrigonometric->mCos;

            GXPosition(rVertex0.mX * c +
                       rVertex0.mZ * s + rVertex0.mCenter);
            if (flags & STRIPE_FLAG_TEXTURE) {
                GXTexCoord2f32(texRate * i, rVertex0.mTexCoord);
            }

            GXPosition(rVertex1.mX * c +
                       rVertex1.mZ * s + rVertex1.mCenter);
            if (flags & STRIPE_FLAG_TEXTURE) {
                GXTexCoord2f32(texRate * i, rVertex1.mTexCoord);
            }
        }
    } else {
        for (int i = 0; i <= numDivision; pTrigonometric++, i++) {
            f32 s = pTrigonometric->mSin;
            f32 c = pTrigonometric->mCos;

            GXPosition(rVertex1.mX * c +
                       rVertex1.mZ * s + rVertex1.mCenter);
            if (flags & STRIPE_FLAG_TEXTURE) {
                GXTexCoord2f32(texRate * i, rVertex1.mTexCoord);
            }

            GXPosition(rVertex0.mX * c +
                       rVertex0.mZ * s + rVertex0.mCenter);
            if (flags & STRIPE_FLAG_TEXTURE) {
                GXTexCoord2f32(texRate * i, rVertex0.mTexCoord);
            }
        }
    }

    GXEnd();
}

void DrawStripeStrategy::DrawStripeTube_ConnectNone(
    AheadContextStripe* pContext, int flags) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER;

    GetFirstDrawParticleFunc pGetFirstFunc =
        GetGetFirstDrawParticleFunc(drawOrder);

    GetNextDrawParticleFunc pGetNextFunc =
        GetGetNextDrawParticleFunc(drawOrder);

    f32 pivotX = 0.01f * rSetting.pivotX;
    f32 pivotY = 0.01f * rSetting.pivotY;

    int num = GetNumDrawParticle(pManager);

    f32 texRate;

    switch (GetStripeTexmapType(rSetting)) {
    case EmitterDrawSetting::STRIPE_TEXMAP_STRETCH:
    default: {
        texRate = 1.0f / (num - 1);
        break;
    }

    case EmitterDrawSetting::STRIPE_TEXMAP_REPEAT: {
        texRate = 1.0f;
        break;
    }
    }

    int idx = 0;
    int step = 1;

    if (drawOrder != 0) {
        idx = num - 1;
        step = -1;
    }

    VertexTube cur;
    VertexTube prev;

    Particle* pIt = pGetFirstFunc(pManager);

    CalcVertexTube(&cur, pContext, flags, pIt, pCalcAheadFunc, pivotX,
                   pivotY, texRate * idx);
    idx += step;

    for (pIt = pGetNextFunc(pManager, pIt); pIt != NULL;
         pIt = pGetNextFunc(pManager, pIt), idx += step) {

        prev = cur;

        CalcVertexTube(&cur, pContext, flags, pIt, pCalcAheadFunc, pivotX,
                       pivotY, texRate * idx);

        DrawTubeSegment(prev, cur, flags, rSetting.typeOption0,
                        pContext->mTrigonometric);
    }
}

void DrawStripeStrategy::DrawStripeTube_ConnectRing(
    AheadContextStripe* pContext, int flags) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER;

    GetFirstDrawParticleFunc pGetFirstFunc =
        GetGetFirstDrawParticleFunc(drawOrder);

    GetNextDrawParticleFunc pGetNextFunc =
        GetGetNextDrawParticleFunc(drawOrder);

    f32 pivotX = 0.01f * rSetting.pivotX;
    f32 pivotY = 0.01f * rSetting.pivotY;

    int num = GetNumDrawParticle(pManager);

    f32 texRate;

    switch (GetStripeTexmapType(rSetting)) {
    case EmitterDrawSetting::STRIPE_TEXMAP_STRETCH:
    default: {
        texRate = 1.0f / num;
        break;
    }

    case EmitterDrawSetting::STRIPE_TEXMAP_REPEAT: {
        texRate = 1.0f;
        break;
    }
    }

    int idx = 0;
    int step = 1;

    if (drawOrder != 0) {
        idx = num;
        step = -1;
    }

    VertexTube cur;
    VertexTube prev;
    VertexTube first;

    Particle* pIt = pGetFirstFunc(pManager);

    CalcVertexTube(&first, pContext, flags, pIt, pCalcAheadFunc, pivotX,
                   pivotY, texRate * idx);
    idx += step;
    cur = first;

    for (pIt = pGetNextFunc(pManager, pIt); pIt != NULL;
         pIt = pGetNextFunc(pManager, pIt), idx += step) {

        prev = cur;

        CalcVertexTube(&cur, pContext, flags, pIt, pCalcAheadFunc, pivotX,
                       pivotY, texRate * idx);

        DrawTubeSegment(prev, cur, flags, rSetting.typeOption0,
                        pContext->mTrigonometric);
    }

    first.mTexCoord = texRate * idx;
    DrawTubeSegment(cur, first, flags, rSetting.typeOption0,
                    pContext->mTrigonometric);
}

void DrawStripeStrategy::DrawStripeTube_ConnectEmitter(
    AheadContextStripe* pContext, int flags) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER;

    GetFirstDrawParticleFunc pGetFirstFunc =
        GetGetFirstDrawParticleFunc(drawOrder);

    GetNextDrawParticleFunc pGetNextFunc =
        GetGetNextDrawParticleFunc(drawOrder);

    f32 pivotX = 0.01f * rSetting.pivotX;
    f32 pivotY = 0.01f * rSetting.pivotY;

    int num = GetNumDrawParticle(pManager);

    f32 texRate;

    switch (GetStripeTexmapType(rSetting)) {
    case EmitterDrawSetting::STRIPE_TEXMAP_STRETCH:
    default: {
        texRate = 1.0f / num;
        break;
    }

    case EmitterDrawSetting::STRIPE_TEXMAP_REPEAT: {
        texRate = 1.0f;
        break;
    }
    }

    int idx = 0;
    int step = 1;

    if (drawOrder != 0) {
        idx = num;
        step = -1;
    }

    VertexTube cur;
    VertexTube prev;

    Particle* pIt = pGetFirstFunc(pManager);

    CalcVertexTube(&prev, pContext, flags, pIt, pCalcAheadFunc, pivotX,
                   pivotY, texRate * idx);
    idx += step;

    cur = prev;
    cur.mTexCoord = texRate * idx;

    Particle* pYoungest = GetYoungestDrawParticle(pManager);
    prev.mCenter +=
        pContext->mCommon.mEmitterCenter - pYoungest->mParameter.mPosition;
    idx += step;

    DrawTubeSegment(prev, cur, flags, rSetting.typeOption0,
                    pContext->mTrigonometric);

    for (pIt = pGetNextFunc(pManager, pIt); pIt != NULL;
         pIt = pGetNextFunc(pManager, pIt), idx += step) {

        prev = cur;

        CalcVertexTube(&cur, pContext, flags, pIt, pCalcAheadFunc, pivotX,
                       pivotY, texRate * idx);

        DrawTubeSegment(prev, cur, flags, rSetting.typeOption0,
                        pContext->mTrigonometric);
    }
}

void DrawStripeStrategy::DrawStripeTube(AheadContextStripe* pContext,
                                        int flags) {

    const EmitterDrawSetting& rSetting =
        *pContext->mCommon.mParticleManager->mResource->GetEmitterDrawSetting();

    int numDivision = rSetting.typeOption0;
    if (numDivision < 3) {
        return;
    }

    Trigonometric* pIt;
    Trigonometric* pTrigonometric = static_cast<Trigonometric*>(
        __alloca((numDivision + 1) * sizeof(Trigonometric)));

    if (pTrigonometric == NULL) {
        return;
    }

    f32 angle = 360.0f / numDivision;
    pTrigonometric[0].mCos = 1.0f;
    pTrigonometric[0].mSin = 0.0f;

    pIt = pTrigonometric + 1;

    for (int i = 1; i < numDivision; pIt++, i++) {
        math::SinCosDeg(&pIt->mSin, &pIt->mCos, angle * i);
    }

    pTrigonometric[numDivision].mCos = 1.0f;
    pTrigonometric[numDivision].mSin = 0.0f;

    pContext->mTrigonometric = pTrigonometric;

    switch (rSetting.typeOption2 & EmitterDrawSetting::STRIPE_CONNECT_MASK) {
    case EmitterDrawSetting::STRIPE_CONNECT_NONE:
    default: {
        GXSetCullMode(GX_CULL_FRONT);
        DrawStripeTube_ConnectNone(pContext, flags);
        GXSetCullMode(GX_CULL_BACK);
        DrawStripeTube_ConnectNone(pContext, flags);
        break;
    }

    case EmitterDrawSetting::STRIPE_CONNECT_RING: {
        GXSetCullMode(GX_CULL_FRONT);
        DrawStripeTube_ConnectRing(pContext, flags);
        GXSetCullMode(GX_CULL_BACK);
        DrawStripeTube_ConnectRing(pContext, flags);
        break;
    }

    case EmitterDrawSetting::STRIPE_CONNECT_EMITTER: {
        GXSetCullMode(GX_CULL_FRONT);
        DrawStripeTube_ConnectEmitter(pContext, flags);
        GXSetCullMode(GX_CULL_BACK);
        DrawStripeTube_ConnectEmitter(pContext, flags);
        break;
    }
    }
}

void DrawStripeStrategy::Draw(const DrawInfo& rInfo,
                              ParticleManager* pManager) {

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    int num = GetNumDrawParticle(pManager);
    if (num == 0) {
        return;
    }

    AheadContextStripe context(*rInfo.GetViewMtx(), pManager);
    math::VEC3 prevAxis = GetInitialPrevAxis(rSetting, context);

    for (Particle* pIt = GetYoungestParticle(pManager); pIt != NULL;
         pIt = GetElderParticle(pManager, pIt)) {

        if (pIt->mPrevAxis.x <= 1.0f) {
            break;
        }

        pIt->mPrevAxis = prevAxis;
    }

    int drawOrder = rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER;

    int flags = (rSetting.typeOption == EmitterDrawSetting::ASSIST_ST_BILLBOARD
                     ? STRIPE_FLAG_BILLBOARD
                     : 0) |
                (rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER
                     ? STRIPE_FLAG_ELDERS_FIRST
                     : 0);

    int connect = rSetting.typeOption2 & EmitterDrawSetting::STRIPE_CONNECT_MASK;

    if ((connect == EmitterDrawSetting::STRIPE_CONNECT_RING && num < 3) ||
        (connect == EmitterDrawSetting::STRIPE_CONNECT_NONE && num < 2)) {

        CalcAheadStripeFunc pCalcAheadFunc =
            reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

        GetFirstDrawParticleFunc pGetFirstFunc =
            GetGetFirstDrawParticleFunc(drawOrder);

        GetNextDrawParticleFunc pGetNextFunc =
            GetGetNextDrawParticleFunc(drawOrder);

        for (Particle* pIt = pGetFirstFunc(pManager); pIt != NULL;
             pIt = pGetNextFunc(pManager, pIt)) {
            math::VEC3 ahead;
            pCalcAheadFunc(&ahead, &context, pIt);

            // Only updates the previous axis of the particle
            CalcAxisMtx(&context, flags, pIt, ahead,
                        pIt->mParameter.mPosition);
        }
    } else {
        InitGraphics(rInfo, pManager);

        flags |= mNumTexmap > 0 ? STRIPE_FLAG_TEXTURE : 0;

        math::MTX34 posMtx;
        math::MTX34Mult(&posMtx, rInfo.GetViewMtx(),
                        &context.mCommon.mParticleManagerMtx);
        GXLoadPosMtxImm(posMtx, GX_PNMTX0);

        if (flags & STRIPE_FLAG_BILLBOARD) {
            math::MTX34 posMtxInv;

            if (math::MTX34Inv(&posMtxInv, &posMtx)) {
                context.mScreenAxisZ =
                    math::VEC3(posMtxInv._02, posMtxInv._12, posMtxInv._22);
            } else {
                context.mScreenAxisZ = math::VEC3(0.0f, 0.0f, 1.0f);
            }
        }

        Particle* pFirst = GetGetFirstDrawParticleFunc(
            rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER)(pManager);

        SetupGP(pFirst, rSetting, rInfo, true, false);

        switch (rSetting.typeOption) {
        default: {
            DrawStripe(&context, flags, math::VEC3(1.0f, 0.0f, 0.0f),
                       math::VEC3(-1.0f, 0.0f, 0.0f));

            if (rSetting.typeOption == EmitterDrawSetting::ASSIST_ST_CROSS) {
                DrawStripe(&context, flags, math::VEC3(0.0f, 0.0f, -1.0f),
                           math::VEC3(0.0f, 0.0f, 1.0f));
            }
            break;
        }

        case EmitterDrawSetting::ASSIST_ST_TUBE: {
            DrawStripeTube(&context, flags);
            break;
        }
        }
    }
}

math::VEC3
DrawStripeStrategy::GetInitialPrevAxis(const EmitterDrawSetting& rSetting,
                                       const AheadContextStripe& rContext) {

    math::VEC3 axis;

    switch (rSetting.typeOption2 & EmitterDrawSetting::STRIPE_INITIAL_AXIS_MASK) {
    case EmitterDrawSetting::STRIPE_INITIAL_AXIS_X: {
        math::VEC3TransformNormal(&axis, &rContext.mCommon.mEmitterMtx,
                                  &mXUnitVec);
        math::VEC3TransformNormal(
            &axis, &rContext.mCommon.mParticleManagerMtxInv, &axis);
        break;
    }

    case EmitterDrawSetting::STRIPE_INITIAL_AXIS_EMITTER_Y:
    default: {
        axis = rContext.mCommon.mEmitterAxisY;
        return axis;
    }

    case EmitterDrawSetting::STRIPE_INITIAL_AXIS_Z: {
        math::VEC3TransformNormal(&axis, &rContext.mCommon.mEmitterMtx,
                                  &mZUnitVec);
        math::VEC3TransformNormal(
            &axis, &rContext.mCommon.mParticleManagerMtxInv, &axis);
        break;
    }

    case EmitterDrawSetting::STRIPE_INITIAL_AXIS_XYZ: {
        math::VEC3 diagonal(1.0f, 1.0f, 1.0f);

        math::VEC3TransformNormal(&axis, &rContext.mCommon.mEmitterMtx,
                                  &diagonal);
        math::VEC3TransformNormal(
            &axis, &rContext.mCommon.mParticleManagerMtxInv, &axis);
        break;
    }
    }

    if (!Normalize(&axis)) {
        axis = rContext.mCommon.mEmitterAxisY;
    }

    return axis;
}

void DrawStripeStrategy::InitGraphics(const DrawInfo& rInfo,
                                      ParticleManager* pManager) {

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    InitTexture(rSetting);
    InitTev(rSetting, rInfo);
    InitColor(pManager, rSetting, rInfo);

    GXEnableTexOffsets(GX_TEXCOORD0, TRUE, TRUE);

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);

    if (mNumTexmap > 0) {
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    }

    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    GXSetCurrentMtx(GX_PNMTX0);
}

DrawStrategyImpl::CalcAheadFunc
DrawStripeStrategy::GetCalcAheadFunc(ParticleManager* pManager) {

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    switch (rSetting.typeDir) {
    case EmitterDrawSetting::AHEAD_ST_SPEED: {
        return CalcAhead_Speed;
    }

    case EmitterDrawSetting::AHEAD_ST_EMITTER_CENTER: {
        return CalcAhead_EmitterCenter;
    }

    case EmitterDrawSetting::AHEAD_ST_EMITTER_DESIGN: {
        return CalcAhead_EmitterDesign;
    }

    case EmitterDrawSetting::AHEAD_ST_PARTICLE: {
        return reinterpret_cast<CalcAheadFunc>(CalcAhead_Particle_Stripe);
    }

    case EmitterDrawSetting::AHEAD_CMN_NODESIGN: {
        return CalcAhead_NoDesign;
    }

    case EmitterDrawSetting::AHEAD_ST_PARTICLE_BOTH: {
        switch (rSetting.typeOption2 &
                EmitterDrawSetting::STRIPE_CONNECT_MASK) {

        case EmitterDrawSetting::STRIPE_CONNECT_RING: {
            return reinterpret_cast<CalcAheadFunc>(CalcAhead_ParticleBoth_Ring);
        }

        case EmitterDrawSetting::STRIPE_CONNECT_EMITTER: {
            return reinterpret_cast<CalcAheadFunc>(
                CalcAhead_ParticleBoth_Origin);
        }

        default: {
            return reinterpret_cast<CalcAheadFunc>(
                CalcAhead_ParticleBoth_Stripe);
        }
        }
    }

    default: {
        return CalcAhead_Speed;
    }
    }
}

void DrawStripeStrategy::CalcAhead_Particle_Stripe(
    math::VEC3* pAxisY, AheadContextStripe* pContext, Particle* pParticle) {

    Particle* pYounger =
        GetYoungerDrawParticle(pContext->mCommon.mParticleManager, pParticle);

    if (pYounger != NULL) {
        math::VEC3Sub(pAxisY, &pParticle->mParameter.mPosition,
                      &pYounger->mParameter.mPosition);
    } else {
        math::VEC3Sub(pAxisY, &pParticle->mParameter.mPosition,
                      &pContext->mCommon.mEmitterCenter);
    }

    if (!Normalize(pAxisY)) {
        *pAxisY = pContext->mCommon.mEmitterAxisY;
    }
}

void DrawStripeStrategy::CalcAhead_ParticleBoth_Stripe(
    math::VEC3* pAxisY, AheadContextStripe* pContext, Particle* pParticle) {

    Particle* pElder =
        GetElderDrawParticle(pContext->mCommon.mParticleManager, pParticle);

    Particle* pYounger =
        GetYoungerDrawParticle(pContext->mCommon.mParticleManager, pParticle);

    math::VEC3 elderDir(0.0f, 0.0f, 0.0f);

    if (pElder != NULL) {
        math::VEC3Sub(&elderDir, &pElder->mParameter.mPosition,
                      &pParticle->mParameter.mPosition);

        if (!Normalize(&elderDir)) {
            elderDir = math::VEC3(0.0f, 0.0f, 0.0f);
        }
    }

    math::VEC3 youngerDir(0.0f, 0.0f, 0.0f);

    if (pYounger != NULL) {
        math::VEC3Sub(&youngerDir, &pYounger->mParameter.mPosition,
                      &pParticle->mParameter.mPosition);

        if (!Normalize(&youngerDir)) {
            youngerDir = math::VEC3(0.0f, 0.0f, 0.0f);
        }
    }

    math::VEC3Sub(pAxisY, &elderDir, &youngerDir);

    if (!Normalize(pAxisY)) {
        *pAxisY = pContext->mCommon.mEmitterAxisY;
    }
}

void DrawStripeStrategy::CalcAhead_ParticleBoth_Ring(
    math::VEC3* pAxisY, AheadContextStripe* pContext, Particle* pParticle) {

    Particle* pElder =
        GetElderDrawParticle(pContext->mCommon.mParticleManager, pParticle);

    if (pElder == NULL) {
        pElder = GetYoungestDrawParticle(pContext->mCommon.mParticleManager);
    }

    Particle* pYounger =
        GetYoungerDrawParticle(pContext->mCommon.mParticleManager, pParticle);

    if (pYounger == NULL) {
        pYounger = GetOldestDrawParticle(pContext->mCommon.mParticleManager);
    }

    math::VEC3 elderDir;
    math::VEC3Sub(&elderDir, &pElder->mParameter.mPosition,
                  &pParticle->mParameter.mPosition);

    if (!Normalize(&elderDir)) {
        elderDir = math::VEC3(0.0f, 0.0f, 0.0f);
    }

    math::VEC3 youngerDir;
    math::VEC3Sub(&youngerDir, &pYounger->mParameter.mPosition,
                  &pParticle->mParameter.mPosition);

    if (!Normalize(&youngerDir)) {
        youngerDir = math::VEC3(0.0f, 0.0f, 0.0f);
    }

    math::VEC3Sub(pAxisY, &elderDir, &youngerDir);

    if (!Normalize(pAxisY)) {
        *pAxisY = pContext->mCommon.mEmitterAxisY;
    }
}

void DrawStripeStrategy::CalcAhead_ParticleBoth_Origin(
    math::VEC3* pAxisY, AheadContextStripe* pContext, Particle* pParticle) {

    Particle* pElder =
        GetElderDrawParticle(pContext->mCommon.mParticleManager, pParticle);

    Particle* pYounger =
        GetYoungerDrawParticle(pContext->mCommon.mParticleManager, pParticle);

    math::VEC3 elderDir(0.0f, 0.0f, 0.0f);

    if (pElder != NULL) {
        math::VEC3Sub(&elderDir, &pElder->mParameter.mPosition,
                      &pParticle->mParameter.mPosition);
        Normalize(&elderDir);
    }

    math::VEC3 youngerDir;

    if (pYounger != NULL) {
        math::VEC3Sub(&youngerDir, &pYounger->mParameter.mPosition,
                      &pParticle->mParameter.mPosition);
    } else {
        math::VEC3Sub(&youngerDir, &pContext->mCommon.mEmitterCenter,
                      &pParticle->mParameter.mPosition);
    }

    Normalize(&youngerDir);

    math::VEC3Sub(pAxisY, &elderDir, &youngerDir);

    if (!Normalize(pAxisY)) {
        *pAxisY = pContext->mCommon.mEmitterAxisY;
    }
}

} // namespace ef
} // namespace nw4r
