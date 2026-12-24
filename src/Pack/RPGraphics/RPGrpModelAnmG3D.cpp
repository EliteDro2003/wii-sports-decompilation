#include <Pack/RPGraphics/RPGrpModelAnmImplement.h>

// The rest of RPGrpModelAnmG3D is in RPGrpModelAnmImplement.cpp. The name of
// this file is a guess.
// MATCH: The two files have to be separate. The vtable of the class lies
// between the jump tables of both, and MWCC puts it after all jump tables of a
// file.

/**
 * @brief Registers an animation from a resource file, by its name
 *
 * @bug Anm_6 and Anm_7 write to the list of Anm_Vis. Their own lists stay
 * empty, so starting such an animation would crash. The game does not use these
 * types.
 *
 * @param anm Animation type
 * @param idx Index that the animation gets
 * @param handle Handle of a Type_ResFile resource
 * @param pName Name of the animation in the file
 */
template <>
void RPGrpModelAnmG3D::RegistFromResFile(Anm anm, AnmIdx idx,
                                         RPGrpHandle handle,
                                         const char* pName, u32 /* arg4 */) {
    InternalRegist(anm, idx);

    // Look up the resource, create its animation object and bind it to the
    // model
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

/**
 * @brief Registers an animation from a resource file, by its index
 *
 * @bug Anm_6 and Anm_7 write to the list of Anm_Vis. Their own lists stay
 * empty, so starting such an animation would crash. The game does not use these
 * types.
 *
 * @param anm Animation type
 * @param idx Index that the animation gets
 * @param handle Handle of a Type_ResFile resource
 * @param id Index of the animation among those of its type in the file
 */
template <>
void RPGrpModelAnmG3D::RegistFromResFile(Anm anm, AnmIdx idx,
                                         RPGrpHandle handle, u32 id) {
    InternalRegist(anm, idx);

    // Look up the resource, create its animation object and bind it to the
    // model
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

/**
 * @brief Clears the animation lists (for the constructor)
 */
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

/**
 * @brief Takes over the list for the animations of a type
 *
 * @param anm Animation type
 * @param ppAnmObjs List of animation objects, still empty
 */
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

/**
 * @brief Gets an animation object
 *
 * @param anm Animation type
 * @param idx Animation index
 */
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
