#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility.h>
#include <Pack/RPUtility/RPUtlLytFrameCursor.h>
#include <Pack/RPUtility/RPUtlLytAnmSocket.h>

#include <egg/core.h>
#include <egg/gfxe.h>
#include <egg/math.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// The helpers below have unknown owners, so they keep their address names.

// Converts a 0xAARRGGBB color.
#define ARGB_TO_COLOR(argb)                                                    \
    nw4r::ut::Color((argb) >> 16, (argb) >> 8, (argb), (argb) >> 24)

inline void SetArgb(GXColor& rColor, u32 argb) {
    rColor.a = argb >> 24;
    rColor.r = argb >> 16;
    rColor.g = argb >> 8;
    rColor.b = argb;
}

// The same body as fn_801C3B94, which the original inlines in fn_801C3D40.
inline void DrawLine2D(u32 argb, u8 width, f32 x1, f32 y1, f32 x2, f32 y2) {
    GXColor color;
    color.a = (argb >> 24) & 0xFF;
    color.r = (argb >> 16) & 0xFF;
    color.g = (argb >> 8) & 0xFF;
    color.b = argb & 0xFF;

    nw4r::math::MTX34 ident;
    ident._00 = 1.0f;
    ident._01 = 0.0f;
    ident._02 = 0.0f;
    ident._03 = 0.0f;
    ident._10 = 0.0f;
    ident._11 = 1.0f;
    ident._12 = 0.0f;
    ident._13 = 0.0f;
    ident._20 = 0.0f;
    ident._21 = 0.0f;
    ident._22 = 1.0f;
    ident._23 = 0.0f;

    GXLoadPosMtxImm(ident, GX_PNMTX0);
    EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                               EGG::DrawGX::ZMODE_ALWAYS);

    nw4r::math::VEC3 points[2];
    points[0].x = x1;
    points[0].y = y1;
    points[0].z = 0.0f;
    points[1].x = x2;
    points[1].y = y2;
    points[1].z = 0.0f;
    EGG::DrawGX::DrawLine(points, 2, color, width);
}


void RPUtlLytFrameBase::Draw() {}

void RPUtlLytFrameBase::Calc() {}

void RPUtlLytFrameBase::Reset() {}

RPUtlLytFrameBase::RPUtlLytFrameBase() {
    mpAccessor = RPSysLytResAccessor::create(NULL);
}

extern "C" void fn_801C4034(EGG::Archive* pArchive, const char* pName,
                            RPSysLytResAccessor* pAccessor) {
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive, pName, NULL), NULL);
}

extern "C" void fn_801C4030() {}

extern "C" void fn_801C3D40(u32 argb, u8 width, f32 left, f32 top, f32 right,
                            f32 bottom) {
    DrawLine2D(argb, width, left, top, right, top);
    DrawLine2D(argb, width, left, top, left, bottom);
    DrawLine2D(argb, width, left, bottom, right, bottom);
    DrawLine2D(argb, width, right, top, right, bottom);
}

extern "C" void fn_801C3ABC(f32 x, f32 y, f32 z) {
    GXPosition3f32(x, y, z);
}

extern "C" void fn_801C3B94(u32 argb, u8 width, f32 x1, f32 y1, f32 x2,
                            f32 y2) {
    GXColor color;
    SetArgb(color, argb);

    nw4r::math::MTX34 ident;
    ident._00 = 1.0f;
    ident._01 = 0.0f;
    ident._02 = 0.0f;
    ident._03 = 0.0f;
    ident._10 = 0.0f;
    ident._11 = 1.0f;
    ident._12 = 0.0f;
    ident._13 = 0.0f;
    ident._20 = 0.0f;
    ident._21 = 0.0f;
    ident._22 = 1.0f;
    ident._23 = 0.0f;

    GXLoadPosMtxImm(ident, GX_PNMTX0);
    EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                               EGG::DrawGX::ZMODE_ALWAYS);

    nw4r::math::VEC3 points[2];
    points[0].x = x1;
    points[0].y = y1;
    points[0].z = 0.0f;
    points[1].x = x2;
    points[1].y = y2;
    points[1].z = 0.0f;
    EGG::DrawGX::DrawLine(points, 2, color, width);
}


extern "C" void fn_801C3CB0(u32 argb, f32 x1, f32 y1, f32 x2,
                            f32 y2) {
    RPGrpRenderer::GetCurrentScreen()->BeginDrawQuad();
    GXColor color;
    SetArgb(color, argb);
    RPGrpRenderer::GetCurrentScreen()->DrawQuad(x1, y1, x2, y2, color);
}

extern "C" void fn_801C3AD0(u32 argb, int verts,
                            EGG::DrawGX::ZMode zmode) {
    GXColor color;
    SetArgb(color, argb);
    nw4r::math::MTX34 ident;

    ident._00 = 1.0f;
    ident._01 = 0.0f;
    ident._02 = 0.0f;
    ident._03 = 0.0f;
    ident._10 = 0.0f;
    ident._11 = 1.0f;
    ident._12 = 0.0f;
    ident._13 = 0.0f;
    ident._20 = 0.0f;
    ident._21 = 0.0f;
    ident._22 = 1.0f;
    ident._23 = 0.0f;

    GXLoadPosMtxImm(ident, GX_PNMTX0);
    EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR, zmode);
    GXSetChanMatColor(GX_COLOR0A0, color);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, verts);
}

extern "C" void fn_801C3AB8() {}

void RPUtlLytBase::beginDrawLine(u32 argb, int verts, u8 width) {
    GXColor color;
    SetArgb(color, argb);
    nw4r::math::MTX34 ident;

    ident._00 = 1.0f;
    ident._01 = 0.0f;
    ident._02 = 0.0f;
    ident._03 = 0.0f;
    ident._10 = 0.0f;
    ident._11 = 1.0f;
    ident._12 = 0.0f;
    ident._13 = 0.0f;
    ident._20 = 0.0f;
    ident._21 = 0.0f;
    ident._22 = 1.0f;
    ident._23 = 0.0f;

    GXLoadPosMtxImm(ident, GX_PNMTX0);
    EGG::DrawGX::BeginDrawLine(EGG::DrawGX::COLORCHAN_COLOR,
                               EGG::DrawGX::ZMODE_ALWAYS);
    GXSetChanMatColor(GX_COLOR0A0, color);
    GXSetLineWidth(width, 0);
    GXBegin(GX_LINESTRIP, GX_VTXFMT0, verts);
}

extern "C" void fn_801C39E4() {}

extern "C" void fn_801C39CC(f32 x, f32 y) {
    GXPosition3f32(x, y, 0.0f);
}

struct RPUtlLytColorEntry {
    u32 flags;  // at 0x0
    char UNK_0x4[0x20 - 0x4];
    GXColor colors[4]; // at 0x20
};

struct RPUtlLytColorOwner {
    char UNK_0x0[0x30];
    RPUtlLytColorEntry** ppEntries; // at 0x30
    char UNK_0x34[0x44 - 0x34];

    // The vtable pointer is at 0x44, after the data members.
    virtual void VF_0x08();
    virtual void VF_0x0C();
    virtual void VF_0x10();
    virtual void VF_0x14();
    virtual void VF_0x18();
    virtual void VF_0x1C();
    virtual void VF_0x20();
    virtual void VF_0x24();
    virtual void VF_0x28();
    virtual void VF_0x2C();
    virtual void VF_0x30();
    virtual void VF_0x34();
    virtual void VF_0x38();
    virtual void VF_0x3C();
    virtual void VF_0x40();
    virtual void VF_0x44();
    virtual void VF_0x48();
    virtual void VF_0x4C();
    virtual void VF_0x50();
    virtual void VF_0x54();
    virtual void VF_0x58();
    virtual u16 GetEntryNum(); // at 0x5C
};

extern "C" void fn_801C37EC(RPUtlLytColorOwner* pOwner, u16 entry, u8 idx,
                            const GXColor* pColor) {
    for (int i = 0; i < pOwner->GetEntryNum(); i++) {
        if (i == entry || entry == 0xFFFF) {
            RPUtlLytColorEntry* pEntry = pOwner->ppEntries[i];
            GXColor* pColors = pEntry->colors;
            pColors[idx] = *pColor;
            pEntry->flags |= 0x10;
        }
    }
}

extern "C" void fn_801C38B8(const char* pMsg, u32 argb,
                            BOOL shadow, f32 x, f32 y, f32 scale) {
    RPSysTextWriter* pWriter = RPSysTextWriter::instance();
    if (pWriter == NULL) {
        return;
    }

    pWriter->Begin();

    u32 oldFlag = pWriter->GetDrawFlag();
    if (!shadow) {
        pWriter->SetDrawFlag(0x100);
    } else {
        pWriter->SetDrawFlag(0x110);
    }

    pWriter->SetTextColor(ARGB_TO_COLOR(argb));
    f32 size = 0.7f * scale;
    pWriter->SetScale(size, size);
    pWriter->Printf(x, y, pMsg);

    pWriter->SetDrawFlag(oldFlag);
    pWriter->End();
}

extern "C" u32 fn_801C389C(RPUtlLytColorOwner* pOwner, u16 entry, u8 idx) {
    return *reinterpret_cast<u32*>(&pOwner->ppEntries[entry]->colors[idx]);
}

// An unknown object with the four side planes of a view frustum.
struct RPUtlLytClipper {
    nw4r::math::VEC3 mLocalEdges[4];   // at 0x0
    nw4r::math::VEC3 mEdges[4];        // at 0x30
    nw4r::math::VEC3 mLocalNormals[4]; // at 0x60
    nw4r::math::VEC3 mNormals[4];      // at 0x90
    nw4r::math::VEC3 mOrigin;          // at 0xC0
};

extern "C" void fn_801C3574(RPUtlLytClipper* pClipper,
                            const EGG::Frustum* pFrustum,
                            const RPGrpCamera* pCamera) {
    f32 near = pFrustum->GetNearZ();
    f32 aspect = static_cast<f32>(EGG::Screen::GetSizeXMax()) /
                 static_cast<f32>(EGG::Screen::GetSizeYMax());
    f32 scale = 1.0f;
    f32 h = scale * (near * pFrustum->GetTanFovy());
    f32 w = h * aspect;

    nw4r::math::VEC3 edges[4];
    edges[0] = nw4r::math::VEC3(-w, 0.0f, -near);
    edges[1] = nw4r::math::VEC3(0.0f, h, -near);
    edges[2] = nw4r::math::VEC3(w, 0.0f, -near);
    edges[3] = nw4r::math::VEC3(0.0f, -h, -near);

    for (int i = 0; i < 4; i++) {
        nw4r::math::VEC3Normalize(&edges[i], &edges[i]);
        pClipper->mLocalEdges[i] = edges[i];
        nw4r::math::VEC3TransformNormal(&pClipper->mEdges[i],
                                        &pCamera->GetWorldMtx(),
                                        &pClipper->mLocalEdges[i]);
    }

    pClipper->mLocalNormals[0] =
        nw4r::math::VEC3(-edges[0].z, 0.0f, edges[0].x);
    pClipper->mLocalNormals[1] =
        nw4r::math::VEC3(0.0f, edges[1].z, -edges[1].y);
    pClipper->mLocalNormals[2] =
        nw4r::math::VEC3(edges[2].z, 0.0f, -edges[2].x);
    pClipper->mLocalNormals[3] =
        nw4r::math::VEC3(0.0f, -edges[3].z, edges[3].y);

    for (int i = 0; i < 4; i++) {
        nw4r::math::VEC3Normalize(&pClipper->mLocalNormals[i],
                                  &pClipper->mLocalNormals[i]);
        nw4r::math::VEC3TransformNormal(&pClipper->mNormals[i],
                                        &pCamera->GetWorldMtx(),
                                        &pClipper->mLocalNormals[i]);
    }

    pClipper->mOrigin = pCamera->GetPosition();
}

extern "C" BOOL fn_801C3490(const RPUtlLytClipper* pClipper,
                            const nw4r::math::VEC3* pPos, f32 radius) {
    nw4r::math::VEC3 delta;
    nw4r::math::VEC3Sub(&delta, pPos, &pClipper->mOrigin);

    for (int i = 0; i < 4; i++) {
        if (delta.x * pClipper->mNormals[i].x +
                delta.y * pClipper->mNormals[i].y +
                delta.z * pClipper->mNormals[i].z <
            -radius) {
            return FALSE;
        }
    }

    return TRUE;
}

void RPUtlLytFrameBase::VF_0x18() {}

// Two unknown layout objects that each pick one animation from a table and
// start it from the beginning.
struct RPUtlLytAnmSetA {
    char UNK_0x0[0x8];
    int mAnmIdx;   // at 0x8
    bool mIsPlaying; // at 0xC
    bool mIsDone;    // at 0xD
    char UNK_0xE[0x9C - 0xE];
    RPSysLytAnmObj* mpAnms[5];   // at 0x9C
    RPUtlLytAnmSocket* mpSocket; // at 0xB0
};

struct RPUtlLytAnmSetB {
    char UNK_0x0[0x8];
    int mAnmIdx; // at 0x8
    char UNK_0xC[0xA4 - 0xC];
    RPSysLytAnmObj* mpAnms[2]; // at 0xA4
    bool mIsPlaying;           // at 0xAC
    bool mIsDone;              // at 0xAD
};

inline void RewindAnm(RPSysLytAnmObj* pAnmObj) {
    pAnmObj->setFrame(pAnmObj->getStartFrame());
    pAnmObj->setFlags(0);
    pAnmObj->setEnabled(1);
}

extern "C" void fn_801C33F0(RPUtlLytAnmSetA* pSet, int idx) {
    if (pSet->mIsPlaying) {
        return;
    }

    pSet->mAnmIdx = idx;
    pSet->mIsPlaying = true;
    pSet->mIsDone = false;

    RewindAnm(pSet->mpAnms[idx]);
    pSet->mpAnms[pSet->mAnmIdx]->setFrame(0.0f);

    if (pSet->mpSocket != NULL) {
        pSet->mpSocket->Start();
    }
}

extern "C" void fn_801C3374(RPUtlLytAnmSetB* pSet) {
    if (pSet->mIsPlaying) {
        return;
    }

    RewindAnm(pSet->mpAnms[pSet->mAnmIdx]);
    pSet->mpAnms[pSet->mAnmIdx]->setFrame(0.0f);

    pSet->mIsPlaying = true;
    pSet->mIsDone = false;
}

extern "C" f32 fn_801C32BC(int type, f32 t) {
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }

    switch (type) {
    case 0:
        return t;
    case 1:
        return EGG::Math<f32>::sin(0.5f * (t * EGG::Math<f32>::pi()));
    case 2:
        return t * t;
    case 3:
        return EGG::Math<f32>::sqrt(t);
    case 4:
        return 0.5f * (1.0f - EGG::Math<f32>::cos(t * EGG::Math<f32>::pi()));
    }

    return 0.0f;
}

// An unknown pair of points.
struct RPUtlLytPointPair {
    EGG::Vector3f mFirst;  // at 0x0
    EGG::Vector3f mSecond; // at 0xC
};

extern "C" EGG::Vector3f fn_801C32B4(const RPUtlLytPointPair* pPair) {
    return pPair->mFirst + pPair->mSecond;
}

extern "C" void fn_801C3250(nw4r::math::VEC3* pOut,
                            const nw4r::math::MTX34* pMtx,
                            const nw4r::math::VEC3* pVec) {
    f32 x = pMtx->_00 * pVec->x + pMtx->_01 * pVec->y + pMtx->_02 * pVec->z;
    f32 y = pMtx->_10 * pVec->x + pMtx->_11 * pVec->y + pMtx->_12 * pVec->z;
    f32 z = pMtx->_20 * pVec->x + pMtx->_21 * pVec->y + pMtx->_22 * pVec->z;
    pOut->x = x;
    pOut->y = y;
    pOut->z = z;
}
