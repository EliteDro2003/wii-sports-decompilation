#include <egg/gfxe/eggLightObject.h>

#include <egg/gfxe/eggDrawGX.h>
#include <egg/gfxe/eggLightTexture.h>
#include <egg/prim.h>

#include <nw4r/g3d.h>
#include <nw4r/math.h>

#include <revolution/GX.h>
#include <revolution/MTX.h>

namespace EGG {

template <> const char* IBinary<LightObject>::spExtension = "blobj";

// NOTE: The names are guesses.
static const nw4r::math::_VEC3 ZERO = {0.0f, 0.0f, 0.0f};

#define CLAMP_COLOR(x) ((x) <= 255.0f ? (x) : 255.0f)

LightObject::LightObject()
    : mIndex(0),
      mAt(0.0f, 0.0f, 0.0f),
      mPos(-10000.0f, 10000.0f, 10000.0f),
      mDir(0.0f, -1.0f, 0.0f),
      mColor(DrawGX::WHITE),
      mIntensity(1.0f),
      mCoordType(cCoordType_World),
      mDistance(1.0f),
      mDarkColor(DrawGX::BLACK),
      mLightType(cLightType_Directional),
      mCutoff(90.0f),
      mRefDistance(0.5f),
      mRefBrightness(0.5f),
      mSpotFn(GX_SP_OFF),
      mDistAttnFn(GX_DA_OFF),
      mShininess(16.0f),
      mFlags(cFlag_Default) {}

void LightObject::Reset() {
    SetPosAt(nw4r::math::VEC3(-10000.0f, 10000.0f, 10000.0f),
             nw4r::math::VEC3(0.0f, 0.0f, 0.0f));

    mFlags = cFlag_Default;
    mColor = DrawGX::WHITE;
    mDarkColor = DrawGX::BLACK;
    mIntensity = 1.0f;
    mCoordType = cCoordType_World;
    mLightType = cLightType_Directional;
    mCutoff = 90.0f;
    mRefDistance = 0.5f;
    mRefBrightness = 0.5f;
    mSpotFn = GX_SP_OFF;
    mDistAttnFn = GX_DA_OFF;
    mShininess = 16.0f;

    mAttnKA = 0.0f;
    mAttnAA = 0.0f;
    mAttnKB = 0.0f;
    mAttnAB = 0.0f;
    mAttnKC = 0.0f;
    mAttnAC = 0.0f;
}

void LightObject::Calc() {
    mFinalDir = mDir;

    mFinalColor.r = CLAMP_COLOR(mColor.r * mIntensity);
    mFinalColor.g = CLAMP_COLOR(mColor.g * mIntensity);
    mFinalColor.b = CLAMP_COLOR(mColor.b * mIntensity);
    mFinalColor.a = mColor.a;
}

void LightObject::CalcView(const nw4r::math::MTX34& rCameraMtx) {
    switch (mCoordType) {
    case cCoordType_WorldHalfAngle: {
        nw4r::math::VEC3 cameraDir(-rCameraMtx._20, -rCameraMtx._21,
                                   -rCameraMtx._22);
        nw4r::math::VEC3 half;

        if (nw4r::math::VEC3Len(&cameraDir) > 0.0f) {
            C_VECHalfAngle(mDir, cameraDir, half);
            PSVECScale(half, mFinalDir, -1.0f);
        } else {
            mFinalDir.x = mFinalDir.y = 0.0f;
            mFinalDir.z = 1.0f;
        }
        break;
    }

    // The original leaves out one of the values
    case cCoordType_World:
    case cCoordType_View:
    case cCoordType_CameraFront:
    case cCoordType_None:
        break;
    }

    switch (mCoordType) {
    case cCoordType_CameraFront:
        mViewDir.x = mViewAt.x = 0.0f;
        mViewDir.y = mViewAt.y = 0.0f;
        mViewDir.z = -1.0f;
        mViewAt.z = mViewDir.z * mDistance;
        mViewPos.x = mViewPos.y = mViewPos.z = 0.0f;
        break;

    case cCoordType_CameraBack:
        mViewDir.x = mViewPos.x = 0.0f;
        mViewDir.y = mViewPos.y = 0.0f;
        mViewDir.z = 1.0f;
        mViewPos.z = mViewDir.z * mDistance;
        mViewAt.x = mViewAt.y = mViewAt.z = 0.0f;
        break;

    case cCoordType_View:
        mViewDir = mDir;
        mViewAt = mAt;
        mViewPos = mPos;
        break;

    case cCoordType_World:
    case cCoordType_WorldHalfAngle: {
        nw4r::math::VEC3TransformCoord(&mViewPos, &rCameraMtx, &mPos);
        nw4r::math::VEC3TransformCoord(&mViewAt, &rCameraMtx, &mAt);
        nw4r::math::VEC3TransformNormal(&mViewDir, &rCameraMtx, &mFinalDir);

        f32 len = nw4r::math::VEC3Len(&mViewDir);
        if (len > 0.0f) {
            f32 inv = 1.0f / len;
            mViewDir.x *= inv;
            mViewDir.y *= inv;
            mViewDir.z *= inv;
        } else {
            mViewDir.x = mViewDir.y = mViewDir.z = 0.0f;
        }
        break;
    }

    case cCoordType_None:
        break;
    }
}

void LightObject::CalcFinalDirColor(const LightTexture& rTexture,
                                    nw4r::math::VEC3* pDir,
                                    GXColor* pColor) const {
#line 194
    EGG_ASSERT(pDir);
#line 195
    EGG_ASSERT(pColor);

    f32 scale = rTexture.getEffectScale(mIndex);

    if (scale < 1.0f) {
        pColor->r = mFinalColor.r * scale;
        pColor->g = mFinalColor.g * scale;
        pColor->b = mFinalColor.b * scale;
        pColor->a = mFinalColor.a * scale;
    } else {
        *pColor = mFinalColor;
    }

    *pDir = mViewDir;
}

void LightObject::InitGX(GXLightObj* pObj) const {
#line 281
    EGG_ASSERT(pObj);

    if (pObj != NULL && (mFlags & cFlag_Enable) && (mFlags & cFlag_Hardware)) {
        GXInitLightColor(pObj, mFinalColor);

        switch (mLightType) {
        case cLightType_Directional: {
            nw4r::math::VEC3 pos = mViewDir * -1e10f;
            GXInitLightPos(pObj, pos.x, pos.y, pos.z);
            GXInitLightDir(pObj, ZERO.x, ZERO.y, ZERO.z);
            break;
        }

        case cLightType_Point:
            GXInitLightPos(pObj, mViewPos.x, mViewPos.y, mViewPos.z);
            GXInitLightDir(pObj, ZERO.x, ZERO.y, ZERO.z);
            break;

        case cLightType_Spot:
            GXInitLightPos(pObj, mViewPos.x, mViewPos.y, mViewPos.z);
            GXInitLightDir(pObj, mViewDir.x, mViewDir.y, mViewDir.z);
            break;
        }

        if (mFlags & cFlag_AttnA) {
            GXInitLightAttnA(pObj, mAttnAA, mAttnAB, mAttnAC);
        } else {
            GXInitLightSpot(pObj, mCutoff > 0.0f ? mCutoff : 0.0001f, mSpotFn);
        }

        if (mFlags & cFlag_AttnK) {
            GXInitLightAttnK(pObj, mAttnKA, mAttnKB, mAttnKC);
        } else {
#line 323
            EGG_ASSERT_MSG(0.0f < mRefBrightness && mRefBrightness < 1.0f,
                           "ref brightness B must be (0 < B && B < 1)");
            f32 distance = mDistance;
            GXInitLightDistAttn(pObj, mRefDistance * distance, mRefBrightness,
                                mDistAttnFn);
        }

        if (mFlags & cFlag_Shininess) {
            GXInitLightAttn(pObj, 0.0f, 0.0f, 1.0f, mShininess / 2.0f, 0.0f,
                            1.0f - mShininess / 2.0f);
        }
    } else {
        GXColor black = {0, 0, 0, 255};
        GXInitLightColor(pObj, black);
    }
}

void LightObject::CopyToG3D_World(nw4r::g3d::LightObj& rObj) const {
    if ((mFlags & cFlag_Enable) && (mFlags & cFlag_Hardware)) {
        rObj.Clear();

        if (!(mFlags & cFlag_Color)) {
            rObj.DisableColor();
        }
        if (!(mFlags & cFlag_Alpha)) {
            rObj.DisableAlpha();
        }

        rObj.Enable();
    } else {
        rObj.Disable();
    }
}

void LightObject::CopyToG3D_View(
    nw4r::g3d::LightObj& rObj, const nw4r::math::MTX34& rInvCameraMtx) const {

    if (!rObj.IsEnable()) {
        return;
    }

    rObj.InitLightColor(mFinalColor);

    nw4r::math::VEC3 dir;
    nw4r::math::VEC3 pos;

    switch (mLightType) {
    case cLightType_Directional:
        nw4r::math::VEC3TransformNormal(&dir, &rInvCameraMtx, &mViewDir);
        nw4r::math::VEC3Scale(&pos, &dir, -1e10f);
        dir.x = dir.y = dir.z = 0.0f;
        break;

    case cLightType_Point:
        nw4r::math::VEC3TransformCoord(&pos, &rInvCameraMtx, &mViewPos);
        dir.x = dir.y = dir.z = 0.0f;
        break;

    case cLightType_Spot:
        nw4r::math::VEC3TransformCoord(&pos, &rInvCameraMtx, &mViewPos);
        nw4r::math::VEC3TransformNormal(&dir, &rInvCameraMtx, &mViewDir);
        break;
    }

    rObj.InitLightPos(pos.x, pos.y, pos.z);
    rObj.InitLightDir(dir.x, dir.y, dir.z);

    if (mFlags & cFlag_AttnA) {
        rObj.InitLightAttnA(mAttnAA, mAttnAB, mAttnAC);
    } else {
        rObj.InitLightSpot(mCutoff > 0.0f ? mCutoff : 0.0001f, mSpotFn);
    }

    if (mFlags & cFlag_AttnK) {
        rObj.InitLightAttnK(mAttnKA, mAttnKB, mAttnKC);
    } else {
#line 425
        EGG_ASSERT_MSG(0.0f < mRefBrightness && mRefBrightness < 1.0f,
                       "ref brightness B must be (0 < B && B < 1)");
        f32 distance = mDistance;
        rObj.InitLightDistAttn(mRefDistance * distance, mRefBrightness,
                               mDistAttnFn);
    }

    if (mFlags & cFlag_Shininess) {
        rObj.InitLightShininess(mShininess);
    }
}

void LightObject::CopyFromG3D(const nw4r::g3d::ResAnmLight& rLight,
                              f32 frame) {
    nw4r::g3d::LightAnmResult result;
    rLight.GetAnmResult(&result, frame);

    if (result.flags & nw4r::g3d::LightAnmResult::FLAG_LIGHT_ENABLE) {
        nw4r::g3d::LightAnmResult::LightType type =
            static_cast<nw4r::g3d::LightAnmResult::LightType>(
                result.flags &
                nw4r::g3d::LightAnmResult::FLAG_LIGHT_TYPE_MASK);
        Reset();

        switch (type) {
        case nw4r::g3d::LightAnmResult::LIGHTTYPE_POINT:
            mLightType = cLightType_Point;
            mColor = result.color;
            SetPos(result.pos);
            SetDir(nw4r::math::VEC3(0.0f, 0.0f, 0.0f));
            mSpotFn = GX_SP_OFF;
            mCutoff = 0.0f;
            mRefDistance = result.refDistance;
            mRefBrightness = result.refBrightness;
            mDistAttnFn = result.distFunc;
            break;

        case nw4r::g3d::LightAnmResult::LIGHTTYPE_DIRECTIONAL:
            mLightType = cLightType_Directional;
            mColor = result.color;
            SetPos(result.pos);
            SetAt(result.aim);
            SetAttnA(1.0f, 0.0f, 0.0f);
            SetAttnK(1.0f, 0.0f, 0.0f);
            break;

        case nw4r::g3d::LightAnmResult::LIGHTTYPE_SPOT:
            mLightType = cLightType_Spot;
            mColor = result.color;
            SetPos(result.pos);
            SetAt(result.aim);
            mSpotFn = result.spotFunc;
            mCutoff = result.cutoff;
            mDistAttnFn = result.distFunc;
            mRefDistance = result.refDistance;
            mRefBrightness = result.refBrightness;
            break;

        default:
#line 493
            EGG_ASSERT(0);
            break;
        }

        SetFlag(cFlag_Color, result.flags &
                                 nw4r::g3d::LightAnmResult::FLAG_COLOR_ENABLE);
        SetFlag(cFlag_Alpha, result.flags &
                                 nw4r::g3d::LightAnmResult::FLAG_ALPHA_ENABLE);
        SetEnable(true);
    } else {
        SetEnable(false);
    }
}

void LightObject::CalcDirDist() {
    mDir.x = mAt.x - mPos.x;
    mDir.y = mAt.y - mPos.y;
    mDir.z = mAt.z - mPos.z;

    mDistance = nw4r::math::VEC3Len(&mDir);
    if (mDistance > 0.0f) {
        mDir /= mDistance;
    } else {
        mDir.x = mDir.y = mDir.z = 0.0f;
    }
}

void LightObject::CalcAt() {
    mAt.x = (mDir.x * mDistance) + mPos.x;
    mAt.y = (mDir.y * mDistance) + mPos.y;
    mAt.z = (mDir.z * mDistance) + mPos.z;
}

const char* LightObject::GetBinaryType() const {
    return "LOBJ";
}

void LightObject::SetBinaryInner(const Bin& rBin) {
    const BinData* pData = &rBin.data;

    switch (rBin.header.version) {
    case 0:
        mLightType = cLightType_Directional;
        mSpotFn = static_cast<GXSpotFn>(pData->spotFn);
        mDistAttnFn = static_cast<GXDistAttnFn>(pData->distAttnFn);
        mIndex = pData->index;
        mFlags = pData->flags | cFlag_Texture | cFlag_Hardware | cFlag_Color |
                 cFlag_Alpha;
        mCoordType = pData->coordType;
        mIntensity = pData->intensity;
        SetPos(pData->pos);
        SetAt(pData->at);
        mColor = pData->color;
        mDarkColor = pData->darkColor;
        SetCutoff(pData->cutoff);
        SetRefDistance(pData->refDistance);
        SetRefBrightness(pData->refBrightness);
        break;

    case 1:
        mLightType = pData->lightType;
        mSpotFn = static_cast<GXSpotFn>(pData->spotFn);
        mDistAttnFn = static_cast<GXDistAttnFn>(pData->distAttnFn);
        mIndex = pData->index;
        mFlags = pData->flags;
        mCoordType = pData->coordType;
        mIntensity = pData->intensity;
        SetPos(pData->pos);
        SetAt(pData->at);
        mColor = pData->color;
        mDarkColor = pData->darkColor;
        SetCutoff(pData->cutoff);
        SetRefDistance(pData->refDistance);
        SetRefBrightness(pData->refBrightness);
        break;
    }

    Calc();
}

void LightObject::GetBinaryInner(Bin* pData) const {
#line 624
    EGG_ASSERT(pData);

    pData->data.lightType = mLightType;
    pData->data.spotFn = mSpotFn;
    pData->data.distAttnFn = mDistAttnFn;
    pData->data.index = mIndex;
    pData->data.flags = mFlags;
    pData->data.coordType = mCoordType;
    pData->data.intensity = mIntensity;
    pData->data.pos = mPos;
    pData->data.at = mAt;
    pData->data.color = mColor;
    pData->data.darkColor = mDarkColor;
    pData->data.cutoff = GetCutoff();
    pData->data.refDistance = GetRefDistance();
    pData->data.refBrightness = GetRefBrightness();
}

} // namespace EGG
