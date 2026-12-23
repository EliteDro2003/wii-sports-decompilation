#ifndef EGG_GFXE_LIGHT_OBJECT_H
#define EGG_GFXE_LIGHT_OBJECT_H
#include <egg/types_egg.h>

#include <egg/core.h>
#include <egg/math.h>

#include <nw4r/g3d.h>

#include <revolution/GX.h>

namespace EGG {

class LightObject : public IBinary<LightObject> {
public:
    // NOTE: The names of the values are guesses.
    enum LightType {
        cLightType_Point,
        cLightType_Directional,
        cLightType_Spot,
    };

    // How CalcView finds the position and direction in view space.
    // NOTE: The names are guesses.
    enum CoordType {
        cCoordType_World,
        cCoordType_WorldHalfAngle, // Color uses the half angle to the camera
        cCoordType_View,
        cCoordType_CameraFront,
        cCoordType_CameraBack,
        cCoordType_None,
    };

    struct BinData {
        u8 spotFn;                // at 0x10
        u8 distAttnFn;            // at 0x11
        u8 coordType;             // at 0x12
        u8 lightType;             // at 0x13
        u16 index;                // at 0x14
        u16 flags;                // at 0x16
        nw4r::math::_VEC3 pos;    // at 0x18
        nw4r::math::_VEC3 at;     // at 0x24
        f32 intensity;            // at 0x30
        GXColor color;            // at 0x34
        GXColor darkColor;        // at 0x38
        f32 cutoff;               // at 0x3C
        f32 refDistance;          // at 0x40
        f32 refBrightness;        // at 0x44
        u8 PADDING_0x48[0x50 - 0x48];
    };

public:
    LightObject();

    virtual void SetBinaryInner(const Bin& rBin); // at 0x8
    virtual void GetBinaryInner(Bin* pBin) const; // at 0xC

    virtual const char* GetBinaryType() const; // at 0x10

    virtual u8 GetVersion() const { // at 0x18
        return VERSION;
    }

    void Reset();
    void Calc();
    /**
     * @brief Calculates the position and direction in view space
     *
     * @param rCameraMtx View matrix
     */
    void CalcView(const nw4r::math::MTX34& rCameraMtx);

    void CalcFinalDirColor(const LightTexture& rTexture,
                           nw4r::math::VEC3* pDir, GXColor* pColor) const;

    void InitGX(GXLightObj* pObj) const;

    void CopyToG3D_World(nw4r::g3d::LightObj& rObj) const;
    void CopyToG3D_View(nw4r::g3d::LightObj& rObj,
                        const nw4r::math::MTX34& rInvCameraMtx) const;

    void CopyFromG3D(const nw4r::g3d::ResAnmLight& rLight, f32 frame);

    void CalcDirDist();

    /**
     * @brief Calculates the target from the position, direction and distance
     */
    void CalcAt();

    void SetPos(const nw4r::math::VEC3& rPos) {
        mPos = rPos;
        CalcDirDist();
    }
    // NOTE: Name is a guess.
    void SetAt(const nw4r::math::VEC3& rAt) {
        mAt = rAt;
        CalcDirDist();
    }

    void SetPosAt(const nw4r::math::VEC3& rPos, const nw4r::math::VEC3& rAt) {
        mPos = rPos;
        mAt = rAt;
        CalcDirDist();
    }

    // NOTE: Name is a guess. The parameter's name comes from the assert.
    void SetDir(const nw4r::math::VEC3& dir) {
#line 559
        EGG_ASSERT(VEC3Len( &dir ) > 0.f);
        mDir = dir;
        CalcAt();
    }

    // NOTE: Name is a guess (RPGolFieldManager).
    const nw4r::math::VEC3& GetDir() const {
        return mDir;
    }

    // NOTE: The names below are guesses.
    void SetIndex(u16 index) {
        mIndex = index;
    }
    u16 GetIndex() const {
        return mIndex;
    }

    bool IsEnable() const {
        return mFlags & cFlag_Enable;
    }
    void SetEnable(bool enable) {
        if (enable) {
            mFlags |= cFlag_Enable;
        } else {
            mFlags &= ~cFlag_Enable;
        }
    }
    bool IsEnableTexture() const {
        return mFlags & cFlag_Texture;
    }

    const GXColor& GetDarkColor() const {
        return mDarkColor;
    }
    f32 GetIntensity() const {
        return mIntensity;
    }

    f32 GetCutoff() const {
        return mCutoff;
    }
    void SetCutoff(f32 cutoff) {
        mCutoff = cutoff;
    }
    f32 GetRefDistance() const {
        return mRefDistance;
    }
    void SetRefDistance(f32 distance) {
        mRefDistance = distance;
    }
    f32 GetRefBrightness() const {
        return mRefBrightness;
    }
    void SetRefBrightness(f32 brightness) {
        mRefBrightness = brightness;
    }

private:
    enum {
        cFlag_Enable = 1 << 0,
        cFlag_Texture = 1 << 5,
        cFlag_Hardware = 1 << 6,
        cFlag_AttnA = 1 << 7,
        cFlag_AttnK = 1 << 8,
        cFlag_Color = 1 << 9,
        cFlag_Alpha = 1 << 10,
        cFlag_Shininess = 1 << 11,

        cFlag_Default = cFlag_Enable | cFlag_Texture | cFlag_Hardware |
                        cFlag_Color | cFlag_Alpha,
    };

    static const u8 VERSION = 1;

private:
    // NOTE: The names are guesses.
    void SetFlag(u16 flag, bool enable) {
        if (enable) {
            mFlags |= flag;
        } else {
            mFlags &= ~flag;
        }
    }

    void SetAttnA(f32 a, f32 b, f32 c) {
        mFlags |= cFlag_AttnA;
        mAttnAA = a;
        mAttnAB = b;
        mAttnAC = c;
    }
    void SetAttnK(f32 a, f32 b, f32 c) {
        mFlags |= cFlag_AttnK;
        mAttnKA = a;
        mAttnKB = b;
        mAttnKC = c;
    }

private:
    u16 mIndex;               // at 0x4
    nw4r::math::VEC3 mAt;     // at 0x8
    nw4r::math::VEC3 mPos;    // at 0x14
    nw4r::math::VEC3 mDir;    // at 0x20
    GXColor mColor;           // at 0x2C
    f32 mIntensity;           // at 0x30
    u32 mCoordType;           // at 0x34
    f32 mDistance;            // at 0x38
    GXColor mDarkColor;       // at 0x3C
    u32 mLightType;           // at 0x40
    f32 mCutoff;              // at 0x44
    f32 mRefDistance;         // at 0x48
    f32 mRefBrightness;       // at 0x4C
    f32 mAttnAA;              // at 0x50
    f32 mAttnAB;              // at 0x54
    f32 mAttnAC;              // at 0x58
    f32 mAttnKA;              // at 0x5C
    f32 mAttnKB;              // at 0x60
    f32 mAttnKC;              // at 0x64
    GXSpotFn mSpotFn;         // at 0x68
    GXDistAttnFn mDistAttnFn; // at 0x6C
    f32 mShininess;           // at 0x70
    u16 unk74;
    u16 mFlags; // at 0x76
    u32 unk78;
    nw4r::math::VEC3 mFinalDir; // at 0x7C
    GXColor mFinalColor;        // at 0x88
    nw4r::math::VEC3 mViewPos;  // at 0x8C
    nw4r::math::VEC3 mViewAt;   // at 0x98
    nw4r::math::VEC3 mViewDir;  // at 0xA4
};

} // namespace EGG

#endif
