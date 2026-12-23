#ifndef EGG_GFXE_SHADOW_TEXTURE_H
#define EGG_GFXE_SHADOW_TEXTURE_H
#include <egg/types_egg.h>

#include <egg/gfxe/eggModelSnapshot.h>
#include <egg/gfxe/eggPostEffectBlur.h>
#include <egg/gfxe/eggPostEffectBlurSimple.h>
#include <egg/gfxe/eggScreen.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

namespace EGG {

class ShadowTexture : public ModelSnapshot {
public:
    // Only the type name is official. The values are the indices of a
    // table of DrawGX blend modes in SetMaterial.
    enum Blend { Blend_0, Blend_1, Blend_2, Blend_3 };

    // NOTE: The names are guesses, after the blur of the bowling shadows.
    struct Blur {
        f32 radius; // at 0x0
        u8 UNK_0x4;
    };

    // NOTE: The names are guesses.
    enum {
        cFlag_Blur = 1 << 1,
        cFlag_HalfSize = 1 << 2,
        cFlag_Drawn = 1 << 3,
        cFlag_Enable = 1 << 4,
        cFlag_BlurSimple = 1 << 5,
    };

    // NOTE: The names are guesses.
    enum {
        cStaticFlag_AlphaCompare = 1 << 0,
        cStaticFlag_DrawAlpha = 1 << 1,
    };

public:
    ShadowTexture(u16 size, int format, u16 mdlMax);
    virtual ~ShadowTexture(); // at 0x8

    virtual void InitList(); // at 0x18

    void Replace(ModelEx* pMdl, const char* pName);
    void ResetEffectMtx();

    void Calc();
    void Draw(Screen* pScreen, bool alpha, bool clearEfb, bool clearCapture);

    static void BeginDrawQuad(Blend blend);
    void DrawQuad(const nw4r::math::MTX34& rMtx, const GXColor& rColor) const;

    bool IsEnableDraw() const {
        return (SHORT_0x70 & cFlag_Enable) && !(SHORT_0x70 & cFlag_Drawn);
    }

    // Temporary names, needed for regalloc
    void SetCapTexture0(CapTexture* pCapTexture) {
        POST_EFF_0xE4->setCapTexture(pCapTexture);
    }
    void SetCapTexture1(CapTexture* pCapTexture) {
        POST_EFF_0xE8->setCapTexture(pCapTexture);
    }

    // NOTE: The name is a guess. The parameter's name comes from the assert.
    void setAdjust(f32 adjust) {
        EGG_ASSERT_LINE(191, adjust >= 0.f);
        FLOAT_0x74 = adjust;
    }

    // NOTE: The names below are guesses (RPGolFieldManager).
    void SetAlpha(u8 alpha) {
        mAlpha = alpha;
    }
    void SetDir(const nw4r::math::VEC3& rDir) {
        VEC_0x78 = rDir;
    }
    void SetBlur0(const Blur& rBlur) {
        mBlur0 = rBlur;
    }
    void SetBlur1(const Blur& rBlur) {
        mBlur1 = rBlur;
    }

private:
    // NOTE: The name is a guess. The members' names come from an assert.
    struct EffectMtx {
        nw4r::g3d::ResTexSrt m_texSrt; // at 0x0
        u8 id;                         // at 0x4
    };

    static const int EFFECT_MTX_MAX = 32;

private:
    void CalcShadow();
    void CalcProjectionMatrix();
    void DrawShape();

    void SetUpTextureAndColor(const nw4r::math::MTX34& rMtx,
                              const GXColor& rColor) const;
    static void SetMaterial(Blend blend);

public:
    u16 SHORT_0x70;              // at 0x70
    u8 mAlpha;                   // at 0x72
    f32 FLOAT_0x74;              // at 0x74
    nw4r::math::VEC3 VEC_0x78;   // at 0x78
    nw4r::math::MTX34 mShadowMtx; // at 0x84
    nw4r::math::MTX34 mTexMtx;    // at 0xB4
    PostEffectBlur* POST_EFF_0xE4;
    PostEffectBlurSimple* POST_EFF_0xE8;

    union {
        struct {
            Blur mBlur0; // at 0xEC
            Blur mBlur1; // at 0xF4
        };
        Blur mBlurs[2]; // at 0xEC
    };

private:
    u8 m_effectMtxNum;                        // at 0xFC
    EffectMtx m_effectMtxSet[EFFECT_MTX_MAX]; // at 0x100

    static u16 sFlags;
};

} // namespace EGG

#endif
