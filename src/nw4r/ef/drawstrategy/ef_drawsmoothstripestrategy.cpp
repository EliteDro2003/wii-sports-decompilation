#include <nw4r/ef.h>
#include <nw4r/math.h>

#include <revolution/GX.h>

namespace nw4r {
namespace ef {

DrawSmoothStripeStrategy::DrawSmoothStripeStrategy() {}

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

void DrawSmoothStripeStrategy::CalcVertex(
    Vertex* pVertex, AheadContextStripe* pContext, int flags,
    Particle* pParticle, CalcAheadStripeFunc pCalcAheadFunc,
    const math::VEC3& rPos, const math::VEC3& rEdge0, const math::VEC3& rEdge1,
    f32 pivotX, f32 texCoord) {

    math::VEC3 ahead;
    pCalcAheadFunc(&ahead, pContext, pParticle);

    math::MTX34 drawMtx;
    math::MTX34 axisMtx = CalcAxisMtx(pContext, flags, pParticle, ahead, rPos);
    math::MTX34 locMtx = CalcLocalMtx(pParticle, pivotX);
    math::MTX34Mult(&drawMtx, &axisMtx, &locMtx);

    math::VEC3Transform(&pVertex->mVertex0, &drawMtx, &rEdge0);
    math::VEC3Transform(&pVertex->mVertex1, &drawMtx, &rEdge1);
    pVertex->mTexCoord = texCoord;
}

void DrawSmoothStripeStrategy::CalcVertexTube(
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

void DrawSmoothStripeStrategy::DrawSection_BSpline(int numSection,
                                             const Vertex& rVertex0,
                                             const Vertex& rVertex1,
                                             const Vertex& rVertex2,
                                             int flags) {

    f32 rate = 1.0f / numSection;

    for (int i = 0; i < numSection; i++) {
        f32 t = i * rate;
        math::VEC3 weight = CalcWeight_BSpline(t);
        Vertex vertex(rVertex0, rVertex1, rVertex2, weight);

        f32 texCoord = vertex.mTexCoord;

        GXPosition(vertex.mVertex0);
        if (flags & STRIPE_FLAG_TEXTURE) {
            GXTexCoord2f32(1.0f, texCoord);
        }

        GXPosition(vertex.mVertex1);
        if (flags & STRIPE_FLAG_TEXTURE) {
            GXTexCoord2f32(0.0f, texCoord);
        }
    }
}

void DrawSmoothStripeStrategy::DrawSectionEnd_BSpline(const Vertex& rVertex0,
                                                const Vertex& rVertex1,
                                                const Vertex& rVertex2,
                                                int flags) {

    math::VEC3 weight = CalcWeight_BSpline(1.0f);
    Vertex vertex(rVertex0, rVertex1, rVertex2, weight);

    f32 texCoord = vertex.mTexCoord;

    GXPosition(vertex.mVertex0);
    if (flags & STRIPE_FLAG_TEXTURE) {
        GXTexCoord2f32(1.0f, texCoord);
    }

    GXPosition(vertex.mVertex1);
    if (flags & STRIPE_FLAG_TEXTURE) {
        GXTexCoord2f32(0.0f, texCoord);
    }
}

void DrawSmoothStripeStrategy::DrawSectionTube_BSpline(
    int numSection, int numDivision, const VertexTube& rVertex0,
    const VertexTube& rVertex1, const VertexTube& rVertex2, int flags,
    const Trigonometric* pTrigonometric) {

    f32 rate = 1.0f / numSection;
    f32 texRate = 1.0f / numDivision;

    math::VEC3 weight = CalcWeight_BSpline(0.0f);
    VertexTube prev;
    VertexTube cur(rVertex0, rVertex1, rVertex2, weight);

    for (int i = 1; i <= numSection; i++) {
        prev = cur;

        f32 t = i * rate;
        weight = CalcWeight_BSpline(t);
        cur = VertexTube(rVertex0, rVertex1, rVertex2, weight);

        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, numDivision * 2 + 2);

        if (flags & STRIPE_FLAG_ELDERS_FIRST) {
            const Trigonometric* pIt;
            int j;

            for (j = 0, pIt = pTrigonometric; j <= numDivision; pIt++, j++) {
                f32 s = pIt->mSin;
                f32 c = pIt->mCos;

                GXPosition(prev.mX * c + prev.mZ * s + prev.mCenter);
                if (flags & STRIPE_FLAG_TEXTURE) {
                    GXTexCoord2f32(texRate * j, prev.mTexCoord);
                }

                GXPosition(cur.mX * c + cur.mZ * s + cur.mCenter);
                if (flags & STRIPE_FLAG_TEXTURE) {
                    GXTexCoord2f32(texRate * j, cur.mTexCoord);
                }
            }
        } else {
            const Trigonometric* pIt;
            int j;

            for (j = 0, pIt = pTrigonometric; j <= numDivision; pIt++, j++) {
                f32 s = pIt->mSin;
                f32 c = pIt->mCos;

                GXPosition(cur.mX * c + cur.mZ * s + cur.mCenter);
                if (flags & STRIPE_FLAG_TEXTURE) {
                    GXTexCoord2f32(texRate * j, cur.mTexCoord);
                }

                GXPosition(prev.mX * c + prev.mZ * s + prev.mCenter);
                if (flags & STRIPE_FLAG_TEXTURE) {
                    GXTexCoord2f32(texRate * j, prev.mTexCoord);
                }
            }
        }

        GXEnd();
    }
}

void DrawSmoothStripeStrategy::DrawSmoothStripe_BSpline_ConnectNone(
    AheadContextStripe* pContext, int numSection, int flags,
    const math::VEC3& rEdge0, const math::VEC3& rEdge1) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = GetDrawOrder(rSetting);

    GetFirstDrawParticleFunc pGetFirstFunc =
        GetGetFirstDrawParticleFunc(drawOrder);

    GetNextDrawParticleFunc pGetNextFunc =
        GetGetNextDrawParticleFunc(drawOrder);

    int num = GetNumDrawParticle(pManager);
    f32 pivotX = 0.01f * rSetting.pivotX;

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, (num * numSection + 1) * 2);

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

    Vertex vertex[3];

    int v0;
    int v1 = 0;
    int v2 = 0;

    Particle* pIt = pGetFirstFunc(pManager);

    CalcVertex(&vertex[0], pContext, flags, pIt, pCalcAheadFunc,
               pIt->mParameter.mPosition, rEdge0, rEdge1, pivotX,
               texRate * idx);
    idx += step;

    pIt = pGetNextFunc(pManager, pIt);

    for (; pIt != NULL; pIt = pGetNextFunc(pManager, pIt), idx += step) {
        v0 = v1;
        v1 = v2;
        v2 = (v2 + 1) % 3;

        CalcVertex(&vertex[v2], pContext, flags, pIt, pCalcAheadFunc,
                   pIt->mParameter.mPosition, rEdge0, rEdge1, pivotX,
                   texRate * idx);

        DrawSection_BSpline(numSection, vertex[v0], vertex[v1], vertex[v2],
                            flags);
    }

    DrawSection_BSpline(numSection, vertex[v1], vertex[v2], vertex[v2],
                        flags);
    DrawSectionEnd_BSpline(vertex[v1], vertex[v2], vertex[v2], flags);

    GXEnd();
}

void DrawSmoothStripeStrategy::DrawSmoothStripe_BSpline_ConnectRing(
    AheadContextStripe* pContext, int numSection, int flags,
    const math::VEC3& rEdge0, const math::VEC3& rEdge1) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = GetDrawOrder(rSetting);

    GetFirstDrawParticleFunc pGetFirstFunc =
        GetGetFirstDrawParticleFunc(drawOrder);

    GetNextDrawParticleFunc pGetNextFunc =
        GetGetNextDrawParticleFunc(drawOrder);

    int num = GetNumDrawParticle(pManager);
    f32 pivotX = 0.01f * rSetting.pivotX;

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, (num * numSection + 1) * 2);

    f32 texRate;

    switch (GetStripeTexmapType(rSetting)) {
    case EmitterDrawSetting::STRIPE_TEXMAP_STRETCH:
    default: {
        texRate = 0.5f / num;
        break;
    }

    case EmitterDrawSetting::STRIPE_TEXMAP_REPEAT: {
        texRate = 0.5f;
        break;
    }
    }

    int idx = -1;
    int step = 2;

    if (drawOrder != 0) {
        idx = num * 2 + 1;
        step = -2;
    }

    Vertex vertex[5];
    math::VEC3 unused0;
    math::VEC3 unused1;

    int v0;
    int v1;
    int v2;

    Particle* pIt = pGetFirstFunc(pManager);

    CalcVertex(&vertex[3], pContext, flags, pIt, pCalcAheadFunc,
               pIt->mParameter.mPosition, rEdge0, rEdge1, pivotX,
               texRate * idx);
    pIt = pGetNextFunc(pManager, pIt);
    idx += step;

    CalcVertex(&vertex[4], pContext, flags, pIt, pCalcAheadFunc,
               pIt->mParameter.mPosition, rEdge0, rEdge1, pivotX,
               texRate * idx);

    pIt = pGetNextFunc(pManager, pIt);
    idx += step;

    v1 = 3;
    v2 = 4;

    for (; pIt != NULL; pIt = pGetNextFunc(pManager, pIt), idx += step) {
        v0 = v1;
        v1 = v2;
        v2 = (v2 + 1) % 3;

        CalcVertex(&vertex[v2], pContext, flags, pIt, pCalcAheadFunc,
                   pIt->mParameter.mPosition, rEdge0, rEdge1, pivotX,
                   texRate * idx);

        DrawSection_BSpline(numSection, vertex[v0], vertex[v1], vertex[v2],
                            flags);
    }

    vertex[3].mTexCoord = texRate * idx;
    DrawSection_BSpline(numSection, vertex[v1], vertex[v2], vertex[3],
                        flags);
    idx += step;

    vertex[4].mTexCoord = texRate * idx;
    DrawSection_BSpline(numSection, vertex[v2], vertex[3], vertex[4],
                        flags);
    DrawSectionEnd_BSpline(vertex[v2], vertex[3], vertex[4], flags);

    GXEnd();
}

void DrawSmoothStripeStrategy::DrawSmoothStripe_BSpline_ConnectEmitter(
    AheadContextStripe* pContext, int numSection, int flags,
    const math::VEC3& rEdge0, const math::VEC3& rEdge1) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = GetDrawOrder(rSetting);

    GetFirstDrawParticleFunc pGetFirstFunc =
        GetGetFirstDrawParticleFunc(drawOrder);

    GetNextDrawParticleFunc pGetNextFunc =
        GetGetNextDrawParticleFunc(drawOrder);

    f32 pivotX = 0.01f * rSetting.pivotX;

    Particle* pYoungest =
        GetYoungestDrawParticle(pContext->mCommon.mParticleManager);
    math::VEC3 diff =
        pContext->mCommon.mEmitterCenter - pYoungest->mParameter.mPosition;

    int num = GetNumDrawParticle(pManager);

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, ((num + 1) * numSection + 1) * 2);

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

    Vertex vertex[3];

    int v0;
    int v1 = 0;
    int v2 = 0;

    math::VEC3 unused0;
    math::VEC3 unused1;

    Particle* pIt = pGetFirstFunc(pManager);

    CalcVertex(&vertex[0], pContext, flags, pIt, pCalcAheadFunc,
               pIt->mParameter.mPosition, rEdge0, rEdge1, pivotX,
               texRate * idx);
    idx += step;

    if (drawOrder == 0) {
        v2 = 1;
        vertex[1] = vertex[0];
        vertex[1].mTexCoord = texRate * idx;
        vertex[0].mVertex0 += diff;
        vertex[0].mVertex1 += diff;
        idx += step;

        DrawSection_BSpline(numSection, vertex[0], vertex[0], vertex[1],
                            flags);
    }

    pIt = pGetNextFunc(pManager, pIt);

    for (; pIt != NULL; pIt = pGetNextFunc(pManager, pIt), idx += step) {
        v0 = v1;
        v1 = v2;
        v2 = (v2 + 1) % 3;

        CalcVertex(&vertex[v2], pContext, flags, pIt, pCalcAheadFunc,
                   pIt->mParameter.mPosition, rEdge0, rEdge1, pivotX,
                   texRate * idx);

        DrawSection_BSpline(numSection, vertex[v0], vertex[v1], vertex[v2],
                            flags);
    }

    if (drawOrder != 0) {
        v0 = v1;
        v1 = v2;
        v2 = (v2 + 1) % 3;

        vertex[v2] = Vertex(vertex[v1].mVertex0 + diff,
                            vertex[v1].mVertex1 + diff, texRate * idx);

        DrawSection_BSpline(numSection, vertex[v0], vertex[v1], vertex[v2],
                            flags);
    }

    DrawSection_BSpline(numSection, vertex[v1], vertex[v2], vertex[v2],
                        flags);
    DrawSectionEnd_BSpline(vertex[v1], vertex[v2], vertex[v2], flags);

    GXEnd();
}

void DrawSmoothStripeStrategy::DrawSmoothStripeTube_BSpline_ConnectNone(
    AheadContextStripe* pContext, int numSection, int flags) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = GetDrawOrder(rSetting);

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

    VertexTube vertex[3];

    int v0;
    int v1 = 0;
    int v2 = 0;

    Particle* pIt = pGetFirstFunc(pManager);

    CalcVertexTube(&vertex[0], pContext, flags, pIt, pCalcAheadFunc,
                   pivotX, pivotY, texRate * idx);
    idx += step;

    pIt = pGetNextFunc(pManager, pIt);

    for (; pIt != NULL; pIt = pGetNextFunc(pManager, pIt), idx += step) {
        v0 = v1;
        v1 = v2;
        v2 = (v2 + 1) % 3;

        CalcVertexTube(&vertex[v2], pContext, flags, pIt, pCalcAheadFunc,
                       pivotX, pivotY, texRate * idx);

        DrawSectionTube_BSpline(numSection, rSetting.typeOption0, vertex[v0], vertex[v1],
                                vertex[v2], flags, pContext->mTrigonometric);
    }

    DrawSectionTube_BSpline(numSection, rSetting.typeOption0, vertex[v1], vertex[v2],
                            vertex[v2], flags, pContext->mTrigonometric);
}

void DrawSmoothStripeStrategy::DrawSmoothStripeTube_BSpline_ConnectRing(
    AheadContextStripe* pContext, int numSection, int flags) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = GetDrawOrder(rSetting);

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
        texRate = 0.5f / num;
        break;
    }

    case EmitterDrawSetting::STRIPE_TEXMAP_REPEAT: {
        texRate = 0.5f;
        break;
    }
    }

    int idx = -1;
    int step = 2;

    if (drawOrder != 0) {
        idx = num * 2 + 1;
        step = -2;
    }

    VertexTube vertex[5];

    int v0;
    int v1;
    int v2;

    Particle* pIt = pGetFirstFunc(pManager);

    CalcVertexTube(&vertex[3], pContext, flags, pIt, pCalcAheadFunc,
                   pivotX, pivotY, texRate * idx);
    pIt = pGetNextFunc(pManager, pIt);
    idx += step;

    CalcVertexTube(&vertex[4], pContext, flags, pIt, pCalcAheadFunc,
                   pivotX, pivotY, texRate * idx);

    pIt = pGetNextFunc(pManager, pIt);
    idx += step;

    v1 = 3;
    v2 = 4;

    for (; pIt != NULL; pIt = pGetNextFunc(pManager, pIt), idx += step) {
        v0 = v1;
        v1 = v2;
        v2 = (v2 + 1) % 3;

        CalcVertexTube(&vertex[v2], pContext, flags, pIt, pCalcAheadFunc,
                       pivotX, pivotY, texRate * idx);

        DrawSectionTube_BSpline(numSection, rSetting.typeOption0, vertex[v0], vertex[v1],
                                vertex[v2], flags, pContext->mTrigonometric);
    }

    vertex[3].mTexCoord = texRate * idx;
    DrawSectionTube_BSpline(numSection, rSetting.typeOption0, vertex[v1], vertex[v2],
                            vertex[3], flags, pContext->mTrigonometric);
    idx += step;

    vertex[4].mTexCoord = texRate * idx;
    DrawSectionTube_BSpline(numSection, rSetting.typeOption0, vertex[v2], vertex[3],
                            vertex[4], flags, pContext->mTrigonometric);
}

void DrawSmoothStripeStrategy::DrawSmoothStripeTube_BSpline_ConnectEmitter(
    AheadContextStripe* pContext, int numSection, int flags) {

    ParticleManager* pManager = pContext->mCommon.mParticleManager;

    const EmitterDrawSetting& rSetting =
        *pManager->mResource->GetEmitterDrawSetting();

    CalcAheadStripeFunc pCalcAheadFunc =
        reinterpret_cast<CalcAheadStripeFunc>(GetCalcAheadFunc(pManager));

    int drawOrder = GetDrawOrder(rSetting);

    GetFirstDrawParticleFunc pGetFirstFunc =
        GetGetFirstDrawParticleFunc(drawOrder);

    GetNextDrawParticleFunc pGetNextFunc =
        GetGetNextDrawParticleFunc(drawOrder);

    f32 pivotX = 0.01f * rSetting.pivotX;
    f32 pivotY = 0.01f * rSetting.pivotY;

    Particle* pYoungest =
        GetYoungestDrawParticle(pContext->mCommon.mParticleManager);
    math::VEC3 diff =
        pContext->mCommon.mEmitterCenter - pYoungest->mParameter.mPosition;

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

    VertexTube vertex[3];

    int v0;
    int v1 = 0;
    int v2 = 0;

    Particle* pIt = pGetFirstFunc(pManager);

    CalcVertexTube(&vertex[0], pContext, flags, pIt, pCalcAheadFunc,
                   pivotX, pivotY, texRate * idx);
    idx += step;

    if (drawOrder == 0) {
        v2 = 1;
        vertex[1] = VertexTube(vertex[0].mCenter, vertex[0].mX, vertex[0].mZ,
                               texRate * idx);
        vertex[0].mCenter += diff;
        idx += step;

        DrawSectionTube_BSpline(numSection, rSetting.typeOption0, vertex[0], vertex[0],
                                vertex[1], flags, pContext->mTrigonometric);
    }

    pIt = pGetNextFunc(pManager, pIt);

    for (; pIt != NULL; pIt = pGetNextFunc(pManager, pIt), idx += step) {
        v0 = v1;
        v1 = v2;
        v2 = (v2 + 1) % 3;

        CalcVertexTube(&vertex[v2], pContext, flags, pIt, pCalcAheadFunc,
                       pivotX, pivotY, texRate * idx);

        DrawSectionTube_BSpline(numSection, rSetting.typeOption0, vertex[v0], vertex[v1],
                                vertex[v2], flags, pContext->mTrigonometric);
    }

    if (drawOrder != 0) {
        v0 = v1;
        v1 = v2;
        v2 = (v2 + 1) % 3;

        vertex[v2] = VertexTube(vertex[v1].mCenter + diff, vertex[v1].mX,
                                vertex[v1].mZ, texRate * idx);

        DrawSectionTube_BSpline(numSection, rSetting.typeOption0, vertex[v0], vertex[v1],
                                vertex[v2], flags, pContext->mTrigonometric);
    }

    DrawSectionTube_BSpline(numSection, rSetting.typeOption0, vertex[v1], vertex[v2],
                            vertex[v2], flags, pContext->mTrigonometric);
}

void DrawSmoothStripeStrategy::DrawSmoothStripeTube(
    AheadContextStripe* pContext, int numSection, int flags) {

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
        DrawSmoothStripeTube_BSpline_ConnectNone(pContext, numSection,
                                                  flags);
        GXSetCullMode(GX_CULL_BACK);
        DrawSmoothStripeTube_BSpline_ConnectNone(pContext, numSection,
                                                  flags);
        break;
    }

    case EmitterDrawSetting::STRIPE_CONNECT_RING: {
        GXSetCullMode(GX_CULL_FRONT);
        DrawSmoothStripeTube_BSpline_ConnectRing(pContext, numSection,
                                                  flags);
        GXSetCullMode(GX_CULL_BACK);
        DrawSmoothStripeTube_BSpline_ConnectRing(pContext, numSection,
                                                  flags);
        break;
    }

    case EmitterDrawSetting::STRIPE_CONNECT_EMITTER: {
        GXSetCullMode(GX_CULL_FRONT);
        DrawSmoothStripeTube_BSpline_ConnectEmitter(pContext, numSection,
                                                  flags);
        GXSetCullMode(GX_CULL_BACK);
        DrawSmoothStripeTube_BSpline_ConnectEmitter(pContext, numSection,
                                                  flags);
        break;
    }
    }
}

void DrawSmoothStripeStrategy::Draw(const DrawInfo& rInfo,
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

        int numSection = rSetting.typeOption1;
        if (numSection == 0) {
            numSection = 1;
        }

        static math::VEC3 v0(1.0f, 0.0f, 0.0f);
        static math::VEC3 v1(-1.0f, 0.0f, 0.0f);
        static math::VEC3 v2(0.0f, 0.0f, 1.0f);
        static math::VEC3 v3(0.0f, 0.0f, -1.0f);

        switch (rSetting.typeOption) {
        default: {
            DrawSmoothStripe(&context, numSection, flags, v0, v1);

            if (rSetting.typeOption == EmitterDrawSetting::ASSIST_ST_CROSS) {
                DrawSmoothStripe(&context, numSection, flags, v2, v3);
            }
            break;
        }

        case EmitterDrawSetting::ASSIST_ST_TUBE: {
            DrawSmoothStripeTube(&context, numSection, flags);
            break;
        }
        }
    }
}

math::VEC3
DrawSmoothStripeStrategy::GetInitialPrevAxis(const EmitterDrawSetting& rSetting,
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

void DrawSmoothStripeStrategy::InitGraphics(const DrawInfo& rInfo,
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
DrawSmoothStripeStrategy::GetCalcAheadFunc(ParticleManager* pManager) {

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

void DrawSmoothStripeStrategy::CalcAhead_Particle_Stripe(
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

void DrawSmoothStripeStrategy::CalcAhead_ParticleBoth_Stripe(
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

void DrawSmoothStripeStrategy::CalcAhead_ParticleBoth_Ring(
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

void DrawSmoothStripeStrategy::CalcAhead_ParticleBoth_Origin(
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
