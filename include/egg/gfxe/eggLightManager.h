#ifndef EGG_GFXE_LIGHT_MANAGER_H
#define EGG_GFXE_LIGHT_MANAGER_H
#include <egg/types_egg.h>

#include <egg/core/eggIBinary.h>
#include <egg/gfxe/eggLightObject.h>
#include <egg/prim.h>

#include <nw4r/g3d.h>

namespace EGG {

// Forward declarations
class LightObject;
class LightTextureManager;

class LightManager : public IBinary<LightManager> {
public:
    // Version 2 (written by GetBinaryInner). The light objects follow, then
    // the ambient colors.
    struct BinData {
        // NOTE: The name is a guess.
        struct Ambient {
            GXColor color; // at 0x0
            u8 PADDING_0x4[0x8 - 0x4];
        };

        u16 lightNum;      // at 0x10
        u16 ambientNum;    // at 0x12
        GXColor baseColor; // at 0x14
        u8 PADDING_0x18[0x28 - 0x18];
        LightObject::Bin lights[1]; // at 0x28
    };

    // NOTE: The name is a guess.
    struct AmbientObject {
        GXColor color;     // at 0x0
        const char* pName; // at 0x4
    };

public:
    LightManager(u32 lightNum, u32 ambientNum, u8 viewNum);
    virtual ~LightManager() {} // at 0x1C

    virtual void SetBinaryInner(const Bin& rBin); // at 0x8
    virtual void GetBinaryInner(Bin* pBin) const; // at 0xC
    virtual const char* GetBinaryType() const;    // at 0x10

    virtual u32 GetBinarySize() const { // at 0x14
        return sizeof(Bin) + (m_binLightNum - 1) * sizeof(LightObject::Bin) +
               m_binAmbientNum * sizeof(BinData::Ambient);
    }

    virtual u8 GetVersion() const { // at 0x18
        return VERSION;
    }

    void Reset();
    void SetBinaryNum(u16 lightNum, u16 ambientNum);
    void Calc(nw4r::g3d::ScnRoot* pScnRoot);
    void CalcView(const nw4r::math::MTX34& rViewMtx, u8 viewNo,
                  nw4r::g3d::ScnRoot* pScnRoot);

    void SetChanAmbColor() const;

    void LoadObjIndxGX() const;
    void LoadLightSetGD(int idx, u32* pDiffColor, u32* pDiffAlpha,
                        u32* pSpecColor, u32* pSpecAlpha,
                        GXColor* pAmbColor) const;

    void DoneDraw();

    void LoadScnLightInner(nw4r::g3d::ResAnmScn scn, f32 frame, int setRef);

    const LightObject* GetLightObj(u16 index) const {
#line 157
        EGG_ASSERT(index < GetNum());
        return m_ppLightSet[index];
    }
    LightObject* GetLightObj(u16 index) {
#line 166
        EGG_ASSERT(index < GetNum());
        return m_ppLightSet[index];
    }

    GXColor& GetAmbientColor(int idx) {
#line 174
        EGG_ASSERT(0 <= idx && idx < GetAmbientNum());
        return m_pAmbientSet[idx].color;
    }

    u16 GetAmbientNum() const {
        return m_ambientNum;
    }

    u16 GetNum() const {
        return m_lightNum;
    }
    u8 GetCurrentView() const {
        return m_currentView;
    }
    LightTextureManager* GetLightTextureManager() const {
        return m_pLightTextureManager;
    }

    // NOTE: The name is a guess.
    const GXColor& GetBaseColor() const {
        return m_baseColor;
    }

private:
    // NOTE: The names are guesses.
    enum {
        cFlag_DoneCalc = 1 << 2,
        cFlag_DoneCalcView = 1 << 3,
        cFlag_LoadScnLight = 1 << 4,
    };

    // Number of hardware lights for each view
    static const int OBJ_MAX = 8;

    static const u8 VERSION = 2;

private:
    // NOTE: The name is a guess.
    GXLightObj* GetObjSet(u8 viewNo) const {
        return m_pObjSet[viewNo];
    }

    void CopyToG3D_World(nw4r::g3d::ScnRoot* pScnRoot) const;
    void CopyToG3D_View(nw4r::g3d::ScnRoot* pScnRoot,
                        const nw4r::math::MTX34& rInvViewMtx) const;

private:
    u16 m_lightNum;                              // at 0x4
    u16 m_ambientNum;                            // at 0x6
    u16 m_binLightNum;                           // at 0x8
    u16 m_binAmbientNum;                         // at 0xA
    LightObject** m_ppLightSet;                  // at 0xC
    AmbientObject* m_pAmbientSet;                // at 0x10
    GXColor m_baseColor;                         // at 0x14
    u8 m_viewNum;                                // at 0x18
    u8 m_currentView;                            // at 0x19
    u16 m_flags;                                 // at 0x1A
    GXLightObj (*m_pObjSet)[OBJ_MAX];            // at 0x1C
    LightTextureManager* m_pLightTextureManager; // at 0x20
    nw4r::g3d::ResAnmScn m_scn;                  // at 0x24
    s16 m_lightSetRef;                           // at 0x28
};

} // namespace EGG

#endif
