#include <Pack/RPGraphics/RPGrpModelAnmImplement.h>

// The original has RPGrpModelAnmImplement's vtable in the middle of the .data
// that these functions share with RPGrpModelAnmImplement.cpp. MWCC puts vtables
// after a file's jump tables, so this is a separate file. Its name is a guess.

template <>
void RPGrpModelAnmG3D::RegistFromResFile(Anm anm, AnmIdx idx,
                                         RPGrpHandle handle,
                                         const char* pName, u32 /* arg4 */) {
    InternalRegist(anm, idx);

    switch (anm) {
    case Anm_Chr: {
        const nw4r::g3d::ResAnmChr chr =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmChr>(handle, pName);

        RegistAnmChr(idx, chr);
        break;
    }

    case Anm_Clr: {
        const nw4r::g3d::ResAnmClr clr =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmClr>(handle, pName);

        RegistAnmClr(idx, clr);
        break;
    }

    case Anm_TexPat: {
        const nw4r::g3d::ResAnmTexPat pat =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmTexPat>(handle,
                                                                   pName);

        RegistAnmTexPat(idx, pat);
        break;
    }

    case Anm_TexSrt: {
        const nw4r::g3d::ResAnmTexSrt srt =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmTexSrt>(handle,
                                                                   pName);

        RegistAnmTexSrt(idx, srt);
        break;
    }

    case Anm_Vis: {
        const nw4r::g3d::ResAnmVis vis =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmVis>(handle, pName);

        RegistAnmVis(idx, vis);
        break;
    }

    case Anm_Shp: {
        const nw4r::g3d::ResAnmShp shp =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmShp>(handle, pName);

        RegistAnmShp(idx, shp);
        break;
    }

    case Anm_6: {
        const nw4r::g3d::ResAnmVis vis =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmVis>(handle, pName);

        RegistAnmVis(idx, vis);
        break;
    }

    case Anm_7: {
        const nw4r::g3d::ResAnmVis vis =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmVis>(handle, pName);

        RegistAnmVis(idx, vis);
        break;
    }

    default: {
        break;
    }
    }
}

template <>
void RPGrpModelAnmG3D::RegistFromResFile(Anm anm, AnmIdx idx,
                                         RPGrpHandle handle, u32 id) {
    InternalRegist(anm, idx);

    switch (anm) {
    case Anm_Chr: {
        const nw4r::g3d::ResAnmChr chr =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmChr>(handle, id);

        RegistAnmChr(idx, chr);
        break;
    }

    case Anm_Clr: {
        const nw4r::g3d::ResAnmClr clr =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmClr>(handle, id);

        RegistAnmClr(idx, clr);
        break;
    }

    case Anm_TexPat: {
        const nw4r::g3d::ResAnmTexPat pat =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmTexPat>(handle, id);

        RegistAnmTexPat(idx, pat);
        break;
    }

    case Anm_TexSrt: {
        const nw4r::g3d::ResAnmTexSrt srt =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmTexSrt>(handle, id);

        RegistAnmTexSrt(idx, srt);
        break;
    }

    case Anm_Vis: {
        const nw4r::g3d::ResAnmVis vis =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmVis>(handle, id);

        RegistAnmVis(idx, vis);
        break;
    }

    case Anm_Shp: {
        const nw4r::g3d::ResAnmShp shp =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmShp>(handle, id);

        RegistAnmShp(idx, shp);
        break;
    }

    case Anm_6: {
        const nw4r::g3d::ResAnmVis vis =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmVis>(handle, id);

        RegistAnmVis(idx, vis);
        break;
    }

    case Anm_7: {
        const nw4r::g3d::ResAnmVis vis =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmVis>(handle, id);

        RegistAnmVis(idx, vis);
        break;
    }

    default: {
        break;
    }
    }
}

template <>
RPGrpModelAnmG3D::~RPGrpModelAnmImplement() {}

template <>
void RPGrpModelAnmG3D::Init() {
    mppAnmObjChrRes = NULL;
    mppAnmObjMatClrRes = NULL;
    mppAnmObjTexPatRes = NULL;
    mppAnmObjTexSrtRes = NULL;
    mppAnmObjVisRes = NULL;
    mppAnmObjShpRes = NULL;
    unk88 = NULL;
    unk8C = NULL;

    for (int i = 0; i < Anm_Max; i++) {
        unk90[i] = 0;
    }

    mpChrBlendInfo = NULL;
    mpShpBlendInfo = NULL;
}

template <>
void RPGrpModelAnmG3D::SetAnmObj(Anm anm, nw4r::g3d::AnmObj** ppAnmObjs) {
    switch (anm) {
    case Anm_Chr: {
        mppAnmObjChrRes =
            reinterpret_cast<nw4r::g3d::AnmObjChrRes**>(ppAnmObjs);
        break;
    }

    case Anm_Clr: {
        mppAnmObjMatClrRes =
            reinterpret_cast<nw4r::g3d::AnmObjMatClrRes**>(ppAnmObjs);
        break;
    }

    case Anm_TexPat: {
        mppAnmObjTexPatRes =
            reinterpret_cast<nw4r::g3d::AnmObjTexPatRes**>(ppAnmObjs);
        break;
    }

    case Anm_TexSrt: {
        mppAnmObjTexSrtRes =
            reinterpret_cast<nw4r::g3d::AnmObjTexSrtRes**>(ppAnmObjs);
        break;
    }

    case Anm_Vis: {
        mppAnmObjVisRes =
            reinterpret_cast<nw4r::g3d::AnmObjVisRes**>(ppAnmObjs);
        break;
    }

    case Anm_Shp: {
        mppAnmObjShpRes =
            reinterpret_cast<nw4r::g3d::AnmObjShpRes**>(ppAnmObjs);
        break;
    }

    case Anm_6: {
        unk88 = reinterpret_cast<nw4r::g3d::AnmObjVisRes**>(ppAnmObjs);
        break;
    }

    case Anm_7: {
        unk8C = reinterpret_cast<nw4r::g3d::AnmObjVisRes**>(ppAnmObjs);
        break;
    }

    default: {
        break;
    }
    }

    InternalSetAnmObj(anm);
}

template <>
nw4r::g3d::AnmObj* RPGrpModelAnmG3D::InternalGetAnmObj(Anm anm,
                                                       AnmIdx idx) const {
    switch (anm) {
    case Anm_Chr: {
        return mppAnmObjChrRes[idx];
    }

    case Anm_Clr: {
        return mppAnmObjMatClrRes[idx];
    }

    case Anm_TexPat: {
        return mppAnmObjTexPatRes[idx];
        break;
    }

    case Anm_TexSrt: {
        return mppAnmObjTexSrtRes[idx];
        break;
    }

    case Anm_Vis: {
        return mppAnmObjVisRes[idx];
        break;
    }

    case Anm_Shp: {
        return mppAnmObjShpRes[idx];
        break;
    }

    case Anm_6: {
        return unk88[idx];
        break;
    }

    case Anm_7: {
        return unk8C[idx];
        break;
    }

    default: {
        return NULL;
    }
    }
}
