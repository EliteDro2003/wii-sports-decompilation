#ifndef EGG_GFXE_SHADOW_TEXTURE_H
#define EGG_GFXE_SHADOW_TEXTURE_H
#include <egg/types_egg.h>

#include <egg/gfxe/eggModelSnapshot.h>
#include <egg/gfxe/eggPostEffectBase.h>

namespace EGG {
class ShadowTexture : public ModelSnapshot {
public:
    // Only the type name is official. The values are the indices of a
    // table of DrawGX blend modes in SetMaterial.
    enum Blend { Blend_0, Blend_1, Blend_2, Blend_3 };

    struct Unk {
        f32 FLOAT_0x0;
        u8 BYTE_0x4;
    };

public:
    ShadowTexture(u16, int, u16);

    virtual void InitList(); // at 0x18

    void Calc();
    void Draw(Screen*, bool, bool, bool);

    static void BeginDrawQuad(Blend blend);
    void DrawQuad(const nw4r::math::MTX34& rMtx, const GXColor& rColor) const;

    void Replace(EGG::ModelEx* pModelEx, const char* pName);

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

    // private:
    u16 SHORT_0x70;
    char UNK_0x72[0x74 - 0x72];
    f32 FLOAT_0x74;
    nw4r::math::VEC3 VEC_0x78;
    char UNK_0x84[0xE4 - 0x84];
    // TO-DO: May not be base
    PostEffectBase* POST_EFF_0xE4;
    PostEffectBase* POST_EFF_0xE8;
    Unk UNK_0xEC;
    Unk UNK_0xF4;
    char UNK_0xFC[0x200 - 0xFC];
};
} // namespace EGG

#endif
