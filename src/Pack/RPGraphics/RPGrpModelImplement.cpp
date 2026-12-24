#include <Pack/RPGraphics.h>

#include <nw4r/g3d.h>

/**
 * @brief Creates the NW4R model
 *
 * @param mdl Model resource
 * @param viewNum Number of views (cameras) that the model is drawn in
 * @param typeOption TypeOption flags
 * @param bufferOption Parts of the resource that the model gets its own copy
 * of (nw4r::g3d::ScnMdl::BUFFER_*)
 * @return A ScnMdlSimple, or a ScnMdl when one of the options asks for it
 */
inline nw4r::g3d::ScnObj*
RPGrpModelG3D::CreateScnObj(nw4r::g3d::ResMdl mdl, u8 viewNum, u32 typeOption,
                            u32 bufferOption) {
    nw4r::g3d::ScnObj* pScnObj;
    u32 size;

    if (bufferOption == 0 && !(typeOption & TypeOption_NoSimple)) {
        pScnObj =
            nw4r::g3d::ScnMdlSimple::Construct(spAllocator, &size, mdl,
                                               viewNum);
    } else {
        pScnObj = nw4r::g3d::ScnMdl::Construct(spAllocator, &size, mdl,
                                               bufferOption, viewNum);
    }

    return pScnObj;
}

/**
 * @brief Creates a model from a model resource (see RPGrpModel::Construct)
 */
RPGrpModelG3D::RPGrpModelG3D(RPGrpHandle handle, u8 viewNum, u32 typeOption,
                             u32 bufferOption)
    : RPGrpModel(viewNum) {
    const nw4r::g3d::ResMdl mdl =
        RPGrpModelResManager::GetCurrent()
            ->GetData<RPGrpModelResManager::Type_ResMdl>(handle);
    nw4r::g3d::ScnObj* pScnObj =
        CreateScnObj(mdl, viewNum, typeOption, bufferOption);

#if defined(VERSION_RSPE01_01)
    mpModelEx = new EGG::ModelEx(pScnObj);
#endif
}

/**
 * @brief Creates a model from a resource file, by its index (see
 * RPGrpModel::Construct)
 */
RPGrpModelG3D::RPGrpModelG3D(RPGrpHandle handle, int idx, u8 viewNum,
                             u32 typeOption, u32 bufferOption)
    : RPGrpModel(viewNum) {
    const nw4r::g3d::ResFile file =
        RPGrpModelResManager::GetCurrent()
            ->GetData<RPGrpModelResManager::Type_ResFile>(handle);

    const nw4r::g3d::ResMdl mdl = file.GetResMdl(idx);

    nw4r::g3d::ScnObj* pScnObj =
        CreateScnObj(mdl, viewNum, typeOption, bufferOption);

#if defined(VERSION_RSPE01_01)
    mpModelEx = new EGG::ModelEx(pScnObj);
#endif
}

/**
 * @brief Creates a model from a resource file, by its name (see
 * RPGrpModel::Construct)
 */
RPGrpModelG3D::RPGrpModelG3D(RPGrpHandle handle, const char* pName, u8 viewNum,
                             u32 typeOption, u32 bufferOption)
    : RPGrpModel(viewNum) {
    const nw4r::g3d::ResFile file =
        RPGrpModelResManager::GetCurrent()
            ->GetData<RPGrpModelResManager::Type_ResFile>(handle);

    const nw4r::g3d::ResMdl mdl = file.GetResMdl(pName);

    nw4r::g3d::ScnObj* pScnObj =
        CreateScnObj(mdl, viewNum, typeOption, bufferOption);

#if defined(VERSION_RSPE01_01)
    mpModelEx = new EGG::ModelEx(pScnObj);
#endif
}

#ifdef VERSION_RSPE01_01
/**
 * @brief Creates the materials, registers the callbacks and calculates the
 * matrices for the first time
 */
void RPGrpModelG3D::Configure() {
    RPGrpModel::Configure();

    GetScnMdlSimple()->SetScnObjCallback(this);
    GetScnMdlSimple()->SetScnMdlCallback(this);

    GetScnMdlSimple()->EnableScnObjCallbackTiming(
        nw4r::g3d::ScnObj::CALLBACK_TIMING_A);

    GetScnMdlSimple()->EnableScnObjCallbackExecOp(
        nw4r::g3d::ScnObj::EXECOP_CALC_MAT);

    InternalCalc();
}

void RPGrpModelG3D::CreateAnm() {
    mpModelAnm = RPGrpModelAnmG3D::Construct(this);
}
#endif

/**
 * @brief Sets the callback for the matrices of this model
 *
 * @param pCallback New callback (NULL for none)
 * @return Previous callback
 */
IRPGrpModelCallback*
RPGrpModelG3D::SetCallback(IRPGrpModelCallback* pCallback) {
    IRPGrpModelCallback* pOldCallback = mpCallback;
    mpCallback = pCallback;
#if defined(VERSION_RSPE01_01)
    if (pCallback == NULL) {
        GetScnMdlSimple()->DisableScnMdlCallbackTiming(
            nw4r::g3d::ScnObj::CALLBACK_TIMING_ALL);
    } else {
        GetScnMdlSimple()->EnableScnMdlCallbackTiming(
            nw4r::g3d::ScnObj::CALLBACK_TIMING_ALL);
    }
#endif

    return pOldCallback;
}

#if defined(VERSION_RSPE01_01)
/**
 * @brief Applies the scale and calculates the world matrices of all joints
 *
 * The callbacks for the joint matrices run inside of this.
 */
void RPGrpModelG3D::InternalCalc() {
    if (!mReverseCulling) {
        if (GetScnLeaf() != NULL) {
            GetScnLeaf()->SetScale(mBaseScale);
        }
    } else {
        // Mirror the model along its X axis
        const nw4r::math::_VEC3& rMag = GEOMETRY_MAGNIFY[mReverseCulling - 1];

        nw4r::math::VEC3 scale(mBaseScale.x * rMag.x, mBaseScale.y * rMag.y,
                               mBaseScale.z * rMag.z);

        if (GetScnLeaf() != NULL) {
            GetScnLeaf()->SetScale(scale);
        }
    }

    // The recorder works in ExecCallbackC, also when SetCallback(NULL) has
    // switched the callbacks off
    if (mpRecord != NULL) {
        GetScnMdlSimple()->EnableScnMdlCallbackTiming(
            nw4r::g3d::ScnMdl::CALLBACK_TIMING_C);
    }

    if (GetScnObj() != NULL) {
        GetScnObj()->G3dProc(nw4r::g3d::G3dObj::G3DPROC_CALC_WORLD, 0, NULL);
    }
}

/**
 * @brief Applies the visibility, and lets the callback read the view matrices
 * of the joints
 */
void RPGrpModelG3D::CalcBeforeDraw() {
    RPGrpModel::CalcBeforeDraw();

    if (mpCallback != NULL) {
        spCalcViewMtxArray = GetScnMdlSimple()->GetViewPosMtxArray();
        spCalcModel = this;

        mpCallback->ReferViewMtx(this);

        spCalcViewMtxArray = NULL;
        spCalcModel = NULL;
    }
}

/**
 * @brief Shows or hides a joint
 *
 * Without an own copy of the visibility (BUFFER_RESANMVIS), this changes all
 * models made from the same resource.
 */
void RPGrpModelG3D::SetJointVisible(u32 idx, bool enable) {
    if (GetScnMdl() != NULL) {
        nw4r::g3d::ScnMdl::CopiedVisAccess access(GetScnMdl(), idx);
        access.SetVisibilityEx(enable);
    } else {
        GetScnMdlSimple()
            ->GetResMdl()
            .GetResNode(static_cast<int>(idx))
            .SetVisibility(enable);
    }
}

/**
 * @brief Tests whether a joint is visible
 */
bool RPGrpModelG3D::IsJointVisible(u32 idx) const {
    if (GetScnMdl() != NULL) {
        nw4r::g3d::ScnMdl::CopiedVisAccess access(GetScnMdl(), idx);
        return access.IsVisible();
    } else {
        return GetScnMdlSimple()
            ->GetResMdl()
            .GetResNode(static_cast<int>(idx))
            .IsVisible();
    }
}
#endif

void RPGrpModelG3D::ExecCallback_CALC_WORLD(
    nw4r::g3d::ScnObj::Timing /* timing */, nw4r::g3d::ScnObj* /* pObj */,
    u32 /* param */, void* /* pInfo */) {}

/**
 * @brief Writes the changed material settings back
 *
 * Timing A comes before the material animations are applied, and timing C after
 * that. Configure only enables timing A, so OptionFlag_LateMaterial would stop
 * all changes.
 */
void RPGrpModelG3D::ExecCallback_CALC_MAT(nw4r::g3d::ScnObj::Timing timing,
                                          nw4r::g3d::ScnObj* /* pObj */,
                                          u32 /* param */, void* /* pInfo */) {

    if (!(mOptionFlags & OptionFlag_LateMaterial)) {
        if (timing & nw4r::g3d::ScnObj::CALLBACK_TIMING_A) {
            CalcMaterial();
        }
    } else if (timing & nw4r::g3d::ScnObj::CALLBACK_TIMING_C) {
        CalcMaterial();
    }
}

void RPGrpModelG3D::ExecCallback_DRAW_OPA(
    nw4r::g3d::ScnObj::Timing /* timing */, nw4r::g3d::ScnObj* /* pObj */,
    u32 /* param */, void* /* pInfo */) {

    nw4r::g3d::G3DState::Invalidate(nw4r::g3d::G3DState::INVALIDATE_TEV);
}

void RPGrpModelG3D::ExecCallback_DRAW_XLU(
    nw4r::g3d::ScnObj::Timing /* timing */, nw4r::g3d::ScnObj* /* pObj */,
    u32 /* param */, void* /* pInfo */) {

    nw4r::g3d::G3DState::Invalidate(nw4r::g3d::G3DState::INVALIDATE_TEV);
}

/**
 * @brief Lets the callback edit the local matrix of the callback joint
 */
void RPGrpModelG3D::ExecCallbackA(nw4r::g3d::ChrAnmResult* pResult,
                                  nw4r::g3d::ResMdl /* mdl */,
                                  nw4r::g3d::FuncObjCalcWorld* pFuncObj) {
    nw4r::math::MTX34 trans;
    nw4r::math::VEC3 scale;

    pResult->GetRotTrans(&trans);
    pResult->GetScale(&scale);

    mpCallback->EditJointLocalMtx(
        this, GetScnMdlSimple()->GetScnMdlCallbackNodeID(), &trans, &scale);

    pResult->SetRotTrans(&trans);
    pResult->SetScale(&scale);

    // The callback may have chosen a new joint with SetCallbackJointIndex
    pFuncObj->SetCallbackNodeID(GetScnMdlSimple()->GetScnMdlCallbackNodeID());
}

/**
 * @brief Lets the callback edit the world matrix of the callback joint
 */
void RPGrpModelG3D::ExecCallbackB(nw4r::g3d::WorldMtxManip* pManip,
                                  nw4r::g3d::ResMdl /* mdl */,
                                  nw4r::g3d::FuncObjCalcWorld* pFuncObj) {
    static nw4r::math::MTX34 mtx;

    pManip->GetMtx(&mtx);

    mpCallback->EditJointWorldMtx(
        this, GetScnMdlSimple()->GetScnMdlCallbackNodeID(), &mtx);

    pManip->SetMtx(&mtx);

    // The callback may have chosen a new joint with SetCallbackJointIndex
    pFuncObj->SetCallbackNodeID(GetScnMdlSimple()->GetScnMdlCallbackNodeID());
}

/**
 * @brief Lets the callback edit the world matrices of all joints. Then the
 * recorder records or replaces them.
 */
void RPGrpModelG3D::ExecCallbackC(nw4r::math::MTX34* pMtxArray,
                                  nw4r::g3d::ResMdl /* mdl */,
                                  nw4r::g3d::FuncObjCalcWorld* /* pFuncObj */) {
    spCalcWorldMtxArray = pMtxArray;
    spCalcModel = this;

    if (mpCallback != NULL) {
        mpCallback->EditWorldMtx(this);
    }

    if (mpRecord != NULL) {
        mpRecord->Calc(this);
    }

    spCalcWorldMtxArray = NULL;
    spCalcModel = NULL;
}
