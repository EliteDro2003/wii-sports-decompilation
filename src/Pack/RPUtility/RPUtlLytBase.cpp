#include <Pack/RPKernel.h>
#include <Pack/RPSystem.h>
#include <Pack/RPUtility.h>

#include <egg/core.h>
#include <egg/gfxe.h>
#include <egg/math.h>

#include <nw4r/math.h>

#include <revolution/GX.h>

// NOTE: No official symbols exist for this translation unit. Names are guesses.
// The helpers below have unknown owners, so they keep their address names.

extern "C" void fn_801C40C0() {}

extern "C" void fn_801C40BC() {}

extern "C" void fn_801C40B8() {}

extern "C" void fn_801C4034(EGG::Archive* pArchive, const char* pName,
                            RPSysLytResAccessor* pAccessor) {
    pAccessor->mountArchive(
        RPSysResourceManager::GetFileFromArchive(pArchive, pName, NULL), NULL);
}

extern "C" void fn_801C4030() {}

extern "C" void fn_801C3ABC(f32 x, f32 y, f32 z) {
    GXPosition3f32(x, y, z);
}

extern "C" void fn_801C3AB8() {}

void RPUtlLytBase::beginDrawLine(GXColor color, u16 verts, u8 width) {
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
    u32 colors[4]; // at 0x20
};

struct RPUtlLytColorOwner {
    char UNK_0x0[0x30];
    RPUtlLytColorEntry** ppEntries; // at 0x30
};

extern "C" u32 fn_801C389C(RPUtlLytColorOwner* pOwner, u16 entry, u8 idx) {
    return pOwner->ppEntries[entry]->colors[idx];
}

extern "C" void fn_801C348C() {}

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
