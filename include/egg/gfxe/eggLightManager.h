#ifndef EGG_GFXE_LIGHT_MANAGER_H
#define EGG_GFXE_LIGHT_MANAGER_H
#include <egg/types_egg.h>

#include <egg/core/eggIBinary.h>
#include <egg/prim.h>

#include <nw4r/g3d.h>

namespace EGG {

class LightManager : IBinary<LightManager> {
public:
    // Used by RPSportsKokeshiMgr
    using IBinary<LightManager>::SetBinary;

    struct BinData {};

public:
    LightManager(u32 lightNum, u32 ambientNum, u8 viewNum);
    virtual void SetBinaryInner(const IBinary::Bin&); // at 0x8
    virtual void GetBinaryInner(IBinary::Bin*) const; // at 0xC
    virtual const char* GetBinaryType() const;        // at 0x10
    virtual u32 GetBinarySize() const;                // at 0x14
    virtual u8 GetVersion() const;                    // at 0x18
    virtual ~LightManager() {}                        // at 0x1C

    void Reset();
    void Calc(nw4r::g3d::ScnRoot*);
    void CalcView(const nw4r::math::MTX34&, u8, nw4r::g3d::ScnRoot*);

    void SetChanAmbColor() const;

    void LoadObjIndxGX() const;
    void LoadLightSetGD(int, u32*, u32*, u32*, u32*, GXColor*) const;

    void DoneDraw();

    void LoadScnLightInner(nw4r::g3d::ResAnmScn, f32, u32);

    LightObject* GetLightObj(u16 index) const {
#line 157
        EGG_ASSERT(index < GetNum());
        return m_ppLightSet[index];
    }

    GXColor& GetAmbientColor(int idx) {
#line 174
        EGG_ASSERT(0 <= idx && idx < GetAmbientNum());
        return m_pAmbColor0[idx];
    }

    u16 GetAmbientNum() const {
        return m_numAmbient;
    }

    u16 GetNum() const {
        return m_numLight;
    }
    u8 GetCurrentView() const {
        return m_currentView;
    }
    LightTextureManager* GetLightTextureManager() const {
        return m_pLightTextureManager;
    }

private:
    u16 m_numLight;   // at 0x4
    u16 m_numAmbient; // at 0x6
    char UNK_0x8[0xC - 0x8];
    LightObject** m_ppLightSet; // at 0xC
    GXColor* m_pAmbColor0;   // at 0x10
    char UNK_0X14[0x18 - 0x14];
    u8 m_viewNum;     // at 0x18
    u8 m_currentView; // at 0x19
    char UNK_0x1A[0x20 - 0x1A];
    LightTextureManager* m_pLightTextureManager; // at 0x20
    u32 UNK_0x24;
    s16 UNK_0x28;
};

} // namespace EGG

#endif
