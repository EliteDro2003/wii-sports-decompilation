#ifndef NW4R_EF_DRAW_STRATEGY_DRAW_SMOOTH_STRIPE_STRATEGY_H
#define NW4R_EF_DRAW_STRATEGY_DRAW_SMOOTH_STRIPE_STRATEGY_H
#include <nw4r/types_nw4r.h>

#include <nw4r/ef/drawstrategy/ef_drawstrategyimpl.h>

namespace nw4r {
namespace ef {

// Forward declarations
class Particle;

class DrawSmoothStripeStrategy : public DrawStrategyImpl {
public:
    struct Trigonometric {
        f32 mCos; // at 0x0
        f32 mSin; // at 0x4
    };

    struct Vertex {
        math::VEC3 mVertex0; // at 0x0
        math::VEC3 mVertex1; // at 0xC
        f32 mTexCoord;       // at 0x18

        Vertex() {}
        Vertex(const math::VEC3& rVertex0, const math::VEC3& rVertex1,
               f32 texCoord)
            : mVertex0(rVertex0), mVertex1(rVertex1), mTexCoord(texCoord) {}

        Vertex(const Vertex& rVertex0, const Vertex& rVertex1,
               const Vertex& rVertex2, const math::VEC3& rWeight) {

            mVertex0 = rVertex0.mVertex0 * rWeight.x +
                       rVertex1.mVertex0 * rWeight.y +
                       rVertex2.mVertex0 * rWeight.z;

            mVertex1 = rVertex0.mVertex1 * rWeight.x +
                       rVertex1.mVertex1 * rWeight.y +
                       rVertex2.mVertex1 * rWeight.z;

            mTexCoord = rVertex0.mTexCoord * rWeight.x +
                        rVertex1.mTexCoord * rWeight.y +
                        rVertex2.mTexCoord * rWeight.z;
        }
    };

    struct VertexTube {
        math::VEC3 mCenter; // at 0x0
        math::VEC3 mX;      // at 0xC
        math::VEC3 mZ;      // at 0x18
        f32 mTexCoord;      // at 0x24

        VertexTube() {}
        VertexTube(const math::VEC3& rCenter, const math::VEC3& rX,
                   const math::VEC3& rZ, f32 texCoord)
            : mCenter(rCenter), mX(rX), mZ(rZ), mTexCoord(texCoord) {}

        VertexTube(const VertexTube& rVertex0, const VertexTube& rVertex1,
                   const VertexTube& rVertex2, const math::VEC3& rWeight) {

            mCenter = rVertex0.mCenter * rWeight.x +
                      rVertex1.mCenter * rWeight.y +
                      rVertex2.mCenter * rWeight.z;

            mX = rVertex0.mX * rWeight.x + rVertex1.mX * rWeight.y +
                 rVertex2.mX * rWeight.z;

            mZ = rVertex0.mZ * rWeight.x + rVertex1.mZ * rWeight.y +
                 rVertex2.mZ * rWeight.z;

            mTexCoord = rVertex0.mTexCoord * rWeight.x +
                        rVertex1.mTexCoord * rWeight.y +
                        rVertex2.mTexCoord * rWeight.z;
        }
    };

    struct AheadContextStripe : public AheadContext {
        math::VEC3 mEmitterAxisX;      // at 0xBC
        math::VEC3 mScreenAxisZ;       // at 0xC8
        Trigonometric* mTrigonometric; // at 0xD4

        AheadContextStripe(const math::MTX34& rViewMtx,
                           ParticleManager* pManager)
            : AheadContext(rViewMtx, pManager) {

            math::VEC3 axisX(mCommon.mEmitterMtx._00, mCommon.mEmitterMtx._10,
                             mCommon.mEmitterMtx._20);

            math::VEC3TransformNormal(
                &mEmitterAxisX, &mCommon.mParticleManagerMtxInv, &axisX);
        }
    };

    typedef void (*CalcAheadStripeFunc)(math::VEC3* pAxisY,
                                        AheadContextStripe* pContext,
                                        Particle* pParticle);

public:
    DrawSmoothStripeStrategy();

    virtual void Draw(const DrawInfo& rInfo,
                      ParticleManager* pManager); // at 0xC

    virtual CalcAheadFunc
    GetCalcAheadFunc(ParticleManager* pManager); // at 0x18

    void InitGraphics(const DrawInfo& rInfo, ParticleManager* pManager);

private:
    // Bits of the "flags" argument. The names are guesses.
    enum StripeFlag {
        STRIPE_FLAG_TEXTURE = (1 << 0),
        STRIPE_FLAG_BILLBOARD = (1 << 1),
        STRIPE_FLAG_ELDERS_FIRST = (1 << 2),
    };

    void CalcVertex(Vertex* pVertex, AheadContextStripe* pContext, int flags,
                    Particle* pParticle, CalcAheadStripeFunc pCalcAheadFunc,
                    const math::VEC3& rPos, const math::VEC3& rEdge0,
                    const math::VEC3& rEdge1, f32 pivotX, f32 texCoord);

    void CalcVertexTube(VertexTube* pVertex, AheadContextStripe* pContext,
                        int flags, Particle* pParticle,
                        CalcAheadStripeFunc pCalcAheadFunc, f32 pivotX,
                        f32 pivotY, f32 texCoord);

    void DrawSection_BSpline(int numSection, const Vertex& rVertex0,
                             const Vertex& rVertex1, const Vertex& rVertex2,
                             int flags);

    void DrawSectionEnd_BSpline(const Vertex& rVertex0, const Vertex& rVertex1,
                                const Vertex& rVertex2, int flags);

    void DrawSectionTube_BSpline(int numSection, int numDivision,
                                 const VertexTube& rVertex0,
                                 const VertexTube& rVertex1,
                                 const VertexTube& rVertex2, int flags,
                                 const Trigonometric* pTrigonometric);

    void DrawSmoothStripe_BSpline_ConnectNone(AheadContextStripe* pContext,
                                              int numSection, int flags,
                                              const math::VEC3& rEdge0,
                                              const math::VEC3& rEdge1);

    void DrawSmoothStripe_BSpline_ConnectRing(AheadContextStripe* pContext,
                                              int numSection, int flags,
                                              const math::VEC3& rEdge0,
                                              const math::VEC3& rEdge1);

    void DrawSmoothStripe_BSpline_ConnectEmitter(AheadContextStripe* pContext,
                                                 int numSection, int flags,
                                                 const math::VEC3& rEdge0,
                                                 const math::VEC3& rEdge1);

    void DrawSmoothStripeTube_BSpline_ConnectNone(AheadContextStripe* pContext,
                                                  int numSection, int flags);

    void DrawSmoothStripeTube_BSpline_ConnectRing(AheadContextStripe* pContext,
                                                  int numSection, int flags);

    void
    DrawSmoothStripeTube_BSpline_ConnectEmitter(AheadContextStripe* pContext,
                                                int numSection, int flags);

    void DrawSmoothStripeTube(AheadContextStripe* pContext, int numSection,
                              int flags);

    math::VEC3 GetInitialPrevAxis(const EmitterDrawSetting& rSetting,
                                  const AheadContextStripe& rContext);

    static void CalcAhead_Particle_Stripe(math::VEC3* pAxisY,
                                          AheadContextStripe* pContext,
                                          Particle* pParticle);

    static void CalcAhead_ParticleBoth_Stripe(math::VEC3* pAxisY,
                                              AheadContextStripe* pContext,
                                              Particle* pParticle);

    static void CalcAhead_ParticleBoth_Ring(math::VEC3* pAxisY,
                                            AheadContextStripe* pContext,
                                            Particle* pParticle);

    static void CalcAhead_ParticleBoth_Origin(math::VEC3* pAxisY,
                                              AheadContextStripe* pContext,
                                              Particle* pParticle);

    int GetDrawOrder(const EmitterDrawSetting& rSetting) const {
        return rSetting.mFlags & EmitterDrawSetting::FLAG_DRAW_ORDER;
    }

    int GetStripeTexmapType(const EmitterDrawSetting& rSetting) const {
        return rSetting.typeOption2 & EmitterDrawSetting::STRIPE_TEXMAP_MASK;
    }

    // The name of this function is a guess, the caller inlines it.
    void DrawSmoothStripe(AheadContextStripe* pContext, int numSection,
                          int flags, const math::VEC3& rEdge0,
                          const math::VEC3& rEdge1) {

        const EmitterDrawSetting& rSetting =
            *pContext->mCommon.mParticleManager->mResource
                 ->GetEmitterDrawSetting();

        switch (rSetting.typeOption2 &
                EmitterDrawSetting::STRIPE_CONNECT_MASK) {
        case EmitterDrawSetting::STRIPE_CONNECT_NONE:
        default: {
            DrawSmoothStripe_BSpline_ConnectNone(pContext, numSection, flags,
                                                 rEdge0, rEdge1);
            break;
        }

        case EmitterDrawSetting::STRIPE_CONNECT_RING: {
            DrawSmoothStripe_BSpline_ConnectRing(pContext, numSection, flags,
                                                 rEdge0, rEdge1);
            break;
        }

        case EmitterDrawSetting::STRIPE_CONNECT_EMITTER: {
            DrawSmoothStripe_BSpline_ConnectEmitter(pContext, numSection, flags,
                                                    rEdge0, rEdge1);
            break;
        }
        }
    }

    // The name of this function is a guess, all callers inline it.
    static math::VEC3 CalcWeight_BSpline(f32 t) {
        f32 t2 = t * t;

        return math::VEC3(0.5f + (0.5f * t2 - t), 0.5f + (-1.0f * t2 + t),
                          0.5f * t2);
    }

    // The name of this function is a guess, all callers inline it.
    static void DrawVertexPair(const math::VEC3& rVertex0,
                               const math::VEC3& rVertex1, f32 texCoord,
                               int flags) {

        GXPosition(rVertex0);
        if (flags & STRIPE_FLAG_TEXTURE) {
            GXTexCoord2f32(1.0f, texCoord);
        }

        GXPosition(rVertex1);
        if (flags & STRIPE_FLAG_TEXTURE) {
            GXTexCoord2f32(0.0f, texCoord);
        }
    }

    // The name of this function is a guess, all callers inline it.
    static math::MTX34 CalcAxisMtx(AheadContextStripe* pContext, int flags,
                                   Particle* pParticle,
                                   const math::VEC3& rAhead,
                                   const math::VEC3& rPos) {
        math::VEC3 axisX;
        math::VEC3 axisZ;

        if (!(flags & STRIPE_FLAG_BILLBOARD)) {
            math::VEC3Cross(&axisX, &rAhead, &pParticle->mPrevAxis);
        } else {
            math::VEC3Cross(&axisX, &rAhead, &pContext->mScreenAxisZ);
        }

        if (!Normalize(&axisX)) {
            axisX = pContext->mEmitterAxisX;
        }

        math::VEC3Cross(&axisZ, &axisX, &rAhead);
        Normalize(&axisZ);

        pParticle->mPrevAxis = axisZ;

        // clang-format off
        return math::MTX34(
            axisX.x, rAhead.x, axisZ.x, rPos.x,
            axisX.y, rAhead.y, axisZ.y, rPos.y,
            axisX.z, rAhead.z, axisZ.z, rPos.z);
        // clang-format on
    }
};

} // namespace ef
} // namespace nw4r

#endif
