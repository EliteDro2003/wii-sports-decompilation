#ifndef NW4R_EF_DRAW_STRIPE_STRATEGY_H
#define NW4R_EF_DRAW_STRIPE_STRATEGY_H
#include <nw4r/types_nw4r.h>

#include <nw4r/ef/drawstrategy/ef_drawstrategyimpl.h>

namespace nw4r {
namespace ef {

// Forward declarations
class Particle;

class DrawStripeStrategy : public DrawStrategyImpl {
public:
    struct Trigonometric {
        f32 mSin; // at 0x0
        f32 mCos; // at 0x4
    };

    struct VertexTube {
        math::VEC3 mCenter; // at 0x0
        math::VEC3 mX;      // at 0xC
        math::VEC3 mZ;      // at 0x18
        f32 mTexCoord;      // at 0x24
    };

    struct AheadContextStripe : public AheadContext {
        math::VEC3 mEmitterAxisX;      // at 0xBC
        math::VEC3 mScreenAxisZ;       // at 0xC8
        Trigonometric* mTrigonometric; // at 0xD4

        AheadContextStripe(const math::MTX34& rViewMtx,
                           ParticleManager* pManager)
            : AheadContext(rViewMtx, pManager), mTrigonometric(NULL) {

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
    DrawStripeStrategy();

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

    void DrawStripe(AheadContextStripe* pContext, int flags,
                    const math::VEC3& rEdge0, const math::VEC3& rEdge1);

    inline void DrawParticle(AheadContextStripe* pContext, int flags,
                      Particle* pParticle, CalcAheadStripeFunc pCalcAheadFunc,
                      const math::VEC3& rPos, const math::VEC3& rEdge0,
                      const math::VEC3& rEdge1, f32 pivotX, f32 texCoord);

    void CalcVertexTube(VertexTube* pVertex, AheadContextStripe* pContext,
                        int flags, Particle* pParticle,
                        CalcAheadStripeFunc pCalcAheadFunc, f32 pivotX,
                        f32 pivotY, f32 texCoord);

    void DrawTubeSegment(const VertexTube& rVertex0, const VertexTube& rVertex1,
                         int flags, int numDivision,
                         const Trigonometric* pTrigonometric);

    void DrawStripeTube_ConnectNone(AheadContextStripe* pContext, int flags);
    void DrawStripeTube_ConnectRing(AheadContextStripe* pContext, int flags);
    void DrawStripeTube_ConnectEmitter(AheadContextStripe* pContext, int flags);
    void DrawStripeTube(AheadContextStripe* pContext, int flags);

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

    int GetStripeTexmapType(const EmitterDrawSetting& rSetting) const {
        return rSetting.typeOption2 & EmitterDrawSetting::STRIPE_TEXMAP_MASK;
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
