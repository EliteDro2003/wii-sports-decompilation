#include <Pack/RPGraphics.h>

#include <egg/math.h>

#include <revolution/GX.h>

EGG::Allocator* RPGrpModel::spAllocator = NULL;

RPGrpModel* RPGrpModel::spEntryHead = NULL;
RPGrpModel* RPGrpModel::spEntryTail = NULL;
RPGrpModel* RPGrpModel::spGenList = NULL;

RPGrpModel* RPGrpModel::spCalcModel = NULL;
nw4r::math::MTX34* RPGrpModel::spCalcWorldMtxArray = NULL;
nw4r::math::MTX34* RPGrpModel::spCalcViewMtxArray = NULL;

const nw4r::math::_VEC3 RPGrpModel::GEOMETRY_MAGNIFY[/* ??? */] = {
    {-1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f, 0.0f},
};

#ifdef VERSION_RSPE01_01
/**
 * @brief Creates a model from a model resource
 *
 * @param handle Handle of a Type_ResMdl resource. Other types crash here.
 * @param viewNum Number of views (cameras) that the model is drawn in
 * @param typeOption TypeOption flags
 * @param bufferOption Parts of the resource that the model gets its own copy
 * of (nw4r::g3d::ScnMdl::BUFFER_*)
 */
RPGrpModel* RPGrpModel::Construct(RPGrpHandle handle, u8 viewNum,
                                  u32 typeOption, u32 bufferOption) {
    RPGrpModel* p = NULL;

    switch (RPGrpModelResManager::GetCurrent()->GetType(handle)) {

    case RPGrpModelResManager::Type_ResMdl: {
        p = new RPGrpModelG3D(handle, viewNum, typeOption, bufferOption);
        break;
    }

    case RPGrpModelResManager::Type_Mdl:
    default: {
        break;
    }
    }

    p->Configure();
    p->CreateAnm();
    return p;
}

/**
 * @brief Creates a model from a resource file that holds several models
 *
 * @param handle Handle of a Type_ResFile resource
 * @param idx Index of the model in the file
 * @param viewNum Number of views (cameras) that the model is drawn in
 * @param typeOption TypeOption flags
 * @param bufferOption Parts of the resource that the model gets its own copy
 * of (nw4r::g3d::ScnMdl::BUFFER_*)
 */
RPGrpModel* RPGrpModel::Construct(RPGrpHandle handle, int idx, u8 viewNum,
                                  u32 typeOption, u32 bufferOption) {
    RPGrpModel* p =
        new RPGrpModelG3D(handle, idx, viewNum, typeOption, bufferOption);

    p->Configure();
    p->CreateAnm();
    return p;
}

/**
 * @brief Creates a model from a resource file that holds several models
 *
 * @param handle Handle of a Type_ResFile resource
 * @param pName Name of the model in the file
 * @param viewNum Number of views (cameras) that the model is drawn in
 * @param typeOption TypeOption flags
 * @param bufferOption Parts of the resource that the model gets its own copy
 * of (nw4r::g3d::ScnMdl::BUFFER_*)
 */
RPGrpModel* RPGrpModel::Construct(RPGrpHandle handle, const char* pName,
                                  u8 viewNum, u32 typeOption,
                                  u32 bufferOption) {
    RPGrpModel* p =
        new RPGrpModelG3D(handle, pName, viewNum, typeOption, bufferOption);

    p->Configure();
    p->CreateAnm();
    return p;
}
#endif

RPGrpModel::RPGrpModel(u8 viewNum)
#if defined(VERSION_RSPE01_00)
    : unk0(0),
      unk1(0),
      mFlags(1),
      unk4(0),
      mOptionFlags(0),
      mpEntryNext(NULL),
      mpGenNext(NULL),
      mBaseScale(1.0f, 1.0f, 1.0f),
      mpModelAnm(NULL),
      mppMaterials(NULL),
      mpBoundingInfo(NULL),
      mpRecord(NULL),
      mReverseCulling(FALSE),
      mpCallback(NULL),
      mDrawGroup(8),
      mDrawScene(8),
      mViewNum(viewNum),
      unk6C(NULL) {

    mpGenNext = spGenList;
    spGenList = this;
    nw4r::math::MTX34Identity(&mtx14);
    //! @bug only in rev 0: mBaseScale was already initialized
    mBaseScale.x = mBaseScale.y = mBaseScale.z = 1.0f;
}

#elif defined(VERSION_RSPE01_01)
    : mViewNum(viewNum),
      mDrawScene(0),
      mDrawGroup(0),
      mPriorityOpa(8),
      mPriorityXlu(8),
      mFlags(EFlag_Visible),
      unkA(0),
      mOptionFlags(0),
      unk10(0),
      mpEntryNext(NULL),
      mpGenNext(NULL),
      mpCallback(NULL),
      mBaseScale(1.0f, 1.0f, 1.0f),
      mpModelAnm(NULL),
      mppMaterials(NULL),
      mpBoundingInfo(NULL),
      mpRecord(NULL),
      mReverseCulling(false),
      mpModelEx(NULL) {

    mpGenNext = spGenList;
    spGenList = this;
}
#endif

RPGrpModel::~RPGrpModel() {}

/**
 * @brief Creates the settings of all materials
 */
void RPGrpModel::Configure() {
    if (GetMaterialNum() <= 0) {
        return;
    }

    mppMaterials = new RPGrpModelMaterial*[GetMaterialNum()];

    for (int i = 0; i < GetMaterialNum(); i++) {
        mppMaterials[i] = NULL;
        CreateMaterial(i);
    }
}

/**
 * @brief Sets the callback for the matrices of this model
 *
 * @return Previous callback
 */
IRPGrpModelCallback* RPGrpModel::SetCallback(IRPGrpModelCallback* pCallback) {
    IRPGrpModelCallback* pOldCallback = mpCallback;
    mpCallback = pCallback;
    return pOldCallback;
}

void RPGrpModel::CreateMaterial(u16 idx) {
    mppMaterials[idx] = new RPGrpModelMaterial(this, idx);
}

/**
 * @brief Creates the bounds of this model
 *
 * @param flags BoundOption flags
 */
void RPGrpModel::CreateBoundingInfo(u32 flags) {
    u32 boundFlags = 0;

    if (flags & BoundOption_Sphere) {
        boundFlags |= RPGrpModelBoundingInfo::cBoundFlag_Sphere;
    }

    if (flags & BoundOption_SphereSet) {
        boundFlags |= RPGrpModelBoundingInfo::cBoundFlag_Sphere |
                      RPGrpModelBoundingInfo::cBoundFlag_SphereSet;
    }

    if (flags & BoundOption_AABB) {
        boundFlags |= RPGrpModelBoundingInfo::cBoundFlag_AABB;
    }

    if (flags & BoundOption_AABBSet) {
        boundFlags |= RPGrpModelBoundingInfo::cBoundFlag_AABB |
                      RPGrpModelBoundingInfo::cBoundFlag_AABBSet;
    }

    // Take the callback off while the constructor measures the model
    IRPGrpModelCallback* pCallback = SetCallback(NULL);
    mpBoundingInfo = new RPGrpModelBoundingInfo(boundFlags, this);
    SetCallback(pCallback);
}

/**
 * @brief Creates the recorder for the movement of this model
 *
 * @param frames Number of frames to record
 */
void RPGrpModel::CreateRecord(u16 frames) {
    mpRecord = new RPGrpModelRecord(frames, this);
    mpRecord->Clear();
    mFlags |= EFlag_HasRecord;
}

/**
 * @brief Advances the animations by one frame
 */
void RPGrpModel::UpdateFrame() {
    if (mpModelAnm != NULL) {
        mpModelAnm->UpdateFrame();
    }

#if defined(VERSION_RSPE01_01)
    nw4r::g3d::ScnObj* pScnObj = GetScnObj();
    if (pScnObj != NULL) {
        pScnObj->G3dProc(nw4r::g3d::G3dObj::G3DPROC_UPDATEFRAME, 0, NULL);
    }
#endif
}

/**
 * @brief Calculates the animations, the matrices and the bounds of this model
 */
void RPGrpModel::Calc() {
    spCalcModel = this;

    if (mpModelAnm != NULL) {
        mpModelAnm->Calc();
    }

    InternalCalc();

    if (mpBoundingInfo != NULL) {
        mpBoundingInfo->calc();
    }

    spCalcModel = NULL;
}

/**
 * @brief Adds this model to the list of models to draw in this frame
 */
void RPGrpModel::Entry() {
    if (spEntryTail != NULL) {
        spEntryTail->mpEntryNext = this;
    } else {
        spEntryHead = this;
    }

    spEntryTail = this;
    mFlags |= EFlag_Entered;
}

/**
 * @brief Writes modified material settings back to the resource
 */
//! TODO(texline) vtable is different in rev 0
//! (offset should be 0x4c there, but is 0x5c)
void RPGrpModel::CalcMaterial() {
    for (int i = 0; i < GetMaterialNum(); i++) {
        mppMaterials[i]->Calc();
    }
}

#if defined(VERSION_RSPE01_01)
u16 RPGrpModel::GetMaterialNum() const {
    return mpModelEx->getNumMaterial();
}
#endif

/**
 * @brief Mirrors the model along its X axis, or undoes that
 *
 * InternalCalc does the mirroring. It turns the polygons inside out, so the
 * materials have to cull the other side.
 *
 * @param reverse Whether to mirror the model
 */
void RPGrpModel::SetReverseCulling(bool reverse) {
    if (reverse == mReverseCulling) {
        return;
    }

    if (!mReverseCulling || !reverse) {
        for (u16 i = 0; i < GetMaterialNum(); i++) {
            if (mppMaterials[i]->GetCullMode() == GX_CULL_BACK) {
                mppMaterials[i]->SetCullMode(GX_CULL_FRONT);
            } else if (mppMaterials[i]->GetCullMode() == GX_CULL_FRONT) {
                mppMaterials[i]->SetCullMode(GX_CULL_BACK);
            }

            mppMaterials[i]->SetSyncFlags(
                RPGrpModelMaterial::ESyncFlag_ResGenMode);
        }
    }

    mReverseCulling = reverse;
}

#if defined(VERSION_RSPE01_01)
/**
 * @brief Replaces a texture in all materials that use it
 *
 * @param pName Name of the texture to replace
 * @param rTexture New texture
 * @param keepFilterWrap Whether to keep the old filter and wrap modes
 * @return 0xFFFF for a model that has materials, also when no texture has the
 * name. EGG limits its count to the length of a result list, which is 0 here.
 */
u16 RPGrpModel::ReplaceTexture(const char* pName, const RPGrpTexture& rTexture,
                               bool keepFilterWrap) {

    GXTexObj texObj = rTexture.GetTexObj();
    return mpModelEx->replaceTexture(pName, texObj, keepFilterWrap, NULL, 0,
                                     true);
}
#endif

/**
 * @brief Takes this model out of the list of active models. Needed when its
 * memory is freed while the list stays in use.
 */
void RPGrpModel::RemoveGenList() {
    RPGrpModel* pIt = spGenList;
    RPGrpModel* pPrev = NULL;

    for (; pIt != NULL; pPrev = pIt, pIt = pIt->mpGenNext) {
        if (pIt != this) {
            continue;
        }

        if (pPrev != NULL) {
            pPrev->mpGenNext = mpGenNext;
            break;
        }

        spGenList = mpGenNext;
    }
}
