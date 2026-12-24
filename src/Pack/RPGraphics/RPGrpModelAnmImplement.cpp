#include <Pack/RPGraphics.h>

#include <nw4r/g3d.h>

/******************************************************************************
 *
 * RPGrpModelAnmG3D
 *
 ******************************************************************************/

//! NW4R type of each animation type
// clang-format off
template <>
const nw4r::g3d::ScnMdlSimple::AnmObjType RPGrpModelAnmG3D::TO_G3D_TYPE[] = {
    nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_CHR,    // Anm_Chr
    nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_MATCLR, // Anm_Clr
    nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_TEXPAT, // Anm_TexPat
    nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_TEXSRT, // Anm_TexSrt
    nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_VIS,    // Anm_Vis
    nw4r::g3d::ScnMdlSimple::ANMOBJTYPE_SHP,    // Anm_Shp
};
// clang-format on

//! Play policy of each NW4R policy
template <>
const RPGrpModelAnm::AnmPlayPolicy RPGrpModelAnmG3D::FROM_G3D_POLICY[] = {
    AnmPlayPolicy_OneTime, // nw4r::g3d::ANM_POLICY_ONETIME
    AnmPlayPolicy_Loop,    // nw4r::g3d::ANM_POLICY_LOOP
    AnmPlayPolicy_2,       // NW4R has no policy for these three
    AnmPlayPolicy_3,
    AnmPlayPolicy_4,
};

/**
 * @brief Does nothing. The purpose is unknown.
 */
template <>
void RPGrpModelAnmG3D::VF_0x74(UNKTYPE) {}

/**
 * @brief Clears the animation state and the animation lists
 */
template <>
void RPGrpModelAnmG3D::Configure() {
    RPGrpModelAnm::Configure();

    for (int i = 0; i < Anm_Max; i++) {
        unk90[i] = 0;
    }

    mppAnmObjChrRes = NULL;
    mppAnmObjMatClrRes = NULL;
    mppAnmObjTexPatRes = NULL;
    mppAnmObjTexSrtRes = NULL;
    mppAnmObjVisRes = NULL;
    mppAnmObjShpRes = NULL;
    unk88 = NULL;
    unk8C = NULL;

    mpChrBlendInfo = NULL;
    // mpShpBlendInfo is missing here, but the constructor has already cleared
    // it.
#if defined(BUG_FIX)
    mpShpBlendInfo = NULL;
#endif
}

template <>
RPGrpModelAnmG3D::RPGrpModelAnmImplement(RPGrpModel* pModel) {
    mpScnMdlSimple = pModel->GetScnMdlSimple();
    Init();

    for (int i = 0; i < Anm_Max; i++) {
        mpToIndexG3D[i] = NULL;
    }
}

/**
 * @brief Creates the object that combines the animations of a type
 *
 * The blenders are always created, the other objects only for two or more
 * animations. All but the joint blender go to the model right away. The joint
 * blender is not bound before it holds an animation, and the model refuses it
 * until then, so SetBlendAnm hands it over.
 *
 * @param anm Animation type
 */
template <>
void RPGrpModelAnmG3D::InternalSetAnmObj(Anm anm) {
    mpToIndexG3D[anm] = new s8[GetAnmNum(anm)];

    for (int i = 0; i < GetAnmNum(anm); i++) {
        mpToIndexG3D[anm][i] = -1;
    }

    switch (anm) {
    case Anm_Chr: {
        // TODO(kiwi) Why only one? SetBlendWeight could write way out of bounds
        mpChrBlendInfo = new ChrBlendInfo[1];

        mpChrBlendInfo[0].pAnmObj = nw4r::g3d::AnmObjChrBlend::Construct(
            RPGrpModel::GetAllocator(), NULL, mpScnMdlSimple->GetResMdl(),
            BLEND_SLOT_NUM);

        for (int i = 0; i < BLEND_SLOT_NUM; i++) {
            mpChrBlendInfo[0].toAnmIdx[i] = -1;
        }
        break;
    }

    case Anm_Clr: {
        if (GetAnmNum(Anm_Clr) >= 2) {

            mpAnmObjMatClrOverride = nw4r::g3d::AnmObjMatClrOverride::Construct(
                RPGrpModel::GetAllocator(), NULL, mpScnMdlSimple->GetResMdl(),
                GetAnmNum(Anm_Clr));

            mpAnmObjMatClrOverride->Bind(mpScnMdlSimple->GetResMdl());
            mpScnMdlSimple->SetAnmObj(mpAnmObjMatClrOverride);
        } else {
            mpAnmObjMatClrOverride = NULL;
        }
        break;
    }

    case Anm_TexPat: {
        if (GetAnmNum(Anm_TexPat) >= 2) {

            mpAnmObjTexPatOverride = nw4r::g3d::AnmObjTexPatOverride::Construct(
                RPGrpModel::GetAllocator(), NULL, mpScnMdlSimple->GetResMdl(),
                GetAnmNum(Anm_TexPat));

            mpAnmObjTexPatOverride->Bind(mpScnMdlSimple->GetResMdl());
            mpScnMdlSimple->SetAnmObj(mpAnmObjTexPatOverride);
        } else {
            mpAnmObjTexPatOverride = NULL;
        }
        break;
    }

    case Anm_TexSrt: {
        if (GetAnmNum(Anm_TexSrt) >= 2) {

            mpAnmObjTexSrtOverride = nw4r::g3d::AnmObjTexSrtOverride::Construct(
                RPGrpModel::GetAllocator(), NULL, mpScnMdlSimple->GetResMdl(),
                GetAnmNum(Anm_TexSrt));

            mpAnmObjTexSrtOverride->Bind(mpScnMdlSimple->GetResMdl());
            mpScnMdlSimple->SetAnmObj(mpAnmObjTexSrtOverride);
        } else {
            mpAnmObjTexSrtOverride = NULL;
        }
        break;
    }

    case Anm_Vis: {
        if (GetAnmNum(Anm_Vis) >= 2) {

            mpAnmObjVisOR = nw4r::g3d::AnmObjVisOR::Construct(
                RPGrpModel::GetAllocator(), NULL, mpScnMdlSimple->GetResMdl());

            mpAnmObjVisOR->Bind(mpScnMdlSimple->GetResMdl());
            mpScnMdlSimple->SetAnmObj(mpAnmObjVisOR);
        } else {
            mpAnmObjVisOR = NULL;
        }
        break;
    }

    case Anm_Shp: {
        // TODO(kiwi) Why only one? SetBlendWeight could write way out of bounds
        mpShpBlendInfo = new ShpBlendInfo[1];

        mpShpBlendInfo[0].pAnmObj = nw4r::g3d::AnmObjShpBlend::Construct(
            RPGrpModel::GetAllocator(), NULL, mpScnMdlSimple->GetResMdl(),
            BLEND_SLOT_NUM);

        mpShpBlendInfo[0].pAnmObj->Bind(mpScnMdlSimple->GetResMdl());
        mpScnMdlSimple->SetAnmObj(mpShpBlendInfo[0].pAnmObj);

        for (int i = 0; i < BLEND_SLOT_NUM; i++) {
            mpShpBlendInfo[0].toAnmIdx[i] = -1;
        }
        break;
    }

    default: {
        break;
    }
    }
}

/**
 * @brief Registers an animation from its own resource
 *
 * @bug Anm_6 and Anm_7 write to the list of Anm_Vis. Their own lists stay
 * empty, so starting such an animation would crash. The game does not use these
 * types.
 *
 * @param anm Animation type
 * @param idx Index that the animation gets
 * @param handle Handle of an animation resource of the same type
 */
template <>
void RPGrpModelAnmG3D::Regist(Anm anm, AnmIdx idx, RPGrpHandle handle,
                              u32 /* arg3 */) {
    InternalRegist(anm, idx);

    // Look up the resource, create its animation object and bind it to the
    // model
    switch (anm) {
    case Anm_Chr: {
        const nw4r::g3d::ResAnmChr chr =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmChr>(handle);

        RegistAnmChr(idx, chr);
        break;
    }

    case Anm_Clr: {
        const nw4r::g3d::ResAnmClr clr =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmClr>(handle);

        RegistAnmClr(idx, clr);
        break;
    }

    case Anm_TexPat: {
        const nw4r::g3d::ResAnmTexPat pat =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmTexPat>(handle);

        RegistAnmTexPat(idx, pat);
        break;
    }

    case Anm_TexSrt: {
        const nw4r::g3d::ResAnmTexSrt srt =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmTexSrt>(handle);

        RegistAnmTexSrt(idx, srt);
        break;
    }

    case Anm_Vis: {
        const nw4r::g3d::ResAnmVis vis =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmVis>(handle);

        RegistAnmVis(idx, vis);
        break;
    }

    case Anm_Shp: {
        const nw4r::g3d::ResAnmShp shp =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmShp>(handle);

        RegistAnmShp(idx, shp);
        break;
    }

    case Anm_6: {
        const nw4r::g3d::ResAnmVis vis =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmVis>(handle);

        RegistAnmVis(idx, vis);
        break;
    }

    case Anm_7: {
        const nw4r::g3d::ResAnmVis vis =
            RPGrpModelResManager::GetCurrent()
                ->GetData<RPGrpModelResManager::Type_ResAnmVis>(handle);

        RegistAnmVis(idx, vis);
        break;
    }

    default: {
        break;
    }
    }
}

/**
 * @brief Makes an animation the current one of its type, and attaches it to the
 * NW4R model
 *
 * Other material, texture or visibility animations of the type go on playing.
 * The base class puts a joint or shape animation into the blender.
 *
 * @param anm Animation type
 * @param idx Animation index
 * @param frame First frame
 * @return Always true
 */
template <>
bool RPGrpModelAnmG3D::Start(Anm anm, AnmIdx idx, f32 frame) {
    if (anm != Anm_Chr && anm != Anm_Shp) {
        mpAnmFlags[anm][idx] |= AnmFlag_PlayingG3D;

        if (GetAnmNum(anm) >= 2) {
            // Attach all playing animations again, in the order of their index
            //
            // @bug The slots all go to the entry of idx, and not to the entry
            // of i. The entry ends up with the slot of the last playing
            // animation, and the other entries can be out of date. Cancel then
            // detaches the wrong animation, for example when 1 was started
            // before 0. The game does not run into this: it only cancels an
            // animation that plays alone or has the highest index.
            switch (anm) {
            case Anm_Clr: {
                u8 g3dIdx = 0;
                mpAnmObjMatClrOverride->DetachAll();

                for (int i = 0; i < GetAnmNum(Anm_Clr); i++) {
                    if (!IsPlayingG3D(Anm_Clr, i)) {
                        continue;
                    }

                    mpAnmObjMatClrOverride->Attach(g3dIdx,
                                                   mppAnmObjMatClrRes[i]);
                    mpToIndexG3D[Anm_Clr][idx] = g3dIdx++;
                }
                break;
            }

            case Anm_TexPat: {
                u8 g3dIdx = 0;
                mpAnmObjTexPatOverride->DetachAll();

                for (int i = 0; i < GetAnmNum(Anm_TexPat); i++) {
                    if (!IsPlayingG3D(Anm_TexPat, i)) {
                        continue;
                    }

                    mpAnmObjTexPatOverride->Attach(g3dIdx,
                                                   mppAnmObjTexPatRes[i]);
                    mpToIndexG3D[Anm_TexPat][idx] = g3dIdx++;
                }
                break;
            }

            case Anm_TexSrt: {
                u8 g3dIdx = 0;
                mpAnmObjTexSrtOverride->DetachAll();

                for (int i = 0; i < GetAnmNum(Anm_TexSrt); i++) {
                    if (!IsPlayingG3D(Anm_TexSrt, i)) {
                        continue;
                    }

                    mpAnmObjTexSrtOverride->Attach(g3dIdx,
                                                   mppAnmObjTexSrtRes[i]);
                    mpToIndexG3D[Anm_TexSrt][idx] = g3dIdx++;
                }
                break;
            }

            case Anm_Vis: {
                u8 g3dIdx = 0;
                mpAnmObjVisOR->DetachAll();

                for (int i = 0; i < GetAnmNum(Anm_Vis); i++) {
                    if (!IsPlayingG3D(Anm_Vis, i)) {
                        continue;
                    }

                    mpAnmObjVisOR->Attach(g3dIdx, mppAnmObjVisRes[i]);
                    mpToIndexG3D[Anm_Vis][idx] = g3dIdx++;
                }
                break;
            }

            default: {
                break;
            }
            }

        } else if (anm != Anm_Chr && anm != Anm_Shp) {
            // It is the only animation of the type, so the model takes it
            // directly
            nw4r::g3d::AnmObj* pAnmObj = InternalGetAnmObj(anm, idx);

            if (pAnmObj != mpScnMdlSimple->GetAnmObj(TO_G3D_TYPE[anm])) {
                mpScnMdlSimple->RemoveAnmObj(TO_G3D_TYPE[anm]);
                mpScnMdlSimple->SetAnmObj(pAnmObj);
            }
        }
    }

    return RPGrpModelAnm::Start(anm, idx, frame);
}

/**
 * @brief Stops an animation and detaches it from the NW4R model
 *
 * @param anm Animation type
 * @param idx Animation index
 * @return Whether the animation was playing
 */
template <>
bool RPGrpModelAnmG3D::Cancel(Anm anm, AnmIdx idx) {
    bool success = RPGrpModelAnm::Cancel(anm, idx);

    if (!success) {
        return false;
    }

    if (anm == Anm_Chr || anm == Anm_Shp) {
        s8 blendIdx = GetBlendIndex(anm, idx, 0);

        if (blendIdx != -1) {
            RemoveBlendAnm(anm, blendIdx, 0);
        }

    } else if (IsPlayingG3D(anm, idx)) {
        mpAnmFlags[anm][idx] &= ~AnmFlag_PlayingG3D;

        if (GetAnmNum(anm) >= 2) {
            switch (anm) {
            case Anm_Clr: {
                mpAnmObjMatClrOverride->Detach(mpToIndexG3D[Anm_Clr][idx]);
                break;
            }

            case Anm_TexPat: {
                mpAnmObjTexPatOverride->Detach(mpToIndexG3D[Anm_TexPat][idx]);
                break;
            }

            case Anm_TexSrt: {
                mpAnmObjTexSrtOverride->Detach(mpToIndexG3D[Anm_TexSrt][idx]);
                break;
            }

            case Anm_Vis: {
                mpAnmObjVisOR->Detach(mpToIndexG3D[Anm_Vis][idx]);
                break;
            }

            default: {
                break;
            }
            }

            mpToIndexG3D[anm][idx] = -1;

        } else {
            // The result of RemoveAnmObj is not used. success stays true,
            // because the animation was playing.
#if defined(BUG_FIX)
            success = mpScnMdlSimple->RemoveAnmObj(TO_G3D_TYPE[anm]) != NULL;
#else
            mpScnMdlSimple->RemoveAnmObj(TO_G3D_TYPE[anm]);
            success = success != 0;
#endif
        }

    } else {
        success = false;
    }

    return success;
}

/**
 * @brief Puts an animation into a slot of the blender. The weight of the slot
 * stays as it is.
 *
 * @param anm Animation type (Anm_Chr or Anm_Shp)
 * @param slot Slot of the blender
 * @param idx Animation index
 * @return Animation that was in the slot (-1 if none)
 */
template <>
s16 RPGrpModelAnmG3D::SetBlendAnm(Anm anm, u8 slot, AnmIdx idx) {
    s16 prevIdx = RPGrpModelAnm::SetBlendAnm(anm, slot, idx);

    if (prevIdx != idx) {
        switch (anm) {
        case Anm_Chr: {
            mpChrBlendInfo[0].pAnmObj->Attach(slot, mppAnmObjChrRes[idx]);
            mpChrBlendInfo[0].toAnmIdx[slot] = idx;

            // The model takes the blender only once it holds an animation
            if (IsEnableChrAnm() &&
                mpChrBlendInfo[0].pAnmObj->GetParent() == NULL) {

                mpScnMdlSimple->SetAnmObj(mpChrBlendInfo[0].pAnmObj);
            }
            break;
        }

        case Anm_Shp: {
            mpShpBlendInfo[0].pAnmObj->Attach(slot, mppAnmObjShpRes[idx]);
            mpShpBlendInfo[0].toAnmIdx[slot] = idx;
            break;
        }

        default: {
            break;
        }
        }
    }

    return prevIdx;
}

/**
 * @brief Sets how much the animation in a slot counts. The blender divides by
 * the sum of the weights of the slots in use.
 *
 * @param anm Animation type (Anm_Chr or Anm_Shp)
 * @param slot Slot of the blender
 * @param weight Weight, where 0 leaves the animation out
 * @param blender Index of the blender, has to be 0
 */
template <>
void RPGrpModelAnmG3D::SetBlendWeight(Anm anm, u8 slot, f32 weight,
                                      u8 blender) {
    switch (anm) {
    case Anm_Chr: {
        mpChrBlendInfo[blender].pAnmObj->SetWeight(slot, weight);
        break;
    }

    case Anm_Shp: {
        mpShpBlendInfo[blender].pAnmObj->SetWeight(slot, weight);
        break;
    }

    default: {
        break;
    }
    }
}

/**
 * @brief Empties a slot of the blender
 *
 * @param anm Animation type (Anm_Chr or Anm_Shp)
 * @param slot Slot of the blender
 * @param blender Index of the blender, has to be 0
 * @return Animation that was in the slot (-1 if none)
 */
template <>
s16 RPGrpModelAnmG3D::RemoveBlendAnm(Anm anm, u8 slot, u8 blender) {
    s16 idx = GetBlendAnm(anm, slot, blender);

    if (idx != -1) {
        mpAnmFlags[anm][static_cast<AnmIdx>(idx)] &= ~AnmFlag_PlayingG3D;

        switch (anm) {
        case Anm_Chr: {
            mpChrBlendInfo[blender].pAnmObj->Detach(slot);
            mpChrBlendInfo[blender].toAnmIdx[slot] = -1;
            break;
        }

        case Anm_Shp: {
            mpShpBlendInfo[blender].pAnmObj->Detach(slot);
            mpShpBlendInfo[blender].toAnmIdx[slot] = -1;
            break;
        }

        default: {
            break;
        }
        }
    }

    return idx;
}

/**
 * @brief Gets the animation in a slot of the blender
 *
 * @param anm Animation type
 * @param slot Slot of the blender
 * @param blender Index of the blender, has to be 0
 * @return Animation index (-1 if the slot is empty or the type has no blender)
 */
template <>
s16 RPGrpModelAnmG3D::GetBlendAnm(Anm anm, u8 slot, u8 blender) {
    switch (anm) {
    case Anm_Chr: {
        return mpChrBlendInfo[blender].toAnmIdx[slot];
    }

    case Anm_Shp: {
        return mpShpBlendInfo[blender].toAnmIdx[slot];
    }

    default: {
        return -1;
    }
    }
}

/**
 * @brief Gets the weight of a slot of the blender
 *
 * @param anm Animation type
 * @param slot Slot of the blender
 * @param blender Index of the blender, has to be 0
 * @return Weight (0 if the type has no blender)
 */
template <>
f32 RPGrpModelAnmG3D::GetBlendWeight(Anm anm, u8 slot, u8 blender) {
    switch (anm) {
    case Anm_Chr: {
        return mpChrBlendInfo[blender].pAnmObj->GetWeight(slot);
    }

    case Anm_Shp: {
        return mpShpBlendInfo[blender].pAnmObj->GetWeight(slot);
    }

    default: {
        return 0.0f;
    }
    }
}

//! NW4R option of each bind type
// clang-format off
static const nw4r::g3d::AnmObjChr::BindOption
    TO_BIND_OPTION[RPGrpModelAnm::BindType_Max] = {
    nw4r::g3d::AnmObjChr::BIND_ONE,     // BindType_One
    nw4r::g3d::AnmObjChr::BIND_PARTIAL, // BindType_Partial
};
// clang-format on

template <>
void RPGrpModelAnmG3D::ReBindChrAnmNode(u16 idx, u16 nodeIdx,
                                        BindType type) {
    mppAnmObjChrRes[idx]->Release();
    mppAnmObjChrRes[idx]->Bind(mpScnMdlSimple->GetResMdl(), nodeIdx,
                               TO_BIND_OPTION[type]);
}

template <>
void RPGrpModelAnmG3D::ReleaseChrAnmNode(u16 idx, u16 nodeIdx,
                                         BindType type) {
    mppAnmObjChrRes[idx]->Release(mpScnMdlSimple->GetResMdl(), nodeIdx,
                                  TO_BIND_OPTION[type]);
}

/**
 * @brief Advances the blend from the previous joint animation
 *
 * StartBlend put the new animation into slot 0, and the previous one into slot
 * 1. The blend runs at the speed of the new animation.
 *
 * @bug When the new animation is cancelled during the blend, slot 0 is empty.
 * The index -1 then reads far outside the animation list. The game does not run
 * into this: it never cancels an animation of a model that uses StartBlend.
 */
template <>
void RPGrpModelAnmG3D::UpdateFrame() {
    for (int i = 0; i < Anm_Max; i++) {
        // Only joint animations have a blend
        if (i == Anm_Chr && IsBlending(Anm_Chr) && IsEnableChrAnm()) {
            s16 idx = GetBlendAnm(Anm_Chr, 0, 0);
            f32 rate = GetUpdateRate(Anm_Chr, idx);

            // From here on, rate holds the frames that are left
            rate = mBlendFrameRemain - nw4r::math::FAbs(rate);
            mBlendFrameRemain = rate;

            if (rate <= 0.0f) {
                mBlendFrameMax = 0.0f;
                mBlendFrameRemain = 0.0f;

                SetBlendWeight(Anm_Chr, 0, 1.0f, 0);
                RemoveBlendAnm(Anm_Chr, 1, 0);
            } else {
                f32 weight = rate / mBlendFrameMax;
                SetBlendWeight(Anm_Chr, 0, 1.0f - weight, 0);
                SetBlendWeight(Anm_Chr, 1, weight, 0);
            }
        }
    }
}

template <>
void RPGrpModelAnmG3D::InternalCalc() {}

/**
 * @brief Sets whether joint rotations are blended as quaternions
 *
 * CreateBuffer has to be called for Anm_Chr before.
 */
template <>
void RPGrpModelAnmG3D::SetEnableQuaternionBlend(bool enable) {
    RPGrpModelAnm::SetEnableQuaternionBlend(enable);

    mpChrBlendInfo[0].pAnmObj->SetAnmFlag(
        nw4r::g3d::AnmObj::FLAG_USE_QUATERNION_ROTATION_BLEND,
        IsEnableQuaternionBlend());
}

/**
 * @brief Sets whether the joint animations move the model. Without them, the
 * joints stand as in the model resource.
 *
 * CreateBuffer has to be called for Anm_Chr before.
 */
template <>
void RPGrpModelAnmG3D::SetEnableChrAnm(bool enable) {
    RPGrpModelAnm::SetEnableChrAnm(enable);

    if (IsEnableChrAnm()) {
        if (mpChrBlendInfo[0].pAnmObj->GetParent() == NULL &&
            mpChrBlendInfo[0].pAnmObj->TestAnmFlag(
                nw4r::g3d::AnmObj::FLAG_ANM_BOUND)) {

            mpScnMdlSimple->SetAnmObj(mpChrBlendInfo[0].pAnmObj);
        }
    } else if (mpChrBlendInfo[0].pAnmObj->GetParent() != NULL) {
        mpScnMdlSimple->RemoveAnmObj(mpChrBlendInfo[0].pAnmObj);
    }
}

/**
 * @brief Does nothing. The purpose is unknown.
 */
template <>
void RPGrpModelAnmG3D::VF_0x70(UNKTYPE) {}

/**
 * @brief Always returns 0. The purpose is unknown.
 */
template <>
f32 RPGrpModelAnmG3D::VF_0x44(UNKTYPE) {
    return 0.0f;
}

/**
 * @brief Always returns 0. The purpose is unknown.
 */
template <>
f32 RPGrpModelAnmG3D::VF_0x48(UNKTYPE) {
    return 0.0f;
}

/**
 * @brief Gets the length of an animation (in frames)
 */
template <>
int RPGrpModelAnmG3D::GetNumFrame(Anm anm, AnmIdx idx) const {
    switch (anm) {
    case Anm_Chr: {
        return mppAnmObjChrRes[idx]->GetResAnm().GetNumFrame();
    }

    case Anm_Clr: {
        return mppAnmObjMatClrRes[idx]->GetResAnm().GetNumFrame();
    }

    case Anm_TexPat: {
        return mppAnmObjTexPatRes[idx]->GetResAnm().GetNumFrame();
    }

    case Anm_TexSrt: {
        return mppAnmObjTexSrtRes[idx]->GetResAnm().GetNumFrame();
    }

    case Anm_Vis: {
        return mppAnmObjVisRes[idx]->GetResAnm().GetNumFrame();
    }

    case Anm_Shp: {
        return mppAnmObjShpRes[idx]->GetResAnm().GetNumFrame();
    }

    case Anm_6: {
        return unk88[idx]->GetResAnm().GetNumFrame();
    }

    case Anm_7: {
        return unk8C[idx]->GetResAnm().GetNumFrame();
    }

    default: {
        return 0;
    }
    }
}

/**
 * @brief Gets what an animation does after its last frame
 */
template <>
RPGrpModelAnmG3D::AnmPlayPolicy
RPGrpModelAnmG3D::GetAnmPlayPolicy(Anm anm, AnmIdx idx) const {
    nw4r::g3d::AnmPolicy policy;

    switch (anm) {
    case Anm_Chr: {
        policy = mppAnmObjChrRes[idx]->GetResAnm().GetAnmPolicy();
        break;
    }

    case Anm_Clr: {
        policy = mppAnmObjMatClrRes[idx]->GetResAnm().GetAnmPolicy();
        break;
    }

    case Anm_TexPat: {
        policy = mppAnmObjTexPatRes[idx]->GetResAnm().GetAnmPolicy();
        break;
    }

    case Anm_TexSrt: {
        policy = mppAnmObjTexSrtRes[idx]->GetResAnm().GetAnmPolicy();
        break;
    }

    case Anm_Vis: {
        policy = mppAnmObjVisRes[idx]->GetResAnm().GetAnmPolicy();
        break;
    }

    case Anm_Shp: {
        policy = mppAnmObjShpRes[idx]->GetResAnm().GetAnmPolicy();
        break;
    }

    case Anm_6: {
        policy = unk88[idx]->GetResAnm().GetAnmPolicy();
        break;
    }

    case Anm_7: {
        policy = unk8C[idx]->GetResAnm().GetAnmPolicy();
        break;
    }

    default: {
        // Not reached, because all types are handled above. The policy would
        // have no value here.
#if defined(BUG_FIX)
        policy = nw4r::g3d::ANM_POLICY_ONETIME;
#endif
        break;
    }
    }

    return FROM_G3D_POLICY[policy];
}

template <>
void RPGrpModelAnmG3D::SetFrame(Anm anm, AnmIdx idx, f32 frame) {
    GetAnmObj(anm, idx)->SetFrame(frame);
}

template <>
f32 RPGrpModelAnmG3D::GetFrame(Anm anm, AnmIdx idx) const {
    return GetAnmObj(anm, idx)->GetFrame();
}

template <>
void RPGrpModelAnmG3D::SetUpdateRate(Anm anm, AnmIdx idx, f32 rate) {
    GetAnmObj(anm, idx)->SetUpdateRate(rate);
}

template <>
nw4r::g3d::AnmObj* RPGrpModelAnmG3D::GetAnmObj(Anm anm, AnmIdx idx) const {
    return InternalGetAnmObj(anm, idx);
}

template <>
f32 RPGrpModelAnmG3D::GetUpdateRate(Anm anm, AnmIdx idx) const {
    return GetAnmObj(anm, idx)->GetUpdateRate();
}
