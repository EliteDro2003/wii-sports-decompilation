#ifndef EGG_GFXE_LIGHT_TEXTURE_MANAGER_H
#define EGG_GFXE_LIGHT_TEXTURE_MANAGER_H
#include <egg/types_egg.h>

#include <egg/core/eggIBinary.h>
#include <egg/gfxe/eggLightTexture.h>
#include <egg/gfxe/eggScreen.h>
#include <egg/prim.h>

namespace EGG {

// Forward declarations
class LightManager;
class LightObject;

class LightTextureManager : public IBinary<LightTextureManager> {
public:
    struct BinData {
        u16 texNum; // at 0x10
        u8 PADDING_0x12[0x20 - 0x12];
        // The binaries of the textures follow
    };

public:
    LightTextureManager(const LightManager* pManager);

    virtual void SetBinaryInner(const IBinary::Bin& rBinary); // at 0x8
    virtual void GetBinaryInner(IBinary::Bin* pBinary) const; // at 0xC

    virtual const char* GetBinaryType() const; // at 0x10

    virtual u32 GetBinarySize() const { // at 0x14
        return sizeof(Bin);
    }

    virtual u8 GetVersion() const; // at 0x18

    u16 createTexture(const char* pName);
    u16 replaceModelTexture(int, ModelEx*) const;
    int getTextureIndex(const char* pName) const;

    LightTexture* getTexture(const char* pName) const;
    void setTextureBinary(const LightTexture::Bin& rBin);

    void correctLightObject();
    void frameReset();
    void drawAndCaptureTexture(LightManager*, const Screen::DataEfb&, f32, f32,
                               f32, f32);

    void setEnable(bool enable) {
        if (enable) {
            mFlags |= cFlag_Enable;
        } else {
            mFlags &= ~cFlag_Enable;
        }
    }

    bool isEnable() const {
        return mFlags & cFlag_Enable;
    }

    void setFlag2() {
        mFlags |= cFlag_2;
    }

    bool isEnableClearWorkSpace() const {
        return mFlags & cFlag_ClearWorkSpace;
    }

    // NOTE: The name is a guess.
    bool isFlag5() const {
        return mFlags & cFlag_5;
    }

    u16 getLightObjectMax() const {
        return mLightObjectMax;
    }

    LightTexture* getTexture(u16 index) const {
#line 112
        EGG_ASSERT(index < mTexNum);
        return mppLightTextures[index];
    }

    // NOTE: The name is a guess.
    const LightObject* getLightObject(u16 index) const {
#line 179
        EGG_ASSERT(index < mLightObjectMax);
        return mppLightObjs[index];
    }

    // NOTE: The name is a guess.
    const LightManager* getLightManager() const {
        return mpLightManager;
    }

    u32 getMax() const {
        return LIGHT_TEX_MAX;
    }

private:
    enum {
        cFlag_1 = 1 << 1,
        cFlag_2 = 1 << 2,
        cFlag_ClearWorkSpace = 1 << 3,
        cFlag_Enable = 1 << 4,
        cFlag_5 = 1 << 5,
        cFlag_6 = 1 << 6,
    };

    static const u8 VERSION = 0;

    static const int LIGHT_TEX_MAX = 32;
    static const int LIGHT_OBJ_MAX = 32;

private:
    u8 mFlags;                          // at 0x4
    u16 mTexNum;                        // at 0x6
    LightTexture** mppLightTextures;    // at 0x8
    const LightManager* mpLightManager; // at 0xC
    u32 mDrawFlags;                     // at 0x10
    u16 mLightObjectMax;                // at 0x14
    const LightObject** mppLightObjs;   // at 0x18
};

} // namespace EGG

#endif
