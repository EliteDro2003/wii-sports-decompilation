#include <Pack/RPSports/RPGolScene/RPGolTargetPin.h>

#include <Pack/RPKernel/RPSysEffectBase.h>
#include <Pack/RPSports/RPGolScene/RPGolCameraManager.h>
#include <Pack/RPSports/RPGolScene/RPGolDrawManager.h>
#include <Pack/RPSports/RPGolScene/RPGolResourceManager.h>

#include <revolution/MTX.h>

// NOTE: The functions are written in reverse address order (-inline deferred).

// TODO: Member of RPGolCameraManager. Points the place camera at a position.
extern "C" void fn_8028EAE0(RPGolCameraManager* pManager,
                            const RPGolVec3* pPos);

static const char* sResourceName = "G3D/glf_matoPIN.brres";
static const char* sModelName = "glf_matoPIN";

RPGolTargetPin::RPGolTargetPin() {
    mpLight = new RPSysEffect("Gol_matohit_pinlight", 0, 0);
    mpGlow = new RPSysEffect("Gol_matohit_glow", 0, 0);
    mpRing = new RPSysEffect("Gol_matohit_ring", 0, 0);
}

void RPGolTargetPin::LoadResource() {
    RPGrpHandle handle = RPGolResourceManager::createModel(
        sResourceName, RPGolResourceManager::EArchive_GameCommon);

    Construct(handle, sModelName, 1, 0, 1, 0x108, 0, 1);
    RegistAnim(handle, RPGrpModelAnm::Anm_Clr, sModelName, true);
    mpModel->SetUnk4(RPGolDrawManager::UNK4_PIN);
}

void RPGolTargetPin::Reset() {
    mIsActive = false;
    mpModel->GetModelAnm()->SetFrame(RPGrpModelAnm::Anm_Clr, 0, 0.0f);

    mpLight->forceKill();
    mpGlow->forceKill();
    mpRing->forceKill();
}

void RPGolTargetPin::Calc() {
    if (!mIsActive) {
        return;
    }

    UpdateFrame();

    if (mpMtx != NULL) {
        mDir.x.Set(mpMtx->_00, mpMtx->_10, mpMtx->_20);
        mDir.y.Set(mpMtx->_01, mpMtx->_11, mpMtx->_21);
        mDir.z.Set(mpMtx->_02, mpMtx->_12, mpMtx->_22);
        mPos.Set(mpMtx->_03, mpMtx->_13, mpMtx->_23);
        PSMTXMultVec(*mpMtx, mLocalPos, *mpPos);
        UpdateMtx();

        nw4r::math::MTX34 mtx =
            *mpModel->GetScnObj()->GetMtxPtr(nw4r::g3d::ScnObj::MTX_LOCAL);

        mpLight->setMtx(mtx);

        mtx._03 += 0.8f * mtx._01;
        mtx._13 += 0.8f * mtx._11;
        mtx._23 += 0.8f * mtx._21;

        mpGlow->setMtx(mtx);
        mpRing->setMtx(mtx);
    } else {
        const nw4r::math::MTX34& rMtx =
            *mpModel->GetScnObj()->GetMtxPtr(nw4r::g3d::ScnObj::MTX_LOCAL);

        mpLight->setMtx(rMtx);
        mpGlow->setMtx(rMtx);
        mpRing->setMtx(rMtx);
    }

    mpLight->update();
    mpGlow->update();
    mpRing->update();
}

void RPGolTargetPin::Start(const RPGolVec3& rPos,
                           const nw4r::math::MTX34* pMtx) {
    mIsActive = true;

    mpLight->create();
    mpGlow->create();
    mpRing->create();

    *mpPos = rPos;

    if (pMtx != NULL) {
        mpMtx = pMtx;
        mLocalPos = rPos;
        mLocalPos.y += 0.5f;
    } else {
        mpMtx = NULL;
    }

    UpdateMtx();

    fn_8028EAE0(RPGolCameraManager::GetInstance(), mpPos);
}

void RPGolTargetPin::CalcModel() {
    if (mIsActive) {
        RPGolModel::Calc();
    }
}

int RPGolTargetPin::GetFrame() {
    return mpModel->GetModelAnm()->GetFrame(RPGrpModelAnm::Anm_Clr, 0);
}
