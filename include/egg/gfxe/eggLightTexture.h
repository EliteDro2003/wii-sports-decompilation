#ifndef EGG_GFXE_LIGHT_TEXTURE_H
#define EGG_GFXE_LIGHT_TEXTURE_H
#include <egg/types_egg.h>

#include <egg/core/eggIBinary.h>
#include <egg/gfxe/eggCapTexture.h>
#include <egg/prim.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

namespace EGG {

// Forward declarations
class Heap;
class LightObject;
class LightTextureManager;

class LightTexture : public CapTexture, public IBinary<LightTexture> {
public:
    // Shape of the brightness curve from the edge of the light to its center.
    // NOTE: Only the name of the last value is official.
    enum Pttrn {
        cPttrn_Linear,
        cPttrn_LinearWide,
        cPttrn_LinearHalf,
        cPttrn_Quadratic,
        cPttrn_Cubic,
        cPttrn_Quartic,
        cPttrn_Quintic,
        cPttrn_LinearShift0,
        cPttrn_QuadraticEaseOut0,
        cPttrn_QuadraticEaseOut1,

        cPttrn_Max
    };

    // How the texture is drawn.
    // NOTE: The names are guesses.
    enum DrawType {
        cDrawType_Indirect,
        cDrawType_TexMtx,
        cDrawType_IndirectCenter,
    };

    struct BinData {
        // NOTE: The names are guesses.
        struct Light {
            f32 effectScale; // at 0x0
            u8 pttrn;        // at 0x4
        };

        u16 lightNum;               // at 0x10
        u8 PADDING_0x12[0x14 - 0x12];
        char name[32];              // at 0x14
        u8 drawType;                // at 0x34
        u8 PADDING_0x35[0x38 - 0x35];
        u32 lightMask;              // at 0x38
        Light lights[1];            // at 0x3C
    };

public:
    static void initialize(u16 textureSize, Heap* pHeap);

    static void initDrawSetting(u16 posX, u16 posY, u16 width, u16 height);
    static void getDrawSetting(u16* posX, u16* posY, u16* width, u16* height,
                               u16 texNum);

    LightTexture(u16 index, const char* name,
                 const LightTextureManager* pManager);
    virtual ~LightTexture(); // at 0x8

    virtual void configure(); // at 0xC

    virtual void SetBinaryInner(const Bin& rBin);
    virtual void GetBinaryInner(Bin* pBin) const;
    virtual u32 GetBinarySize() const {
        return sizeof(Bin) + (mLightNum - 1) * sizeof(BinData::Light);
    }
    virtual const char* GetBinaryType() const;

    void draw();
    void capture(bool clear);

    const char* getName() const {
        return mName;
    }

    static CpuTexture* getNormalEnvironment() {
        return spNormalEnvironment;
    }

    void setEffectScale(u16 lightID, f32 scale) {
#line 218
        EGG_ASSERT(lightID < mLightNum);
        mpEffectScale[lightID] = scale;
    }
    f32 getEffectScale(u16 lightID) const {
#line 226
        EGG_ASSERT(lightID < mLightNum);
        return mpEffectScale[lightID];
    }

    void setPttrn(u16 lightID, Pttrn pttrn) {
#line 234
        EGG_ASSERT(lightID < mLightNum);
        mpPttrn[lightID] = pttrn;
    }
    Pttrn getPttrn(u16 lightID) const {
#line 242
        EGG_ASSERT(lightID < mLightNum);
        return mpPttrn[lightID];
    }

    // NOTE: The names below are guesses.
    static CpuTexture* getPttrnTexture(Pttrn pat) {
#line 282
        EGG_ASSERT(pat < cPttrn_Max);
        return spPatternSet[pat];
    }

    // @bug The upper half is lost because the value is not shifted
    void setLightMask(u32 mask) {
        mLightMaskHigh = mask & 0xFFFF0000;
        mLightMaskLow = mask;
    }
    u32 getLightMask() const {
        return mLightMaskHigh << 16 | mLightMaskLow;
    }

private:
    // NOTE: Only the names of the first two values are official.
    enum DrawStatus {
        cDrawStatus_None,
        cDrawStatus_Drawing,
        cDrawStatus_Done,
    };

    struct Setting {
        u8 mStatus;     // at 0x0
        u8 mStageNum;   // at 0x1
        u8 mFirstMap;   // at 0x2
        u16 mLightNum;  // at 0x4
        u16 mPosX;      // at 0x6
        u16 mPosY;      // at 0x8
    };

    static const int MAX_NAME_LEN = 32;

private:
    // NOTE: The names are guesses.
    static void setMaterialAmbient(const GXColor& rColor);
    static void setMaterialIndirect();
    static void setMaterialTexMtx();

    u8 getDrawType() const {
        return mDrawType;
    }
    void setDrawType(u8 type) {
        mDrawType = static_cast<DrawType>(type);
    }
    bool isFull() const { return mSetting.mLightNum >= 2 && getDrawType() == cDrawType_TexMtx; }

    void drawTexture() const;
    void beginDraw(const GXColor& rAmbColor);
    void addLight(const LightObject& rLight);
    void endDraw();

private:
    s8 mLod;                              // at 0x30
    u16 mLightNum;                        // at 0x32
    nw4r::math::VEC3 unk34;               // at 0x34
    u16 mLightMaskLow;                    // at 0x40
    u16 mLightMaskHigh;                   // at 0x42
    u16 mIndex;                           // at 0x44
    DrawType mDrawType;                   // at 0x48
    f32* mpEffectScale;                   // at 0x4C
    Pttrn* mpPttrn;                       // at 0x50
    char mName[MAX_NAME_LEN];             // at 0x54
    const LightTextureManager* mpManager; // at 0x74
    Setting mSetting;                     // at 0x78

    static u16 sTextureSize;
    static CpuTexture* spPatternSet[cPttrn_Max];

    static u16 sDrawWidth;
    static u16 sDrawHeight;
    static u16 sDrawPosX;
    static u16 sDrawPosY;
    static u16 sTexWidth;
    static u16 sTexHeight;
    static u16 sDrawNumX;
    static u16 sDrawNumY;
    static CpuTexture* spNormalEnvironment;
};

} // namespace EGG

#endif
